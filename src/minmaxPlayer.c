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

#include "common.h"
#include "graph.h"
#include "move.h"
#include "player.h"

// Define MAX (player) and MIN (opponent)
#define MAX player_id
#define MIN !player_id

struct journey_t {
  vertex_t s, f;   // Start and finish vertices
  size_t distance; // Path distance
  vertex_t *path;  // Array of vertices representing the shortest path
};

// ======================================================================
// Global variable for the player
// ======================================================================

unsigned int player_id;
struct state_t *state;
int num_obj;
int depth = 7;
int advers_placed_a_wall = 0;

const struct state_t *sentinel = (const struct state_t *)0xdeadbeef;

int is_sentinel(const struct state_t *state) { return (state == sentinel); }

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
struct journey_t *closestJourney(unsigned int id, struct state_t *s) {
  // Get player start and origin based on MIN/MAX id
  unsigned int numObjectives = stateNumObj(id, s);
  vertex_t start = statePos(id, s);
  vertex_t origin = stateStart(id, s);

  struct journey_t *closest = NULL;

  // If no objectives remain, path to origin
  if (numObjectives == 0) {
    closest = makeJourney(start, origin, stateMatrix(s));
    return closest; // Return early to avoid handling NULL objectives arrays
  } else {
    // Find shortest path to any remaining objective
    vertex_t *objectives = stateObj(id, s);
    if (objectives == NULL) {
      return NULL; // Safety check
    }

    closest = makeJourney(start, objectives[0], stateMatrix(s));

    // Compare with paths to other objectives and keep the shortest
    for (size_t i = 1; i < numObjectives; i++) {
      struct journey_t *current =
          makeJourney(start, objectives[i], stateMatrix(s));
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
int evaluate_state(struct state_t *s, int depth) {
  if (s == NULL) {
    return 0; // Safety check
  }

  // Win conditions (highest priority)
  if (stateNumObj(player_id, s) == 0 &&
      statePos(player_id, s) == stateStart(player_id, s)) {
    return 200000 * depth; // MAX player wins - increased reward
  }
  if (stateNumObj(!player_id, s) == 0 &&
      statePos(!player_id, s) == stateStart(!player_id, s)) {
    return -200000 * depth; // MIN player wins - increased penalty
  }

  // Calculate shortest paths for both players
  struct journey_t *pj = closestJourney(player_id, s);
  struct journey_t *aj = closestJourney(!player_id, s);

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
  int distance_diff = min_distance - max_distance;

  // Count remaining objectives
  int player_objectives = (int)stateNumObj(player_id, s);
  int opponent_objectives = (int)stateNumObj(!player_id, s);
  int objective_diff = opponent_objectives - player_objectives;
  
  // Calculate progress on objectives
  int obj_progress = num_obj - player_objectives;
  
  // Evaluate mobility/freedom of movement
  int player_mobility = count_neighbors(stateMatrix(s), statePos(player_id, s));
  int opponent_mobility = count_neighbors(stateMatrix(s), statePos(!player_id, s));
  int mobility_diff = player_mobility - opponent_mobility;
  
  // Count remaining walls
  int player_walls = stateNumWalls(player_id, s);
  int opponent_walls = stateNumWalls(!player_id, s);
  int wall_diff = player_walls - opponent_walls;

  // Clean up memory before calculating final score
  freeJourney(pj);
  freeJourney(aj);

  // Weights for evaluation (adjusted for improved balance)
  const int WEIGHT_OBJECTIVES = 25000;
  const int WEIGHT_DISTANCE = 1000;
  const int WEIGHT_PROGRESS = 3000;
  const int WEIGHT_MOBILITY = 500;
  const int WEIGHT_WALLS = 300;
  
  // Calculate weighted score with improved factors
  int score = WEIGHT_OBJECTIVES * objective_diff +
              WEIGHT_DISTANCE * distance_diff +
              WEIGHT_PROGRESS * obj_progress +
              WEIGHT_MOBILITY * mobility_diff +
              WEIGHT_WALLS * wall_diff;
              
  // Boost score if close to winning (few objectives left)
  if (player_objectives <= 1) {
    score += 10000;
  }
  
  // Extra penalty if opponent is close to winning
  if (opponent_objectives <= 1) {
    score -= 12000;
  }

  return score;
}

// ======================================================================
// Generating possible moves
// ======================================================================

// Generate possible move actions (no wall placement)
// Focuses on moves in the optimal direction toward nearest objective
struct move_t *Move_Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {

    return NULL; // Safety check
  }

  vertex_t *valid = valid_moves(id, s);

  int count = 0;
  while (valid[count] != stateMatrix(s)->size1)
    count++;

  struct move_t *result = malloc((count + 1) * sizeof(struct move_t));
  if (result == NULL) {
    return NULL;
  }

  int valid_count = 0;

  for (int i = 0; i < count; i++) {
    if (valid[i] == statePos(!id, s)) {
      continue;
    }

    struct move_t move = makeMove(id, valid[i]);
    if (validAction(id, move, s) == VALID) {
      result[valid_count++] = move;
    }
  }

  result[count].t = NO_TYPE;

  free(valid);

  return result;
}

struct move_t *Smart_Move_Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {
    return NULL; // Safety check
  }

  struct accessibles_t *valid = accessibleFrom(
      statePos(id, s), stateDir(id, s), statePos(!id, s), 1, stateMatrix(s));

  struct move_t *result = malloc((valid->l + 1) * sizeof(struct move_t));
  if (result == NULL) {
    free(valid->v);
    free(valid->d);
    free(valid);
    return NULL;
  }

  int count = 0;

  for (int i = 0; valid->v[i] != stateMatrix(s)->size2; i++) {
    if (valid->v[i] == statePos(!id, s)) {
      continue;
    }

    if (valid->d[i] == stateDir(id, s) ||
        valid->d[i] == next_dir(stateDir(id, s)) ||
        valid->d[i] == prev_dir(stateDir(id, s))) {
      struct move_t move = makeMove(id, valid->v[i]);
      if (validAction(id, move, s) == VALID) {
        result[count++] = move;
      }
    }
  }

  result[count].t = NO_TYPE;

  free(valid->v);
  free(valid->d);
  free(valid);

  return result;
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

struct move_t *Wall_Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {
    return NULL; // Safety check
  }

  // Check if player has walls left
  if (stateNumWalls(id, s) <= 0) {
    struct move_t *no_walls = malloc(sizeof(struct move_t));
    if (no_walls == NULL) {
      return NULL;
    }
    no_walls[0].t = NO_TYPE;
    return no_walls;
  }

  struct move_t *walls = malloc(sizeof(struct move_t) * 7);
  if (walls == NULL) {
    return NULL;
  }

  // Get all neighbors of s
  vertex_t *n = neighbors(statePos(!id, s), stateMatrix(s));
  if (n == NULL) {
    free(walls);
    return NULL;
  }

  int count = 0;

  for (size_t i = 0; n[i] != stateMatrix(s)->size1; i++) {
    for (size_t j = i + 1; n[j] != stateMatrix(s)->size1; j++) {
      struct move_t wall = makeWall(id, statePos(!id, s), n[i], n[j]);
      if (validAction(id, wall, s) == VALID) {
        walls[count++] = wall;
      }
    }
  }
  free(n);

  // Add sentinel value
  walls[count].t = NO_TYPE;
  return walls;
}

// struct move_t *Wall_Children(unsigned int id, struct state_t *s) {
//   if (s == NULL) {
//     return NULL; // Safety check
//   }

//   // Check if player has walls left
//   if (stateNumWalls(id, s) <= 0) {
//     struct move_t *no_walls = malloc(sizeof(struct move_t));
//     if (no_walls == NULL) {
//       return NULL;
//     }
//     no_walls[0].t = NO_TYPE;
//     return no_walls;
//   }

//   // Allocate memory for max 3 moves (2 wall moves + sentinel)
//   struct move_t *walls = malloc(sizeof(struct move_t) * 6);
//   if (walls == NULL) {
//     return NULL;
//   }

//   int count = 0;

//   // Get the vertex in the direction the opponent is facing
//   vertex_t neighbor_in_direction =
//       get_neighbor(statePos(!id, s), stateMatrix(s), stateDir(!id, s));

//   // If neighbor exists
//   if (neighbor_in_direction != stateMatrix(s)->size1) {
//     // Find possible wall placements that involve this edge
//     vertex_t *second_endpoints =
//         possibleWalls(statePos(!id, s), neighbor_in_direction,
//         stateMatrix(s));

//     // Create wall moves from these endpoints
//     if (second_endpoints != NULL) {
//       for (int i = 0; second_endpoints[i] != stateMatrix(s)->size1 && count <
//       2;
//            i++) {
//         struct move_t wall = makeWall(
//             id, statePos(!id, s), neighbor_in_direction,
//             second_endpoints[i]);

//         // Check if the wall is valid
//         if (validAction(id, wall, s) == VALID) {
//           walls[count++] = wall;
//         }
//       }
//       free(second_endpoints);
//     }
//   } else {
//     // Get all neighbors of s
//     vertex_t *n = neighbors(statePos(!id, s), stateMatrix(s));
//     if (n == NULL) {
//       free(walls);
//       return NULL;
//     }

//     int count = 0;

//     for (size_t i = 0; n[i] != stateMatrix(s)->size1; i++) {
//       for (size_t j = i + 1; n[j] != stateMatrix(s)->size1; j++) {
//         struct move_t wall = makeWall(id, statePos(!id, s), n[i], n[j]);
//         if (validAction(id, wall, s) == VALID) {
//           walls[count++] = wall;
//         }
//       }
//     }
//     free(n);
//   }

//   // Add sentinel value
//   walls[count].t = NO_TYPE;
//   return walls;
// }

// ======================================================================
// Generating all moves
// ======================================================================

// Generate both wall and move actions
struct move_t *all_Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {
    return NULL; // Safety check
  }

  struct move_t *moves;
  if (advers_placed_a_wall == 1) {
    moves = Move_Children(id, s);
  } else {
    moves = Smart_Move_Children(id, s);
  }
  struct move_t *walls = Wall_Children(id, s);

  int count_moves = 0;
  int count_walls = 0;
  for (int i = 0; moves[i].t != NO_TYPE; i++)
    count_moves++;
  for (int i = 0; walls[i].t != NO_TYPE; i++)
    count_walls++;

  struct move_t *all_moves =
      malloc((count_moves + count_walls + 1) * sizeof(struct move_t));

  for (int i = 0; i < count_moves; i++)
    all_moves[i] = moves[i];
  for (int i = 0; i < count_walls; i++)
    all_moves[count_moves + i] = walls[i];

  all_moves[count_moves + count_walls].t = NO_TYPE;

  free(moves);
  free(walls);

  return all_moves;
}

// Strategic child state generation based on game situation
struct move_t *Children(unsigned int id, struct state_t *s) {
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
    return all_Children(id, s); // Default to all moves
  }

  // Strategic decision factors
  int player_remaining_objs = stateNumObj(id, s);
  // int opp_remaining_objs = stateNumObj(!id, s);
  // int player_distance = my_path->distance;
  // int opp_distance = opp_path->distance;
  // int player_walls = stateNumWalls(id, s);

  // Clean up paths
  freeJourney(my_path);
  freeJourney(opp_path);

  if (player_remaining_objs == 0) {
    // All objectives completed - focus on movement to origin
    return Move_Children(id, s);
    // } else if ((opp_remaining_objs <= player_remaining_objs ||
    //             (opp_remaining_objs <= player_remaining_objs &&
    //              opp_distance <= player_distance)) &&
    //            player_walls > 0) {
    // } else if (opp_remaining_objs < player_remaining_objs ||
    //            (opp_distance < player_distance - 1) ||
    //            (player_walls > 0 &&
    //             (unsigned int)player_walls >= stateNumWalls(!id, s))) {
    //   // Opponent is ahead or equal - consider walls
      // return all_Children(id, s);
  } else {
    // We're ahead - focus on efficient movement
    return Smart_Move_Children(id, s);
  }
}

// ======================================================================
// Minimax Algorithm with Alpha-Beta Pruning
// ======================================================================
// Sort moves by initial evaluation for better alpha-beta pruning

void sort_states_by_value(struct move_t *moves, struct state_t *s,
                          unsigned int id, int depth) {
  if (!moves)
    return;

  // Count moves
  int count = 0;
  while (moves[count].t != NO_TYPE)
    count++;

  if (count == 0) {
    return; // No moves to sort
  }

  // Calculate initial values for each move
  int *values = malloc(sizeof(int) * count);
  if (!values)
    return;

  for (int i = 0; i < count; i++) {
    // Check for invalid move
    if (moves[i].t == MOVE && moves[i].m == statePos(!moves[i].c, s)) {
      // This is a move to the opponent's position, which should be invalid
      values[i] = (id == player_id) ? INT_MIN : INT_MAX;
      continue;
    }

    struct data_t *d = newState(moves[i], s);
    if (d == NULL) {
      // Handle invalid move
      values[i] = (id == player_id) ? INT_MIN : INT_MAX;
    } else {
      values[i] = evaluate_state(s, depth);
      revertState(s, d);
      freeData(d);
    }
  }

  // Bubble sort moves based on their values (better moves first)
  for (int i = 0; i < count - 1; i++) {
    for (int j = 0; j < count - i - 1; j++) {
      // For MAX, sort in descending order; for MIN, sort in ascending order
      if ((id == player_id && values[j] < values[j + 1]) ||
          (id == !player_id && values[j] > values[j + 1])) {
        // Swap values
        int temp_val = values[j];
        values[j] = values[j + 1];
        values[j + 1] = temp_val;

        // Swap moves (deep copy required)
        struct move_t temp_move = moves[j];
        moves[j] = moves[j + 1];
        moves[j + 1] = temp_move;
      }
    }
  }

  free(values);
}

// Minimax algorithm with alpha-beta pruning
// id: current player (MAX or MIN)
// depth: search depth remaining
// alpha, beta: pruning bounds
int MinMax(struct state_t *s, int depth, unsigned int id, int alpha, int beta) {
  if (s == NULL) {
    return 0; // Safety check
  }

  // Base cases: reached leaf node or game over
  if (depth == 0 ||
      (stateNumObj(player_id, s) == 0 &&
       statePos(player_id, s) == stateStart(player_id, s)) ||
      (stateNumObj(!player_id, s) == 0 &&
       statePos(!player_id, s) == stateStart(!player_id, s))) {
    return evaluate_state(s, depth);
  }

  // Generate possible moves from current state
  struct move_t *children = Children(id, s);
  if (children == NULL || children[0].t == NO_TYPE) {
    free(children);
    // If no valid moves, return a value based on the current player
    return (id == player_id) ? INT_MIN : INT_MAX;
  }

  // Sort moves for better alpha-beta pruning
  sort_states_by_value(children, s, id, depth);

  int best_val = (id == player_id) ? INT_MIN : INT_MAX;

  if (id == MAX) {
    // MAX player tries to maximize score
    for (int i = 0; children[i].t != NO_TYPE; i++) {
      struct data_t *d = newState(children[i], s);
      if (d == NULL) {
        // Skip invalid moves
        continue;
      }

      int val = MinMax(s, depth - 1, MIN, alpha, beta);
      revertState(s, d);
      freeData(d);

      best_val = (val > best_val) ? val : best_val;
      alpha = (best_val > alpha) ? best_val : alpha;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
  } else { // id == MIN
    // MIN player tries to minimize score
    for (int i = 0; children[i].t != NO_TYPE; i++) {
      struct data_t *d = newState(children[i], s);
      if (d == NULL) {
        // Skip invalid moves
        continue;
      }

      int val = MinMax(s, depth - 1, MAX, alpha, beta);
      revertState(s, d);
      freeData(d);

      best_val = (val < best_val) ? val : best_val;
      beta = (best_val < beta) ? best_val : beta;

      // Alpha-beta pruning
      if (beta <= alpha)
        break;
    }
  }

  // Clean up children states
  free(children);
  return best_val;
}

// ======================================================================
// Selecting the best move from the current state using Minimax
// ======================================================================

// Find the best move from current game state using Minimax
struct move_t find_best_move(struct state_t *s, int depth) {
  if (s == NULL) {
    // Return a NO_TYPE move in case of error
    return (struct move_t){.t = NO_TYPE};
  }

  // Generate possible moves
  struct move_t *children = Children(MAX, s);
  if (children == NULL || children[0].t == NO_TYPE) {
    // No valid moves, handle this case
    free(children);
    return (struct move_t){.t = NO_TYPE};
  }

  sort_states_by_value(children, s, MAX, depth);

  struct move_t best_move = {.t = NO_TYPE};
  best_move.e[0].fr = 0;
  best_move.e[0].to = 0;
  best_move.e[1].fr = 0;
  best_move.e[1].to = 0;

  int best_val = INT_MIN;
  int best_move_found = 0; // Flag to track if we found at least one valid move

  // Evaluate each potential move
  for (int i = 0; children[i].t != NO_TYPE; i++) {
    // Verify that move is not trying to move to opponent's position
    if (children[i].t == MOVE && children[i].m == statePos(!children[i].c, s)) {
      continue; // Skip this invalid move
    }

    struct data_t *d = newState(children[i], s);
    if (d == NULL) {
      // Skip invalid moves
      continue;
    }

    int val = MinMax(s, depth - 1, MIN, INT_MIN, INT_MAX);
    revertState(s, d);
    freeData(d);

    if (val > best_val) {
      best_val = val;
      // Copy the move from this child state
      best_move = children[i];
      best_move_found = 1;
    }
  }

  free(children);

  // If no valid move was found through minimax, return NO_TYPE
  if (!best_move_found) {
    return (struct move_t){.t = NO_TYPE};
  }

  return best_move;
}

// ======================================================================
// Player Interface Functions
// ======================================================================

// Return player name
char const *get_player_name() { return "MinMaxPlayer"; }

// Initialize player data
void initialize(unsigned int id, struct graph_t *graph) {
  player_id = id;
  state = initState(graph);
  if (graph->num_vertices > 100)
    depth = 6;
  free_graph(graph);
}

// Main play function - selects and returns next move
struct move_t play(const struct move_t previous_move) {
  // Update our player's state with the previous move
  freeData(newState(previous_move, state));

  if (previous_move.t == WALL)
    advers_placed_a_wall = 1;

  // Use Minimax with a fixed search depth
  struct move_t next_move = find_best_move(state, depth);

  // Fallback strategy if minimax fails to find a move
  if (next_move.t == NO_TYPE) {
    // Move toward closest objective
    vertex_t *path =
        shortestPath(statePos(player_id, state), stateObj(player_id, state)[0],
                     stateMatrix(state));
    if (path != NULL) {
      next_move.t = MOVE;
      next_move.c = player_id;
      next_move.m = path[1]; // Take first step on path
      free(path);
    }
  }

  if (next_move.t == MOVE) {
    printf("\nPlayer %s%c%s is moving to vertex %u\n", COLOR(player_id),
           LETTER(player_id), RESET_COLOR, next_move.m);

    // Verify move is not to opponent's position
    if (next_move.m == statePos(!player_id, state)) {
      printf("ERROR: Trying to move to opponent's position! Choosing another "
             "move.\n");

      // Emergency fallback
      vertex_t *valid = valid_moves(player_id, state);
      int found_valid = 0;
      for (int i = 0; valid[i] != stateMatrix(state)->size1; i++) {
        if (valid[i] != statePos(!player_id, state)) {
          next_move.m = valid[i];
          found_valid = 1;
          break;
        }
      }
      free(valid);

      if (!found_valid) {
        printf("No valid moves found! This should not happen.\n");
      }
    }
  } else if (next_move.t == WALL) {
    printf("\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
           COLOR(player_id), LETTER(player_id), RESET_COLOR, next_move.e[0].fr,
           next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);
  } else {
    printf("\nPlayer %s%c%s is making a NO_TYPE move (ERROR)\n",
           COLOR(player_id), LETTER(player_id), RESET_COLOR);
  }

  // Update our internal state with the move we're making
  freeData(newState(next_move, state));
  num_obj = stateNumObj(player_id, state);
  // printf("%d\n", num_obj);
  return next_move;
}

// Free all allocated resources
void finalize() { freeState(state); }