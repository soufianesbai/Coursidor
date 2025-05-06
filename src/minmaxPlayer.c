#include <assert.h>
#include <dlfcn.h>
#include <gsl/gsl_spblas.h>
#include <gsl/gsl_spmatrix.h>
#include <gsl/gsl_spmatrix_uint.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h> // Necessary for gsl
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minmaxPlayer.h"

// ======================================================================
// Global variable for the player
// ======================================================================

struct player_t *p;

const struct stateMM_t sentinel = {.max = UINT_MAX};

int is_sentinel(const struct stateMM_t state) {
  return (state.max == sentinel.max);
}

enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
                   enum dir_t val);
// {
//   if (!mat || i >= mat->size1 || (unsigned int)j >= mat->size1) {
//     fprintf(stderr, "Invalid indices or NULL matrix.\n");
//     return NUM_DIRS;
//   }
//   unsigned int row_start = mat->p[i];
//   unsigned int row_end = mat->p[i + 1];
//   for (unsigned int k = row_start; k < row_end; k++) {
//     if ((vertex_t)(mat->i[k]) == j &&
//         mat->data[k] != val) { // Found the edge (i, j)
//       unsigned int old_val = mat->data[k];
//       mat->data[k] = val;
//       set_csr(mat, j, i, val);
//       return old_val;
//     }
//   }
//   return val;
// }

int checkObjective(vertex_t pos, vertex_t *remaining_objectives,
                   unsigned int *n);
//                    {
//   // checking if we are on one of the remaining objectives
//   unsigned int k = *n;
//   for (unsigned int i = 0; i < k; i++) {
//     if (remaining_objectives[i] == pos) {
//       for (unsigned int j = i; j < (k - 1); j++) {
//         remaining_objectives[j] = remaining_objectives[j + 1];
//       }
//       *n = k - 1;
//       return 1;
//     }
//   }
//   return 0;
// }

void update(const struct move_t previous_move, struct player_t *p) {
  switch (previous_move.t) {
  case WALL:
    set_csr(p->g->t, previous_move.e[0].fr, previous_move.e[0].to, WALL_DIR);
    set_csr(p->g->t, previous_move.e[1].fr, previous_move.e[1].to, WALL_DIR);
    break;
  case MOVE:
    if (previous_move.c != p->color) {
      vertex_t *path =
          shortestPath(p->adversary_position, previous_move.m, p->g->t);
      size_t path_len =
          distance(p->adversary_position, previous_move.m, p->g->t);
      p->adversary_previous_dir =
          get_direction(path[path_len - 1], path[path_len], p->g->t);
      p->adversary_position = previous_move.m;
      free(path);
      checkObjective(p->adversary_position, p->adversary_remaining_objectives,
                     &(p->adversary_num_remaining_objectives));
    } else {
      p->position = previous_move.m;
      checkObjective(p->position, p->remaining_objectives,
                     &(p->num_remaining_objectives));
    }
    break;
  default:
    break;
  }
}

// ======================================================================
// Journey Management
// ======================================================================

// Creates a journey from vertex u to vertex v on board t
struct journey_t *makeJourney(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  struct journey_t *journey = malloc(sizeof(*journey));
  if (!journey)
    return NULL;

  // Set start and finish points
  journey->s = u;
  journey->f = v;

  // Calculate shortest path between vertices
  journey->path = shortestPath(u, v, t);
  if (journey->path == NULL) {
    free(journey);
    return NULL;
  }

  // Calculate path length by counting steps until destination
  size_t path_len = 0;
  while (journey->path[path_len] != v && path_len < SIZE_MAX) {
    path_len++;
  }
  journey->distance = path_len;
  return journey;
}

// Memory cleanup for journey structures
void freeJourney(struct journey_t *j) {
  if (j) {
    free(j->path);
    free(j);
  }
}

// Finds the closest objective for a player in the given state
struct journey_t *closestJourney(unsigned int id, struct stateMM_t *s) {
  // Get player start and origin based on MIN/MAX id
  unsigned int numObjectives =
      (id == MIN) ? s->a_numObjectives : s->p_numObjectives;
  vertex_t start = (id == MIN) ? s->min : s->max;
  vertex_t origin = (id == MIN) ? s->a_origin : s->p_origin;

  struct journey_t *closest = NULL;

  // If no objectives remain, path to origin
  if (numObjectives == 0) {
    closest = makeJourney(start, origin, s->t);
    return closest; // Return early to avoid handling NULL objectives arrays
  } else {
    // Find shortest path to any remaining objective
    vertex_t *objectives = (id == MIN) ? s->a_objectives : s->p_objectives;
    if (objectives == NULL) {
      return NULL; // Safety check
    }

    closest = makeJourney(start, objectives[0], s->t);

    // Compare with paths to other objectives and keep the shortest
    for (size_t i = 1; i < numObjectives; i++) {
      struct journey_t *current = makeJourney(start, objectives[i], s->t);
      if (current &&
          (closest == NULL || current->distance < closest->distance)) {
        if (closest)
          freeJourney(closest);
        closest = current;
      } else {
        if (current)
          freeJourney(current);
      }
    }
  }
  return closest;
}

// ======================================================================
// State Evaluation Function for Minimax
// ======================================================================

// Counts accessible neighboring vertices from a given position
int count_neighbors(const gsl_spmatrix_uint *t, vertex_t v) {
  int count = 0;
  if (t == NULL || v >= t->size1) {
    return 0; // Safety check for NULL matrix or invalid vertex
  }

  for (int i = t->p[v]; i < t->p[v + 1]; i++) {
    // Skip edges blocked by walls
    if (t->data[i] == WALL_DIR)
      continue;
    count++;
  }
  return count;
}

// Evaluates a game state
int evaluate_state(struct stateMM_t *s) {
  if (s == NULL || s->t == NULL) {
    return 0; // Safety check
  }

  // Win conditions (highest priority)
  if (s->p_numObjectives == 0 && s->max == s->p_origin) {
    return INT_MAX - 1; // MAX player wins
  }
  if (s->a_numObjectives == 0 && s->min == s->a_origin) {
    return INT_MIN + 1; // MIN player wins
  }

  // Calculate shortest paths for both players
  struct journey_t *pj = closestJourney(MAX, s);
  struct journey_t *aj = closestJourney(MIN, s);

  // Handle error case if paths can't be found
  if (!pj || !aj) {
    if (pj)
      freeJourney(pj);
    if (aj)
      freeJourney(aj);
    return 0;
  }

  // Basic metrics
  int max_distance = (int)pj->distance;
  int min_distance = (int)aj->distance;
  int distance_diff = min_distance - max_distance;

  // Calculate evaluation metrics
  int objective_diff = (int)s->a_numObjectives - (int)s->p_numObjectives;
  int my_mobility = count_neighbors(s->t, s->max);
  int opp_mobility = count_neighbors(s->t, s->min);
  int mobility_diff = my_mobility - opp_mobility;
  int wall_diff = (int)s->p_numWalls - (int)s->a_numWalls;

  // Consider progress toward objectives (relative to starting conditions)
  int original_objectives =
      (s->p_numObjectives + s->a_numObjectives) / 2; // Estimate
  int progress_factor = original_objectives - s->p_numObjectives;

  // Endgame strategy - prioritize rushing home if all objectives completed
  int endgame_bonus = 0;
  if (s->p_numObjectives == 0) {
    endgame_bonus =
        5000 / (max_distance + 1); // Higher bonus for closer to home
  }

  // Clean up memory before calculating final score
  freeJourney(pj);
  freeJourney(aj);

  // Weights for evaluation (adjusted for improved balance)
  const int WEIGHT_OBJECTIVES = 15000;
  const int WEIGHT_DISTANCE = 100;
  const int WEIGHT_MOBILITY = 50;
  const int WEIGHT_WALLS = 80;
  const int WEIGHT_PROGRESS = 300;

  // Calculate weighted score with dynamic weighting
  int score = WEIGHT_OBJECTIVES * objective_diff +
              WEIGHT_DISTANCE * distance_diff +
              WEIGHT_MOBILITY * mobility_diff + WEIGHT_WALLS * wall_diff +
              WEIGHT_PROGRESS * progress_factor + endgame_bonus;

  return score;
}

// ======================================================================
// Simulation of a Move on a Game State
// ======================================================================

// Creates a new state by applying a move to an existing state
int newStateMM(struct stateMM_t *new, struct move_t move,
               const struct stateMM_t *old) {
  if (new == NULL || old == NULL || old->t == NULL) {
    return 0; // Safety check
  }

  if (move.t == MOVE) {
    // If destination is already occupied by opponent, reject move
    if ((move.c == MAX && move.m == old->min) ||
        (move.c == MIN && move.m == old->max)) {
      return 0; // Invalid move
    }
  }

  // Copy origins from old state
  new->p_origin = old->p_origin;
  new->a_origin = old->a_origin;

  // Update player positions if this is a movement move
  new->max = (move.t == MOVE && move.c == MAX) ? move.m : old->max;
  new->min = (move.t == MOVE && move.c == MIN) ? move.m : old->min;

  // Deep copy objective arrays
  if (old->p_numObjectives > 0) {
    new->p_objectives = malloc(sizeof(vertex_t) * old->p_numObjectives);
    if (new->p_objectives == NULL) {
      return 0;
    }
    memcpy(new->p_objectives, old->p_objectives,
           sizeof(vertex_t) * old->p_numObjectives);
  } else {
    new->p_objectives = NULL;
  }

  if (old->a_numObjectives > 0) {
    new->a_objectives = malloc(sizeof(vertex_t) * old->a_numObjectives);
    if (new->a_objectives == NULL) {
      free(new->p_objectives);
      return 0;
    }
    memcpy(new->a_objectives, old->a_objectives,
           sizeof(vertex_t) * old->a_numObjectives);
  } else {
    new->a_objectives = NULL;
  }

  // Copy counters
  new->p_numObjectives = old->p_numObjectives;
  new->a_numObjectives = old->a_numObjectives;
  new->p_numWalls = old->p_numWalls;
  new->a_numWalls = old->a_numWalls;

  // Clone the board
  new->t = gsl_spmatrix_uint_clone(old->t);
  if (new->t == NULL) {
    free(new->p_objectives);
    free(new->a_objectives);
    return 0;
  }

  // Apply move effects on the new state
  switch (move.t) {
  case MOVE:
    // Check if moving to this position completes an objective
    if (move.c == MAX)
      checkObjective(new->max, new->p_objectives, &(new->p_numObjectives));
    else
      checkObjective(new->min, new->a_objectives, &(new->a_numObjectives));
    break;
  case WALL:
    // Decrement wall count for the player who placed it
    if (move.c == MAX) {
      new->p_numWalls--;
    } else {
      new->a_numWalls--;
    }
    // Apply wall effect by marking edges as blocked
    set_csr(new->t, move.e[0].fr, move.e[0].to, WALL_DIR);
    set_csr(new->t, move.e[1].fr, move.e[1].to, WALL_DIR);
    break;
  case NO_TYPE:
    break;
  }

  // Record the move that led to this state
  new->move = move;
  return 1;
}

// Free memory allocated for a state's contents
void freeStateContents(struct stateMM_t *s) {
  if (s) {
    free(s->p_objectives);
    free(s->a_objectives);
    if (s->t) {
      gsl_spmatrix_uint_free(s->t);
    }
  }
}

// Free memory allocated for a dynamically allocated state
void freeStateMM(struct stateMM_t *s) {
  if (s) {
    freeStateContents(s);
    free(s);
  }
}

// Free an array of states
void freeStateArray(struct stateMM_t *states) {
  if (states) {
    for (int i = 0; !is_sentinel(states[i]); i++) {
      freeStateContents(&states[i]);
    }
    free(states);
  }
}

// ======================================================================
// Walls Validation
// ======================================================================

// Checks if a wall placement is valid
// A wall is valid if it doesn't disconnect any player from their
// objectives/origin
int validWall(struct stateMM_t *s, struct edge_t e[2]) {
  if (s == NULL || s->t == NULL) {
    return 0; // Safety check
  }

  // Temporarily apply the wall
  enum dir_t a = set_csr(s->t, e[0].fr, e[0].to, WALL_DIR);
  enum dir_t b = set_csr(s->t, e[1].fr, e[1].to, WALL_DIR);

  // Check if both players can still reach their origin
  if (distance(s->max, s->p_origin, s->t) == SIZE_MAX ||
      distance(s->min, s->a_origin, s->t) == SIZE_MAX) {
    // Revert wall placement
    set_csr(s->t, e[0].fr, e[0].to, a);
    set_csr(s->t, e[1].fr, e[1].to, b);
    return 0; // Wall is invalid
  }

  // Check if MAX player can reach all objectives
  for (size_t i = 0; i < s->p_numObjectives; i++) {
    if (distance(s->max, s->p_objectives[i], s->t) == SIZE_MAX) {
      // Revert wall placement
      set_csr(s->t, e[0].fr, e[0].to, a);
      set_csr(s->t, e[1].fr, e[1].to, b);
      return 0; // Wall is invalid
    }
  }

  // Check if MIN player can reach all objectives
  for (size_t i = 0; i < s->a_numObjectives; i++) {
    if (distance(s->min, s->a_objectives[i], s->t) == SIZE_MAX) {
      // Revert wall placement
      set_csr(s->t, e[0].fr, e[0].to, a);
      set_csr(s->t, e[1].fr, e[1].to, b);
      return 0; // Wall is invalid
    }
  }

  // Restore the original board state
  set_csr(s->t, e[0].fr, e[0].to, a);
  set_csr(s->t, e[1].fr, e[1].to, b);
  return 1; // Wall is valid
}

// ======================================================================
// Generating possible wall moves
// ======================================================================

// Find possible second endpoints for a wall starting at vertex s and crossing
// edge (s,f)
vertex_t *possibleWalls(vertex_t s, vertex_t f, gsl_spmatrix_uint *t) {
  if (t == NULL || s >= t->size1 || f >= t->size1) {
    return NULL; // Safety check
  }

  size_t count = 0;
  // Allocate array for potential second endpoints (max 2 + sentinel)
  vertex_t *seconds = malloc(sizeof(vertex_t) * 3);
  if (seconds == NULL) {
    return NULL;
  }

  // Get all neighbors of s
  vertex_t *n = neighbors(s, t);
  if (n == NULL) {
    free(seconds);
    return NULL;
  }

  size_t i = 0;

  // For each neighbor of s, check if it's also a neighbor of f
  // This finds vertices that form an L-shape with s and f
  while (n[i] != t->size1 && count < 2) {
    if (areNeighbors(n[i], f, t)) {
      seconds[count++] = n[i];
    }
    i++;
  }
  seconds[count] = t->size1; // Sentinel value to mark end of array
  free(n);
  return seconds;
}

// ======================================================================
// Generating child states (possible moves): Moves and Walls
// ======================================================================

vertex_t *valid_movesMM(unsigned int id, struct stateMM_t *s) {
  if (!s || !s->t)
    return NULL;

  vertex_t player_pos = (id == MAX ? s->max : s->min);
  vertex_t adversary = (id == MAX ? s->min : s->max);
  enum dir_t previous_dir = stateDir(id, (struct state_t *)s);
  gsl_spmatrix_uint *t = s->t;

  vertex_t *accessible =
      malloc(sizeof(vertex_t) * (t->size1 + 1)); // +1 for sentinel
  if (!accessible)
    return NULL;

  size_t count = 0;
  bool *added = calloc(t->size1, sizeof(bool));
  if (!added) {
    free(accessible);
    return NULL;
  }

  // 1. Straight line up to 3 steps
  vertex_t from = player_pos;
  vertex_t current = from;
  for (int depth = 0; depth < 3; depth++) {
    vertex_t next = t->size1;
    size_t start = t->p[(size_t)current];
    size_t end = t->p[(size_t)current + 1];
    for (size_t k = start; k < end; k++) {
      if ((enum dir_t)t->data[k] == previous_dir &&
          (vertex_t)t->i[k] != adversary) {
        next = t->i[k];
        break;
      }
    }
    if (next == t->size1 || distance(from, next, t) == SIZE_MAX)
      break;
    if (!added[next]) {
      accessible[count++] = next;
      added[next] = true;
    }
    current = next;
  }

  // 2. +/-30 degrees up to 2 steps each
  for (int turn = -1; turn <= 1; turn += 2) {
    enum dir_t dir = (previous_dir + turn + NUM_DIRS) % NUM_DIRS;
    current = from;
    for (int depth = 0; depth < 2; depth++) {
      vertex_t next = t->size1;
      size_t start = t->p[(size_t)current];
      size_t end = t->p[(size_t)current + 1];
      for (size_t k = start; k < end; k++) {
        if ((enum dir_t)t->data[k] == dir && (vertex_t)t->i[k] != adversary) {
          next = t->i[k];
          break;
        }
      }
      if (next == t->size1 || distance(from, next, t) == SIZE_MAX)
        break;
      if (!added[next]) {
        accessible[count++] = next;
        added[next] = true;
      }
      current = next;
    }
  }

  // 3. All remaining neighbors
  size_t start = t->p[(size_t)from];
  size_t end = t->p[(size_t)from + 1];
  for (size_t k = start; k < end; k++) {
    if (t->data[k] == WALL_DIR)
      continue;
    vertex_t nb = t->i[k];
    if (nb != adversary && !added[nb] && distance(from, nb, t) != SIZE_MAX) {
      accessible[count++] = nb;
      added[nb] = true;
    }
  }

  // 4. Jump over adversary if possible
  if (can_jump((struct state_t *)s)) {
    size_t start_adv = t->p[(size_t)adversary];
    size_t end_adv = t->p[(size_t)adversary + 1];
    for (size_t k = start_adv; k < end_adv; k++) {
      vertex_t adj = t->i[k];
      if (adj != from && !added[adj] && distance(from, adj, t) != SIZE_MAX) {
        accessible[count++] = adj;
        added[adj] = true;
      }
    }
  }

  // Sentinel
  accessible[count] = t->size1;

  free(added);
  return accessible;
}

// Generate possible move actions (no wall placement)
// Focuses on moves in the optimal direction toward nearest objective
struct stateMM_t *Move_ChildrenStates(unsigned int id, struct stateMM_t *s) {
  if (s == NULL || s->t == NULL) {
    return NULL; // Safety check
  }

  // Find shortest path to nearest objective
  struct journey_t *j = closestJourney(id, s);
  if (!j || j->distance < 1) {
    if (j)
      freeJourney(j);
    return NULL;
  }

  // Get current position and opponent position based on id
  vertex_t current_pos = (id == MAX) ? s->max : s->min;

  // Get optimal direction if possible
  enum dir_t direction = 0;
  if (j->distance >= 1) {
    direction = gsl_spmatrix_uint_get(s->t, j->s, j->path[1]);
  }

  // Get neighbors of current position
  vertex_t *neighbors_arr = neighbors(current_pos, s->t);
  if (neighbors_arr == NULL) {
    freeJourney(j);
    return NULL;
  }

  // Allocate array for child states (start with reasonable size)
  size_t allocSize = 5;
  struct stateMM_t *result =
      malloc(sizeof(struct stateMM_t) * (allocSize + 1)); // +1 for sentinel
  if (result == NULL) {
    free(neighbors_arr);
    freeJourney(j);
    return NULL;
  }

  size_t index = 0;
  size_t i = 0;

  // For each accessible neighbor, check if moving there is useful
  while (neighbors_arr[i] != s->t->size1) {
    // Skip if this would go beyond our allocation
    if (index >= allocSize) {
      break;
    }

    enum dir_t d = gsl_spmatrix_uint_get(s->t, current_pos, neighbors_arr[i]);

    // Accept optimal direction and adjacent directions
    if ((d == direction || d == prev_dir(direction) ||
         d == next_dir(direction)) &&
        (neighbors_arr[i] != ((id == MAX) ? s->max : s->min)) &&
        (neighbors_arr[i] != ((id == MAX) ? s->min : s->max))) {
      struct move_t move = {.t = MOVE, .c = id, .m = neighbors_arr[i]};

      if (!newStateMM(&result[index], move, s)) {
        // Handle failure in newState
        for (size_t k = 0; k < index; k++) {
          freeStateContents(&result[k]);
        }
        free(result);
        free(neighbors_arr);
        freeJourney(j);
        return NULL;
      }
      index++;
    }
    i++;
  }

  // Clean up
  free(neighbors_arr);
  freeJourney(j);

  // Add sentinel at the end
  result[index] = sentinel;
  return result;
}

// Generate both wall and move actions
struct stateMM_t *all_ChildrenStates(unsigned int id, struct stateMM_t *s) {
  if (s == NULL || s->t == NULL) {
    return NULL; // Safety check
  }

  // Allocate array for child states
  size_t allocSize = 10; // Start with a reasonable size
  struct stateMM_t *result =
      malloc(sizeof(struct stateMM_t) * (allocSize + 1)); // +1 for sentinel
  if (result == NULL) {
    return NULL;
  }

  size_t index = 0;

  // Generate wall moves if player has walls remaining
  if ((id == MIN && s->a_numWalls != 0) || (id == MAX && s->p_numWalls != 0)) {
    // Find opponent's shortest path to try to block it
    struct journey_t *j = closestJourney(!id, s);
    if (j) {
      // For each edge in opponent's path, try to place a wall
      size_t k = 0;
      while (j->path[k] != j->f && k + 1 < j->distance) {
        // Check if we need more space in our result array
        if (index >= allocSize - 1) {
          break; // Avoid excessive allocation, just use what we have
        }

        vertex_t s_vertex = j->path[k];
        vertex_t f_vertex = j->path[k + 1];

        // Find possible L-shaped wall configurations
        vertex_t *seconds = possibleWalls(s_vertex, f_vertex, s->t);
        if (seconds) {
          size_t l = 0;

          // Try each wall configuration
          while (seconds[l] != s->t->size1) {
            // Check if we need more space
            if (index >= allocSize - 1) {
              break;
            }

            struct move_t m = makeWall(id, s_vertex, f_vertex, seconds[l]);

            // Add wall move if valid
            if (validWall(s, m.e)) {
              if (!newStateMM(&result[index], m, s)) {
                // Handle failure
                for (size_t n = 0; n < index; n++) {
                  freeStateContents(&result[n]);
                }
                free(result);
                free(seconds);
                freeJourney(j);
                return NULL;
              }
              index++;
            }
            l++;
          }
          free(seconds);
        }
        k++;
      }
      freeJourney(j);
    }
  }

  // Add move actions to the result
  struct stateMM_t *moveChildren = Move_ChildrenStates(id, s);
  if (moveChildren) {
    size_t j = 0;
    while (!is_sentinel(moveChildren[j])) {
      // Check if we need more space
      if (index >= allocSize) {
        break;
      }

      // Copy the state properly
      if (!newStateMM(&result[index], moveChildren[j].move, s)) {
        // Handle failure
        for (size_t k = 0; k < index; k++) {
          freeStateContents(&result[k]);
        }
        freeStateArray(moveChildren);
        free(result);
        return NULL;
      }
      index++;
      j++;
    }
    freeStateArray(moveChildren);
  }

  // Add sentinel at the end
  result[index] = sentinel;
  return result;
}

// Strategic child state generation based on game situation
struct stateMM_t *childrenStates(unsigned int id, struct stateMM_t *s) {
  if (s == NULL) {
    return NULL; // Safety check
  }

  // Get player's shortest path to nearest objective
  struct journey_t *my_path = closestJourney(id, s);
  // Get opponent's shortest path to nearest objective
  struct journey_t *opp_path = closestJourney(!id, s);

  if (!my_path || !opp_path) {
    if (my_path)
      freeJourney(my_path);
    if (opp_path)
      freeJourney(opp_path);
    return all_ChildrenStates(id, s); // Default to all moves
  }

  // Strategic decision factors
  int my_remaining_objs = (id == MAX) ? s->p_numObjectives : s->a_numObjectives;
  int opp_remaining_objs =
      (id == MAX) ? s->a_numObjectives : s->p_numObjectives;
  int my_distance = my_path->distance;
  int opp_distance = opp_path->distance;
  int my_walls = (id == MAX) ? s->p_numWalls : s->a_numWalls;

  // Clean up paths
  freeJourney(my_path);
  freeJourney(opp_path);

  // Strategic decision making:
  // 1. If opponent is closer to finishing (fewer objectives or shorter
  // distance)
  //    and we have walls, use walls to slow them down
  // 2. If we're ahead, focus on movement to complete objectives quickly
  // 3. If all objectives completed, rush to origin

  if (my_remaining_objs == 0) {
    // All objectives completed - focus on movement to origin
    return Move_ChildrenStates(id, s);
  } else if ((opp_remaining_objs < my_remaining_objs ||
              (opp_remaining_objs == my_remaining_objs &&
               opp_distance < my_distance)) &&
             my_walls > 0) {
    // Opponent is ahead - consider walls
    return all_ChildrenStates(id, s);
  } else {
    // We're ahead or equal - focus on efficient movement
    return Move_ChildrenStates(id, s);
  }
}

// ======================================================================
// Minimax Algorithm with Alpha-Beta Pruning
// ======================================================================
// Sort moves by initial evaluation for better alpha-beta pruning
void sort_states_by_value(struct stateMM_t *states, unsigned int id) {
  if (!states)
    return;

  // Count states
  int count = 0;
  while (!is_sentinel(states[count])) {
    count++;
  }

  if (count <= 1)
    return; // No need to sort

  // Calculate initial values for each state
  int *values = malloc(sizeof(int) * count);
  if (!values)
    return;

  for (int i = 0; i < count; i++) {
    values[i] = evaluate_state(&states[i]);
  }

  // Bubble sort states based on their values (better moves first)
  for (int i = 0; i < count - 1; i++) {
    for (int j = 0; j < count - i - 1; j++) {
      // For MAX, sort in descending order; for MIN, sort in ascending order
      if ((id == MAX && values[j] < values[j + 1]) ||
          (id == MIN && values[j] > values[j + 1])) {
        // Swap values
        int temp_val = values[j];
        values[j] = values[j + 1];
        values[j + 1] = temp_val;

        // Swap states (deep copy required)
        struct stateMM_t temp_state = states[j];
        states[j] = states[j + 1];
        states[j + 1] = temp_state;
      }
    }
  }

  free(values);
}

// Minimax algorithm with alpha-beta pruning
// id: current player (MAX or MIN)
// depth: search depth remaining
// alpha, beta: pruning bounds
int MinMax(struct stateMM_t *s, int depth, unsigned int id, int alpha,
           int beta) {
  if (s == NULL || s->t == NULL) {
    return 0; // Safety check
  }

  // Base cases: reached leaf node or game over
  if (depth == 0 ||
      (id == MAX && s->p_numObjectives == 0 && s->max == s->p_origin) ||
      (id == MIN && s->a_numObjectives == 0 && s->min == s->a_origin)) {
    return evaluate_state(s);
  }

  // Generate possible moves from current state
  struct stateMM_t *children = childrenStates(id, s);
  if (!children) {
    return evaluate_state(s); // No moves available
  }

  // Sort moves for better alpha-beta pruning
  sort_states_by_value(children, id);

  int best_val = (id == MAX) ? INT_MIN : INT_MAX;

  if (id == MAX) {
    // MAX player tries to maximize score
    for (int i = 0; !is_sentinel(children[i]); i++) {
      int val = MinMax(&children[i], depth - 1, MIN, alpha, beta);
      best_val = (val > best_val) ? val : best_val;
      alpha = (best_val > alpha) ? best_val : alpha;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
  } else { // id == MIN
    // MIN player tries to minimize score
    for (int i = 0; !is_sentinel(children[i]); i++) {
      int val = MinMax(&children[i], depth - 1, MAX, alpha, beta);
      best_val = (val < best_val) ? val : best_val;
      beta = (best_val < beta) ? best_val : beta;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
  }

  // Clean up children states
  freeStateArray(children);
  return best_val;
}

// ======================================================================
// Selecting the best move from the current state using Minimax
// ======================================================================

// Find the best move from current game state using Minimax
struct move_t find_best_move(struct player_t *player, int depth) {
  if (player == NULL || player->g == NULL || player->g->t == NULL) {
    // Return a NO_TYPE move in case of error
    return (struct move_t){.t = NO_TYPE};
  }

  // Build current state from player's information
  struct stateMM_t current_state;
  current_state.max = player->position;
  current_state.min = player->adversary_position;

  // Set initial values
  current_state.p_objectives = NULL;
  current_state.a_objectives = NULL;
  current_state.t = NULL;

  // Copy MAX player data
  if (player->num_remaining_objectives > 0) {
    current_state.p_objectives =
        malloc(sizeof(vertex_t) * player->num_remaining_objectives);
    if (current_state.p_objectives == NULL) {
      return (struct move_t){.t = NO_TYPE};
    }
    memcpy(current_state.p_objectives, player->remaining_objectives,
           sizeof(vertex_t) * player->num_remaining_objectives);
  }
  current_state.p_origin = player->g->start[player->color];
  current_state.p_numObjectives = player->num_remaining_objectives;
  current_state.p_numWalls = player->remaining_walls;
  current_state.a_numWalls = player->remaining_walls;

  // Copy MIN player data
  if (player->adversary_num_remaining_objectives > 0) {
    current_state.a_objectives =
        malloc(sizeof(vertex_t) * player->adversary_num_remaining_objectives);
    if (current_state.a_objectives == NULL) {
      free(current_state.p_objectives);
      return (struct move_t){.t = NO_TYPE};
    }
    memcpy(current_state.a_objectives, player->adversary_remaining_objectives,
           sizeof(vertex_t) * player->adversary_num_remaining_objectives);
  }
  current_state.a_origin = player->g->start[!player->color];
  current_state.a_numObjectives = player->adversary_num_remaining_objectives;

  // Copy board state
  current_state.t = gsl_spmatrix_uint_clone(player->g->t);
  if (current_state.t == NULL) {
    free(current_state.p_objectives);
    free(current_state.a_objectives);
    return (struct move_t){.t = NO_TYPE};
  }

  // Generate possible moves
  struct stateMM_t *children = childrenStates(MAX, &current_state);
  if (children == NULL) {
    freeStateContents(&current_state);
    return (struct move_t){.t = NO_TYPE};
  }

  struct move_t best_move = {.t = NO_TYPE};
  best_move.e[0].fr = 0;
  best_move.e[0].to = 0;
  best_move.e[1].fr = 0;
  best_move.e[1].to = 0;
  int best_val = INT_MIN;

  // Evaluate each potential move
  for (int i = 0; !is_sentinel(children[i]); i++) {
    int val = MinMax(&children[i], depth, MAX, INT_MIN, INT_MAX);
    if (val > best_val) {
      best_val = val;

      // Copy the move from this child state
      best_move = children[i].move;
    }
  }

  // Clean up
  freeStateArray(children);
  freeStateContents(&current_state);

  return best_move;
}

// ======================================================================
// Player Interface Functions
// ======================================================================

// Return player name
char const *get_player_name() { return "Soufiane"; }

// Initialize player data
void initialize(unsigned int player_id, struct graph_t *graph) {
  p = malloc(sizeof(struct player_t));
  initializeCommon(p, player_id, graph);
}

// Main play function - selects and returns next move
struct move_t play(const struct move_t previous_move) {
  assert(p != NULL);
  assert(p->g->t != NULL);
  assert(p->position < p->g->t->size1);

  // Update our player's state with the previous move
  update(previous_move, p);

  // Use Minimax with a fixed search depth of 3
  struct move_t next_move = find_best_move(p, 5);

  // Fallback strategy if minimax fails to find a move
  if (next_move.t == NO_TYPE) {
    // Move toward closest objective
    vertex_t *path =
        shortestPath(p->position, p->remaining_objectives[0], p->g->t);
    if (path != NULL) {
      next_move.t = MOVE;
      next_move.c = p->color;
      next_move.m = path[1]; // Take first step on path
      free(path);
    }
  }

  if (next_move.t == WALL)
    printf("\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
           COLOR(p->color), LETTER(p->color), RESET_COLOR, next_move.e[0].fr,
           next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);

  // Update our internal state with the move we're making
  update(next_move, p);
  return next_move;
}

// Free all allocated resources
void finalize() { finalizeCommon(p); }