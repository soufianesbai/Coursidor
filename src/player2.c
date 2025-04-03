#include "common.h"
#include "player.h"
#include <dlfcn.h>

// global variable holding the player created by 'initialize'
static struct player_t *p;

//----------------------------------------------------------------

/* Access to player informations
 * RETURNS:
 * - the player name as an [a-zA-Z0-9 -_]* string
 */
char const *get_player_name() { return "Anass"; }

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
  p = (struct player_t *)malloc(sizeof(struct player_t));
  initializeCommon(p, player_id, graph);
}
enum move_type_t optimalChoice(const struct move_t previous_move) {
  // version simple : choisit 'MOVE' toujours
  return MOVE;
}

vertex_t optimalVertex(const struct move_t previous_move) {
  // version simple : renvoie un sommet accessible & vide
  vertex_t *possibilities = neighbors(p->position, p->t);
  vertex_t choice;
  size_t count = 0;
  while (possibilities[count] != p->t->size1) {
    count++;
  }
  if (count) {
    int chosen = 0;
    while (!chosen) {
      int i = rand() % count;
      if (possibilities[i] != p->adversary) {
        choice = possibilities[i];
        chosen = 1;
      }
    }
    free(possibilities);
    return choice;
  }
  free(possibilities);
  printf("\nno new position was found !\n");
  return p->position;
}
// fonction non utilisée dans la version simple
struct edge_t *optimalEdge(const struct move_t previous_move) { return NULL; };

/* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
 */
void visualize_graph();
struct move_t play(const struct move_t previous_move) {
  assert(p != NULL);
  assert(p->t != NULL);
  assert(p->position < p->t->size1); 
  
  update(previous_move, p);

  if (previous_move.t == NO_TYPE) {
    printf("Initial graph : \n\n");
    visualize_graph(p);
    printf("\n");
  }
  struct move_t next_move;
  next_move.c = p->color;
  enum move_type_t op_choice = optimalChoice(previous_move);

  if (op_choice == MOVE) {
    vertex_t op_vertex = optimalVertex(previous_move);
    next_move.t = MOVE;
    next_move.m = op_vertex;
    p->position = op_vertex;
    if (checkObjective(p))
      next_move.t = NO_TYPE;
  } else if (op_choice == WALL) {
    struct edge_t *e = optimalEdge(previous_move);
    next_move.t = WALL;
    next_move.e[0] = e[0];
    next_move.e[1] = e[1];
    p->remaining_walls--;
  } else {
    next_move.t = NO_TYPE;
  }
  update(next_move, p);
  visualize_graph(p);
  return next_move;
}

/* Clean up the resources the player has been using. Is called once at
  the end of the game.
* POSTCOND:
* - every allocation done during the calls to `initialize` and `play`
*   functions must have been freed
*/
void finalize() { finalizeCommon(p); }
