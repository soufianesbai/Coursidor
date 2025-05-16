#include "common.h"
#include "player.h"
#include <dlfcn.h>

// global variable holding the player created by 'initialize'
unsigned int id;
struct state_t *s;

//----------------------------------------------------------------

/* Access to player informations
 * RETURNS:
 * - the player name as an [a-zA-Z0-9 -_]* string
 */
char const *get_player_name() { return "Aziz_3"; }

/* Player initialization. Is called once before the start of the game.
 * PARAM:
 * - player_id:    the id of the player, between 0 and NUM_PLAYERS-1
 * - graph:        the graph on which the game is played
 * PRECOND:
 * - `id` is either 0 or 1
 * - `graph` contains an adjacency matrix for the graph of the board,
 *   and this matrix is the responsibility of the player, and in
 *   particular must be freed in `finalize`
 */

void initialize(unsigned int player_id, struct graph_t *graph) {
  id = player_id;
  s = initState(graph);
  free_graph(graph);
}

// Determines whether the player should move or place a wall based on
// the distance to their closest objective compared to that of their opponent.
// Here the distance is calculated using the valid moves according to the game
// rules.
enum move_type_t optimalChoice() {
  if (!stateNumWalls(id, s) || stateNumObj(!id, s) > stateNumObj(id, s))
    return MOVE;

  size_t player_closestObjective_distance = distance_GameRules(
      (vertex_t[3]){statePos(id, s), closestObjective_GameRules(id, s),
                    statePos(!id, s)},
      stateDir(id, s), 1, stateMatrix(s));
  size_t adversary_closestObjective_distance = distance_GameRules(
      (vertex_t[3]){statePos(!id, s), closestObjective_GameRules(!id, s),
                    statePos(id, s)},
      stateDir(!id, s), 1, stateMatrix(s));

  if (player_closestObjective_distance > adversary_closestObjective_distance) {
    return WALL;
  }
  return MOVE;
}

// Returns the best cell to move to by following the shortest path to the
// objective, considering all possible moves allowed by the game rules.
vertex_t optimalVertex() {
  gsl_spmatrix_uint *t = stateMatrix(s);
  vertex_t obj = closestObjective(id, s);
  vertex_t *shortest_path = shortestPath(
      statePos(id, s), obj,
      t); // les sommets sont deja verifie "accessible" (pas de wall) mais
          // il reste à verifier que le mouvement vers le sommet choisi
          // est "valide" (selon les regles du jeu)

  vertex_t choice = t->size1;
  // vertex_t pre_choice = statePos(id,s);

  unsigned int i = 0;
  while (shortest_path[i] != obj) {
    if (is_valid_move(shortest_path[i + 1], id, s)) {
      choice = shortest_path[i + 1];
      // pre_choice = shortest_path[i];
      // printf("chose %u\n",choice); // just to test smthng
    }
    i++;
  }

  if (choice == t->size1) {
    // pre_choice = statePos(!id,s);
    vertex_t *n = neighbors(statePos(!id, s), t);
    size_t l = 0;
    while (n[l++] != t->size1) {
      if (n[l] != statePos(id, s)) {
        choice = n[l];
        break;
      }
    }
    free(n);
    if (choice == t->size1) {
      // pre_choice = statePos(id,s);
      n = neighbors(statePos(id, s), t);
      size_t k = 0;
      while (n[k++] != t->size1) {
        if (n[k] != statePos(!id, s)) {
          choice = n[k];
          break;
        }
      }
    }
    assert(choice < t->size1);
  }

  free(shortest_path);

  // vertex_t *y = (vertex_t *)malloc(2 * sizeof(vertex_t));
  // y[0] = pre_choice;
  // y[1] = choice;
  return choice;
};

// Find a pair of edges to place a wall that would slow down
// the opponent without blocking all possible paths.
struct edge_t *optimalEdge() {
  gsl_spmatrix_uint *t = stateMatrix(s);
  vertex_t objective = closestObjective(!id, s);
  vertex_t *adversary_shortestPath =
      shortestPath(statePos(!id, s), objective, t);

  struct edge_t *edges = (struct edge_t *)malloc(2 * sizeof(struct edge_t));

  size_t i = 0;
  while (adversary_shortestPath[i] != objective) {

    vertex_t start = adversary_shortestPath[i];
    vertex_t chosen_edge = adversary_shortestPath[i + 1];
    vertex_t *adv_neighbors = neighbors(start, t);

    edges[0].fr = start;
    edges[0].to = chosen_edge;
    edges[1].fr = start;
    size_t j = 0;
    while (adv_neighbors[j] != t->size1) {
      if (areNeighbors(adv_neighbors[j], chosen_edge, t)) {
        edges[1].to = adv_neighbors[j];
        struct data_t *oldData =
            newState(makeWall(id, start, chosen_edge, adv_neighbors[i]), s);
        if (hasValidPathToAllObjectives(s)) {
          revertState(s, oldData);
          freeData(oldData);
          free(adv_neighbors);
          free(adversary_shortestPath);
          return edges;
        }
        revertState(s, oldData);
        freeData(oldData);
      }
      j++;
    }
    free(adv_neighbors);
    i++;
  }
  free(adversary_shortestPath);
  free(edges);
  return NULL;
}
/* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
 */

struct move_t play(const struct move_t previous_move) {

  freeData(newState(previous_move, s));
  struct move_t next_move;
  next_move.c = id;
  enum move_type_t op_choice = optimalChoice(previous_move);

  if (op_choice == MOVE) {
    vertex_t move = optimalVertex();
    next_move.t = MOVE;
    next_move.m = move;
  } else if (op_choice == WALL) {
    struct edge_t *e = optimalEdge();
    if (e == NULL) {
      vertex_t move = optimalVertex();
      next_move.t = MOVE;
      next_move.m = move;
    } else {
      next_move.t = WALL;
      next_move.e[0] = e[0];
      next_move.e[1] = e[1];
      free(e);
      printf(
          "\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
          COLOR(id), LETTER(id), RESET_COLOR, next_move.e[0].fr,
          next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);
    }
  } else {
    next_move.t = NO_TYPE;
  }
  freeData(newState(next_move, s));
  return next_move;
}

/* Clean up the resources the player has been using. Is called once at
  the end of the game.
* POSTCOND:
* - every allocation done during the calls to `initialize` and `play`
*   functions must have been freed
*/
void finalize() { freeState(s); }