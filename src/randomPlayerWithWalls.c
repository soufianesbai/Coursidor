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
char const *get_player_name() { return "MovesNWalls"; }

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

// Chooses randomly between placing a wall or moving, if walls remain
enum move_type_t optimalChoice(unsigned int id, struct state_t *s) {
  return (stateNumWalls(id, s) && (rand() % 2)) ? WALL : MOVE;
}

// Selects a random neighbor vertex to move to, avoiding the opponent's position
vertex_t optimalVertex(unsigned int id, struct state_t *s) {
  vertex_t *possibilities = neighbors(statePos(id, s), stateMatrix(s));
  vertex_t choice;
  vertex_t *adversary_possibilities =
      neighbors(statePos(!id, s), stateMatrix(s));
  size_t count = 0;
  size_t count2 = 0;
  while (possibilities[count] != stateMatrix(s)->size1) {
    count++;
  }
  while (adversary_possibilities[count2] != stateMatrix(s)->size1) {
    count2++;
  }
  if (count) {
    int chosen = 0;
    while (!chosen) {
      int i = rand() % count;
      if (possibilities[i] != statePos(!id, s)) {
        choice = possibilities[i];
        chosen = 1;
      } else {
        i = rand() % count2;
        if (adversary_possibilities[i] != statePos(id, s)) {
          choice = adversary_possibilities[i];
          chosen = 1;
          printf("player %s%c%s jumped %u -> %u -> %u\n", COLOR(id), LETTER(id),
                 RESET_COLOR, statePos(id, s), statePos(id, s), choice);
        }
      }
    }
    free(possibilities);
    free(adversary_possibilities);
    return choice;
  }
  free(possibilities);
  free(adversary_possibilities);
  printf("\nno new position was found !\n");
  return statePos(id, s);
}

// Finds an edge adjacent to the opponent's position where placing a wall
// still allows all objectives to be reachable
struct edge_t *optimalEdge(unsigned int id, struct state_t *s) {
  struct edge_t *edges = (struct edge_t *)malloc(2 * sizeof(struct edge_t));
  vertex_t start = statePos(!id, s);
  gsl_spmatrix_uint *t = stateMatrix(s);
  vertex_t *neighbor_adv = neighbors(start, t);
  size_t l = 0;
  while (1) {
    vertex_t *neighbor = neighbors(start, t);
    for (size_t i = 0; i < t->size1; i++) {
      if (neighbor[i] == t->size1) {
        break;
      }
      for (size_t j = i + 1; j < t->size1; j++) {
        if (neighbor[j] == t->size1) {
          break;
        }
        if (areNeighbors(neighbor[i], neighbor[j], t)) {
          struct data_t *oldData =
              newState(makeWall(id, start, neighbor[i], neighbor[j]), s);
          if (hasValidPathToAllObjectives(s)) {
            edges[0].fr = start;
            edges[0].to = neighbor[i];
            edges[1].fr = start;
            edges[1].to = neighbor[j];
            revertState(s, oldData);
            freeData(oldData);
            free(neighbor);
            free(neighbor_adv);
            return edges;
          }
          revertState(s, oldData);
          freeData(oldData);
        }
      }
    }
    if (l < t->size1 && neighbor_adv[l] < t->size1) {
      start = neighbor_adv[l];
      l++;
    } else {
      start = (start + 1) % t->size1;
    }
    free(neighbor);
  }
}

/* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
 */

struct move_t play(const struct move_t previous_move) {
  return commonPlay(previous_move, id, s, optimalChoice, optimalVertex,
                    optimalEdge);
}

/* Clean up the resources the player has been using. Is called once at
  the end of the game.
* POSTCOND:
* - every allocation done during the calls to `initialize` and `play`
*   functions must have been freed
*/
void finalize() { freeState(s); }