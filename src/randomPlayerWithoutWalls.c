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
char const *get_player_name() { return "justWalls"; }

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

enum move_type_t optimalChoice(const struct move_t previous_move) {
  (void)previous_move;
  // version simple : choisit 'MOVE' toujours
  return MOVE;
}

vertex_t optimalVertex(const struct move_t previous_move) {
  // version simple : renvoie un sommet accessible & vide
  (void)previous_move;
  vertex_t *possibilities = neighbors(statePos(id, s), stateMatrix(s));
  int i = 0;
  while (possibilities[i] != stateMatrix(s)->size1)
    printf(" / %u ", possibilities[i++]);
  printf("\n");
  vertex_t *adversary_possibilities =
      neighbors(statePos(!id, s), stateMatrix(s));
  vertex_t choice;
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
          printf("player %s%c%s jumped\n", COLOR(id), LETTER(id), RESET_COLOR);
        }
      }
    }
    free(adversary_possibilities);
    free(possibilities);
    return choice;
  }
  free(possibilities);
  free(adversary_possibilities);
  printf("\nno new position was found !\n");
  return statePos(id, s);
}
// fonction non utilisée dans la version simple
struct edge_t *optimalEdge(const struct move_t previous_move) {
  (void)previous_move;
  return NULL;
};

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
    vertex_t op_vertex = optimalVertex(previous_move);
    next_move.t = MOVE;
    printf("returned %u \n", op_vertex);
    next_move.m = op_vertex;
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