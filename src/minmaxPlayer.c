#include <assert.h>
#include <dlfcn.h>
#include <gsl/gsl_spblas.h>
#include <gsl/gsl_spmatrix.h>
#include <gsl/gsl_spmatrix_uint.h>
#include <limits.h>
#include <stddef.h> // Necessary for gsl
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "graph.h"
#include "player.h"

// Define MAX (player) and MIN (opponent)
#define MAX 1
#define MIN 0

// ======================================================================
// Data structures for game state and journey
// ======================================================================

// STATE: Represents the complete game state
struct state_t {
  // Players positions on the board
  vertex_t max; // Position of player (MAX)
  vertex_t min; // Position of opponent (MIN)

  // Objectives and origins for each player
  vertex_t *p_objectives;       // Remaining objectives for MAX player to visit
  vertex_t p_origin;            // Starting cell for MAX player
  unsigned int p_numObjectives; // Number of remaining objectives for MAX
  unsigned int p_numWalls;      // Number of walls available for MAX player

  vertex_t *a_objectives; // Remaining objectives for MIN player (opponent)
  vertex_t a_origin;      // Starting cell for MIN player
  unsigned int a_numObjectives; // Number of remaining objectives for MIN
  unsigned int a_numWalls;      // Number of walls available for MIN player

  // Current board
  gsl_spmatrix_uint *t;

  // The move that led to this state
  struct move_t move;
};

// JOURNEY: Represents a path between two vertices
struct journey_t {
  vertex_t s, f;   // Start and finish vertices
  size_t distance; // Path distance
  vertex_t *path;  // Array of vertices representing the shortest path
};

// ======================================================================
// Global variable for the player
// ======================================================================

struct player_t *p;
struct state_t sentinel = {.max = UINT_MAX};

int is_sentinel(struct state_t state) { return (state.max == sentinel.max); }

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
struct journey_t *closestJourney(int id, struct state_t *s) {
  // Get player start and origin based on MIN/MAX id
  unsigned int numObjectives =
      (id == MIN) ? s->a_numObjectives : s->p_numObjectives;
  vertex_t start = (id == MIN) ? s->min : s->max;
  vertex_t origin = (id == MIN) ? s->a_origin : s->p_origin;

  struct journey_t *closest = NULL;

  // If no objectives remain, path to origin
  if (numObjectives == 0) {
    closest = makeJourney(start, origin, s->t);
  } else {
    // Find shortest path to any remaining objective
    vertex_t *objectives = (id == MIN) ? s->a_objectives : s->p_objectives;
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
  for (int i = t->p[v]; i < t->p[v + 1]; i++) {
    // Skip edges blocked by walls
    if (t->data[i] == WALL_DIR)
      continue;
    count++;
  }
  return count;
}

// Evaluates a game state
int evaluate_state(struct state_t *s) {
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

  int max_distance = (int)pj->distance;
  int min_distance = (int)aj->distance;
  int distance_diff =
      min_distance - max_distance; // Positive means we are ahead

  // Objective difference: fewer remaining objectives is better
  int objective_diff = (int)s->a_numObjectives - (int)s->p_numObjectives;

  // Mobility: more accessible neighbors gives more options
  int my_mobility = count_neighbors(s->t, s->max);
  int opp_mobility = count_neighbors(s->t, s->min);
  int mobility_diff = my_mobility - opp_mobility;

  // Wall count difference: having more walls gives tactical advantage
  int wall_diff = (int)s->p_numWalls - (int)s->a_numWalls;

  // Bonus for being close to the next objective
  int advancement_bonus = 0;
  if (max_distance <= 3) { // Within 3 steps of objective
    advancement_bonus = 30;
  }

  // Weighting factors for different components of evaluation
  const int WEIGHT_OBJECTIVES = 120; // Primary goal is completing objectives
  const int WEIGHT_DISTANCE = 50;    // Path length to next objective
  const int WEIGHT_MOBILITY = 30;    // Freedom of movement
  const int WEIGHT_WALLS = 60;       // Available walls for tactical blocking
  const int WEIGHT_ADVANCEMENT = 20; // Bonus for being close to objectives

  // Calculate weighted score
  int score = WEIGHT_OBJECTIVES * objective_diff +
              WEIGHT_DISTANCE * distance_diff +
              WEIGHT_MOBILITY * mobility_diff + WEIGHT_WALLS * wall_diff +
              WEIGHT_ADVANCEMENT * advancement_bonus;

  // Clean up
  freeJourney(pj);
  freeJourney(aj);
  return score;
}

// ======================================================================
// Cloning and Simulation of a Move on a Game State
// ======================================================================

gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A) {
  if (A == NULL)
    return NULL;

  gsl_spmatrix_uint *B =
      gsl_spmatrix_uint_alloc_nzmax(A->size1, A->size2, A->nzmax, A->sptype);
  if (B == NULL)
    return NULL;

  B->nz = A->nz;
  memcpy(B->p, A->p, (A->size2 + 1) * sizeof(size_t));
  memcpy(B->i, A->i, A->nz * sizeof(size_t));
  memcpy(B->data, A->data, A->nz * sizeof(unsigned int));

  return B;
}

// Creates a new state by applying a move to an existing state
void newState(struct state_t *new, struct move_t move,
              const struct state_t *old) {
  // Copy origins from old state
  new->p_origin = old->p_origin;
  new->a_origin = old->a_origin;

  // Update player positions if this is a movement move
  new->max = (move.t == MOVE && move.c == MAX) ? move.m : old->max;
  new->min = (move.t == MOVE && move.c == MIN) ? move.m : old->min;

  // Deep copy objective arrays
  new->p_objectives = malloc(sizeof(vertex_t) * old->p_numObjectives);
  memcpy(new->p_objectives, old->p_objectives,
         sizeof(vertex_t) * old->p_numObjectives);
  if (!new->p_objectives) {
    free(new);
    return;
  }
  new->a_objectives = malloc(sizeof(vertex_t) * old->a_numObjectives);
  memcpy(new->a_objectives, old->a_objectives,
         sizeof(vertex_t) * old->a_numObjectives);
  if (!new->a_objectives) {
    free(new);
    return;
  }
  // Copy counters
  new->p_numObjectives = old->p_numObjectives;
  new->a_numObjectives = old->a_numObjectives;
  new->p_numWalls = old->p_numWalls;
  new->a_numWalls = old->a_numWalls;

  // Clone the board
  new->t = gsl_spmatrix_uint_clone(old->t);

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
}

// Free memory allocated for a state
void freeState(struct state_t *s) {
  if (s) {
    free(s->p_objectives);
    free(s->a_objectives);
    gsl_spmatrix_uint_free(s->t);
    free(s);
  }
}

// ======================================================================
// Walls Validation
// ======================================================================

// Checks if a wall placement is valid
// A wall is valid if it doesn't disconnect any player from their
// objectives/origin
int validWall(struct state_t *s, struct edge_t e[2]) {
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
  size_t count = 0;
  // Allocate array for potential second endpoints
  vertex_t *seconds = malloc(sizeof(vertex_t) * 3);

  // Get all neighbors of s
  vertex_t *n = neighbors(s, t);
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

// Create a wall move between specified vertices
struct move_t makeWall(int id, vertex_t s, vertex_t f1, vertex_t f2) {
  struct move_t m;
  m.c = id;   // Player making the move
  m.t = WALL; // Move type is wall placement

  // Define the two edges that form the wall
  m.e[0].fr = s; // First edge: from s to f1
  m.e[0].to = f1;
  m.e[1].fr = s; // Second edge: from s to f2
  m.e[1].to = f2;
  return m;
}

// ======================================================================
// Generating child states (possible moves): Moves and Walls
// ======================================================================

// Generate possible move actions (no wall placement)
// Focuses on moves in the optimal direction toward nearest objective
struct state_t *Move_ChildrenStates(int id, struct state_t *s) {
  // Find shortest path to nearest objective
  struct journey_t *j = closestJourney(id, s);
  if (!j || j->distance < 1) {
    if (j)
      freeJourney(j);
    return NULL;
  }

  // Get optimal direction toward the next node in shortest path
  enum dir_t direction = gsl_spmatrix_uint_get(s->t, j->s, j->path[1]);
  // vertex_t *neighbors_arr = valid_moves(s->max, s->min, p->previous_dir,
  // s->t);

  vertex_t *neighbors_arr = neighbors(id ? s->max : s->min, s->t);

  // Allocate array for child states
  size_t allocSize = 5;
  struct state_t *result = malloc(sizeof(struct state_t) * allocSize);
  size_t index = 0;
  size_t i = 0;

  // For each accessible neighbor, check if moving there is useful
  while (neighbors_arr[i] != s->t->size1) {
    enum dir_t d = gsl_spmatrix_uint_get(s->t, j->s, neighbors_arr[i]);

    // Accept optimal direction and adjacent directions
    if (d == direction || d == prev_dir(direction) ||
        d == next_dir(direction)) {
      struct move_t move = {.t = MOVE, .c = id, .m = neighbors_arr[i]};
      newState(&result[index++], move, s);

      // Expand array if needed
      if (index == allocSize) {
        allocSize *= 2;
        result = realloc(result, sizeof(struct state_t *) * allocSize);
      }
    }
    i++;
  }

  // Clean up
  free(neighbors_arr);
  freeJourney(j);

  result[index] = sentinel;
  return result;
}

// Generate both wall and move actions
struct state_t *all_ChildrenStates(int id, struct state_t *s) {
  // Allocate array for child states
  size_t allocSize = 6;
  struct state_t *result = malloc(sizeof(struct state_t) * allocSize);
  size_t index = 0;

  // Generate wall moves if player has walls remaining
  if ((id == MIN && s->a_numWalls != 0) || (id == MAX && s->p_numWalls != 0)) {
    // Find opponent's shortest path to try to block it
    struct journey_t *j = closestJourney(!id, s);
    if (j) {
      // For each edge in opponent's path, try to place a wall
      size_t k = 0;
      while (j->path[k] != j->f && index < allocSize - 1) {
        vertex_t s_vertex = j->path[k];
        vertex_t f_vertex = j->path[k + 1];

        // Find possible L-shaped wall configurations
        vertex_t *seconds = possibleWalls(s_vertex, f_vertex, s->t);
        size_t l = 0;

        // Try each wall configuration
        while (seconds[l] != s->t->size1 && index < allocSize - 1) {
          struct move_t m = makeWall(id, s_vertex, f_vertex, seconds[l]);

          // Add wall move if valid
          if (validWall(s, m.e)) {
            newState(&result[index++], m, s);

            // Expand array if needed
            if (index == allocSize - 1) {
              allocSize *= 2;
              result = realloc(result, sizeof(struct state_t *) * allocSize);
            }
          }
          l++;
        }
        free(seconds);
        k++;
      }
      freeJourney(j);
    }
  }

  // Add move actions to the result
  struct state_t *moveChildren = Move_ChildrenStates(id, s);
  if (moveChildren) {
    size_t j = 0;
    while (!is_sentinel(moveChildren[j])) {
      result[index++] = moveChildren[j];
      j++;
    }
    free(moveChildren);
  }

  result[index] = sentinel;
  return result;
}

// Strategic child state generation based on game situation
struct state_t *childrenStates(int id, struct state_t *s) {
  // Choose strategy based on objective counts:
  // - If ahead, focus on movement to complete objectives quickly
  // - If behind, consider all moves including walls to slow opponent
  if ((id == MAX && s->a_numObjectives >= s->p_numObjectives) ||
      (id == MIN && s->p_numObjectives >= s->a_numObjectives))
    return Move_ChildrenStates(id, s);
  return all_ChildrenStates(id, s);
}

// ======================================================================
// Minimax Algorithm with Alpha-Beta Pruning
// ======================================================================

// Minimax algorithm with alpha-beta pruning
// id: current player (MAX or MIN)
// depth: search depth remaining
// alpha, beta: pruning bounds
int MinMax(struct state_t *s, int depth, int id, int alpha, int beta) {
  // Base cases: reached leaf node or game over
  if (depth == 0 || s->p_numObjectives == 0 || s->a_numObjectives == 0) {
    int eval = evaluate_state(s);
    return eval;
  }

  // Generate possible moves from current state
  struct state_t *children = childrenStates(id, s);
  if (!children) {
    return evaluate_state(s); // No moves available
  }

  if (id == MAX) {
    // MAX player tries to maximize score
    int best_val = INT_MIN;
    for (int i = 0; !is_sentinel(children[i]); i++) {
      int val = MinMax(&children[i], depth - 1, MIN, alpha, beta);
      best_val = (val > best_val) ? val : best_val;
      alpha = (best_val > alpha) ? best_val : alpha;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
    free(children);
    return best_val;
  } else { // id == MIN
    // MIN player tries to minimize score
    int best_val = INT_MAX;
    for (int i = 0; !is_sentinel(children[i]); i++) {
      int val = MinMax(&children[i], depth - 1, MAX, alpha, beta);
      best_val = (val < best_val) ? val : best_val;
      beta = (best_val < beta) ? best_val : beta;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
    free(children);
    return best_val;
  }
}

// ======================================================================
// Selecting the best move from the current state using Minimax
// ======================================================================

// Find the best move from current game state using Minimax
struct move_t find_best_move(struct player_t *player, int depth) {
  // Build current state from player's information
  struct state_t current_state;
  current_state.max = player->position;
  current_state.min = player->adversary_position;

  // Copy MAX player data
  current_state.p_objectives =
      malloc(sizeof(vertex_t) * player->num_remaining_objectives);
  memcpy(current_state.p_objectives, player->remaining_objectives,
         sizeof(vertex_t) * player->num_remaining_objectives);
  current_state.p_origin = player->g->start[player->color];
  current_state.p_numObjectives = player->num_remaining_objectives;
  current_state.p_numWalls = player->remaining_walls;

  // Copy MIN player data
  current_state.a_objectives =
      malloc(sizeof(vertex_t) * player->adversary_num_remaining_objectives);
  memcpy(current_state.a_objectives, player->adversary_remaining_objectives,
         sizeof(vertex_t) * player->adversary_num_remaining_objectives);
  current_state.a_origin = player->g->start[!player->color];
  current_state.a_numObjectives = player->adversary_num_remaining_objectives;

  // Copy board state
  current_state.t = gsl_spmatrix_uint_clone(player->g->t);

  // Generate possible moves
  struct state_t *children = childrenStates(MAX, &current_state);
  struct move_t best_move = {.t = NO_TYPE};
  int best_val = INT_MIN;

  // Evaluate each potential move
  for (int i = 0; !is_sentinel(children[i]); i++) {
    int val = MinMax(&children[i], depth, MIN, INT_MIN, INT_MAX);
    if (val > best_val) {
      best_val = val;

      // Determine which type of move led to this state
      if (children[i].max != current_state.max) {
        // It's a movement
        best_move.t = MOVE;
        best_move.c = player->color;
        best_move.m = children[i].max;
      } else {
        // It's a wall placement - identify wall location
        best_move.t = WALL;
        best_move.c = player->color;

        // Compare matrices to find where wall was placed
        for (unsigned int row = 0; row < current_state.t->size1; row++) {
          for (int idx = current_state.t->p[row];
               idx < current_state.t->p[row + 1]; idx++) {
            int col = current_state.t->i[idx];
            int current_val = current_state.t->data[idx];

            // Check corresponding element in child state
            for (int cidx = children[i].t->p[row];
                 cidx < children[i].t->p[row + 1]; cidx++) {
              if (children[i].t->i[cidx] == col) {
                // Found wall edge if value changed to WALL_DIR
                if (children[i].t->data[cidx] == WALL_DIR &&
                    current_val != WALL_DIR) {
                  if (best_move.e[0].fr == 0 && best_move.e[0].to == 0) {
                    best_move.e[0].fr = row;
                    best_move.e[0].to = col;
                  } else {
                    best_move.e[1].fr = row;
                    best_move.e[1].to = col;
                  }
                  break;
                }
              }
            }
          }
        }
      }
    }
  }
  free(children);

  // Clean up temporary resources
  free(current_state.p_objectives);
  free(current_state.a_objectives);
  gsl_spmatrix_uint_free(current_state.t);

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

  // Use Minimax with a fixed search depth of 5
  struct move_t next_move = find_best_move(p, 3);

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

  // Update our internal state with the move we're making
  update(next_move, p);
  return next_move;
}

// Free all allocated resources
void finalize() { finalizeCommon(p); }