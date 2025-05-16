#include <assert.h>
#include <dlfcn.h>
#include <gsl/gsl_spblas.h>
#include <gsl/gsl_spmatrix.h>
#include <gsl/gsl_spmatrix_uint.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h> // Required for GSL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "graph.h"
#include "move.h"
#include "player.h"

// Define constants for current player (MAX) and opponent (MIN)
#define MAX player_id
#define MIN !player_id

// ======================================================================
// Journey data structure to represent a path from a start to a goal vertex
// ======================================================================

struct journey_t {
  vertex_t s, f;       // Start and finish vertices
  size_t distance;     // Path length (number of steps)
  vertex_t *path;      // Path as an array of vertices
};

// ======================================================================
// Global variables
// ======================================================================

unsigned int player_id;              // ID of the current player
struct state_t *state;               // Current game state
int num_obj;                         // Initial number of objectives
int depth = 5;                       // Default search depth for Minimax
int advers_placed_a_wall = 0;        // Flag to track if opponent placed a wall

// Special sentinel state to mark invalid or end-of-path states
const struct state_t *sentinel = (const struct state_t *)0xdeadbeef;

// Check if a state is the sentinel value
int is_sentinel(const struct state_t *state) {
  return (state == sentinel);
}

// ======================================================================
// Journey Management Functions
// ======================================================================

// Allocate and initialize a journey from vertex u to v using board matrix t
struct journey_t *makeJourney(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  struct journey_t *journey = malloc(sizeof(*journey));
  if (!journey)
    return NULL;

  journey->s = u;
  journey->f = v;

  // Compute the shortest path between u and v
  journey->path = shortestPath(u, v, t);
  if (journey->path == NULL) {
    free(journey);
    return NULL;
  }

  // Compute the length of the path
  size_t path_len = 0;
  while (journey->path[path_len] != v && path_len < SIZE_MAX) {
    path_len++;
  }
  journey->distance = path_len;
  return journey;
}

// Free the memory used by a journey
void freeJourney(struct journey_t *j) {
  if (j) {
    free(j->path);
    free(j);
  }
}

// Compute the shortest journey to the closest objective or start
struct journey_t *closestJourney(unsigned int id, struct state_t *s) {
  unsigned int numObjectives = stateNumObj(id, s);
  vertex_t start = statePos(id, s);
  vertex_t origin = stateStart(id, s);

  struct journey_t *closest = NULL;

  if (numObjectives == 0) {
    // No more objectives: go back to the starting point
    return makeJourney(start, origin, stateMatrix(s));
  } else {
    vertex_t *objectives = stateObj(id, s);
    if (!objectives)
      return NULL;

    closest = makeJourney(start, objectives[0], stateMatrix(s));

    for (size_t i = 1; i < numObjectives; i++) {
      struct journey_t *current = makeJourney(start, objectives[i], stateMatrix(s));
      if (current && (closest == NULL || current->distance < closest->distance)) {
        if (closest)
          freeJourney(closest);
        closest = current;
      } else if (current) {
        freeJourney(current);
      }
    }
  }
  return closest;
}

// ======================================================================
// State Evaluation Function for Minimax Algorithm
// ======================================================================

// Count the number of accessible neighbors for a vertex in matrix t
int count_neighbors(const gsl_spmatrix_uint *t, vertex_t v) {
  int count = 0;
  if (t == NULL || v >= t->size1) {
    return 0;
  }

  for (int i = t->p[v]; i < t->p[v + 1]; i++) {
    if (t->data[i] == WALL_DIR) // Skip wall-blocked edges
      continue;
    count++;
  }
  return count;
}

// Evaluate the current state and return a heuristic score
int evaluate_state(struct state_t *s, int depth) {
  if (s == NULL)
    return 0;

  // Win conditions
  if (stateNumObj(player_id, s) == 0 &&
      statePos(player_id, s) == stateStart(player_id, s)) {
    return 150000 * depth; // MAX player wins
  }
  if (stateNumObj(!player_id, s) == 0 &&
      statePos(!player_id, s) == stateStart(!player_id, s)) {
    return -150000 * depth; // MIN player wins
  }

  struct journey_t *pj = closestJourney(player_id, s);
  struct journey_t *aj = closestJourney(!player_id, s);

  if (!pj || !aj) {
    if (pj) freeJourney(pj);
    if (aj) freeJourney(aj);
    return 0;
  }

  int max_distance = (int)pj->distance;
  int min_distance = (int)aj->distance;
  int distance_diff = min_distance - max_distance;

  int objective_diff = (int)stateNumObj(!player_id, s) -
                       (int)stateNumObj(player_id, s);

  int obj_evolution = num_obj - (int)stateNumObj(player_id, s);

  freeJourney(pj);
  freeJourney(aj);

  const int WEIGHT_OBJECTIVES = 20000;
  const int WEIGHT_DISTANCE = 500;
  const int WEIGHT_EVOLUTION = 2000;

  int score = WEIGHT_OBJECTIVES * objective_diff +
              WEIGHT_DISTANCE * distance_diff +
              obj_evolution * WEIGHT_EVOLUTION;

  return score;
}

// ======================================================================
// Move Generation (Player Movement)
// ======================================================================

// Generate valid moves for a player, excluding walls
struct move_t *Move_Children(unsigned int id, struct state_t *s) {
  if (s == NULL)
    return NULL;

  vertex_t *valid = valid_moves(id, s);

  int count = 0;
  while (valid[count] != stateMatrix(s)->size1)
    count++;

  struct move_t *result = malloc((count + 1) * sizeof(struct move_t));
  if (result == NULL)
    return NULL;

  int valid_count = 0;

  for (int i = 0; i < count; i++) {
    if (valid[i] == statePos(!id, s)) {
      continue; // Prevent moving to opponent's position
    }

    struct move_t move = makeMove(id, valid[i]);
    if (validAction(id, move, s) == VALID) {
      result[valid_count++] = move;
    }
  }

  result[valid_count].t = NO_TYPE; // Mark end of move array

  free(valid);

  return result;
}

// Generate smarter moves by considering direction toward objectives
struct move_t *Smart_Move_Children(unsigned int id, struct state_t *s) {
  if (s == NULL)
    return NULL;

  struct accessibles_t *valid = accessibleFrom(
    statePos(id, s),
    stateDir(id, s),
    statePos(!id, s),
    1,
    stateMatrix(s)
  );

  struct move_t *result = malloc((valid->l + 1) * sizeof(struct move_t));
  if (result == NULL) {
    free(valid->v);
    free(valid->d);
    free(valid);
    return NULL;
  }

  int count = 0;

  for (int i = 0; valid->v[i] != stateMatrix(s)->size2; i++) {
    if (valid->v[i] == statePos(!id, s))
      continue;

    // Prefer directions that align with or are close to the player's current direction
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
// Wall Move Generation
// ======================================================================

// Find possible L-shape wall configurations starting from edge (s, f)
vertex_t *possibleWalls(vertex_t s, vertex_t f, gsl_spmatrix_uint *t) {
  if (t == NULL || s >= t->size1 || f >= t->size1) {
    return NULL;
  }

  size_t count = 0;
  vertex_t *seconds = malloc(sizeof(vertex_t) * 3);
  if (seconds == NULL)
    return NULL;

  vertex_t *n = neighbors(s, t);
  if (n == NULL) {
    free(seconds);
    return NULL;
  }

  size_t i = 0;
  while (n[i] != t->size1 && count < 2) {
    if (areNeighbors(n[i], f, t)) {
      seconds[count++] = n[i];
    }
    i++;
  }

  seconds[count] = t->size1; // Sentinel value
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

// This version of Wall_Children return only two walls in the same direction of
// the opponent struct move_t *Wall_Children(unsigned int id, struct state_t *s)
// {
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

// Generate all possible moves (basic or smart) and all wall placements.
// This function merges both types of actions into one list of children.
struct move_t *all_Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {
    return NULL; // Safety check: null state
  }

  // Choose move generation strategy based on opponent's last action
  struct move_t *moves = (advers_placed_a_wall == 1) ? Move_Children(id, s)
                                                     : Smart_Move_Children(id, s);

  struct move_t *walls = Wall_Children(id, s); // Generate wall actions

  // Count valid moves and walls
  int count_moves = 0;
  int count_walls = 0;
  for (int i = 0; moves[i].t != NO_TYPE; i++) count_moves++;
  for (int i = 0; walls[i].t != NO_TYPE; i++) count_walls++;

  // Allocate space for all actions + final NO_TYPE
  struct move_t *all_moves =
      malloc((count_moves + count_walls + 1) * sizeof(struct move_t));

  // Merge move actions into result
  for (int i = 0; i < count_moves; i++) {
    all_moves[i] = moves[i];
  }

  // Merge wall actions into result
  for (int i = 0; i < count_walls; i++) {
    all_moves[count_moves + i] = walls[i];
  }

  // Mark end of array with sentinel
  all_moves[count_moves + count_walls].t = NO_TYPE;

  // Clean up temporary arrays
  free(moves);
  free(walls);

  return all_moves;
}

// Generate next possible actions based on current strategy.
// - If we're done with objectives, only move to the origin.
// - If opponent is ahead or equal and we have walls, consider all actions.
// - Otherwise, favor smarter movements (optimize path).
struct move_t *Children(unsigned int id, struct state_t *s) {
  if (s == NULL) {
    return NULL; // Safety check
  }

  struct journey_t *my_path = closestJourney(id, s);       // Our path
  struct journey_t *opp_path = closestJourney(!id, s);      // Opponent's path

  // In case shortest path computation failed, fallback to all options
  if (!my_path || !opp_path) {
    if (my_path) freeJourney(my_path);
    if (opp_path) freeJourney(opp_path);
    return all_Children(id, s);
  }

  // Strategic variables
  int player_remaining_objs = stateNumObj(id, s);
  int opp_remaining_objs = stateNumObj(!id, s);
  int player_distance = my_path->distance;
  int opp_distance = opp_path->distance;
  int player_walls = stateNumWalls(id, s);

  // Clean up journeys
  freeJourney(my_path);
  freeJourney(opp_path);

  // Decision-making based on game state
  if (player_remaining_objs == 0) {
    return Move_Children(id, s); // Only move to origin
  }

  // If opponent ahead or equal, or walls give advantage, use all strategies
  if (opp_remaining_objs < player_remaining_objs ||
      (opp_distance < player_distance - 1) ||
      (player_walls > 0 &&
       (unsigned int)player_walls >= stateNumWalls(!id, s))) {
    return all_Children(id, s);
  }

  // Default: optimize path without walls
  return Smart_Move_Children(id, s);
}

// ======================================================================
// Minimax Algorithm with Alpha-Beta Pruning
// ======================================================================
// Evaluate and sort moves for better alpha-beta pruning efficiency.
// The best-evaluated moves will be considered first in MinMax.
void sort_states_by_value(struct move_t *moves, struct state_t *s,
                          unsigned int id, int depth) {
  if (!moves) return;

  // Count how many moves are available
  int count = 0;
  while (moves[count].t != NO_TYPE) count++;
  if (count == 0) return;

  // Allocate score array
  int *values = malloc(sizeof(int) * count);
  if (!values) return;

  for (int i = 0; i < count; i++) {
    // Ignore moves leading to illegal player positions
    if (moves[i].t == MOVE && moves[i].m == statePos(!moves[i].c, s)) {
      values[i] = (id == player_id) ? INT_MIN : INT_MAX;
      continue;
    }

    // Simulate state transition
    struct data_t *d = newState(moves[i], s);
    if (d == NULL) {
      values[i] = (id == player_id) ? INT_MIN : INT_MAX;
    } else {
      values[i] = evaluate_state(s, depth); // Static evaluation
      revertState(s, d);
      freeData(d);
    }
  }

  // Bubble sort: better moves go first depending on player role
  for (int i = 0; i < count - 1; i++) {
    for (int j = 0; j < count - i - 1; j++) {
      bool should_swap = (id == player_id && values[j] < values[j + 1]) ||
                         (id == !player_id && values[j] > values[j + 1]);
      if (should_swap) {
        int tmp_val = values[j];
        values[j] = values[j + 1];
        values[j + 1] = tmp_val;

        struct move_t tmp_move = moves[j];
        moves[j] = moves[j + 1];
        moves[j + 1] = tmp_move;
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
  return next_move;
}

// Free all allocated resources
void finalize() { freeState(state); }