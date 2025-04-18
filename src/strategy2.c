#include "common.h"
#include "player.h"
#include <dlfcn.h>

// global variable holding the player created by 'initialize'
struct player_t *p;

//----------------------------------------------------------------

/* Access to player informations
 * RETURNS:
 * - the player name as an [a-zA-Z0-9 -_]* string
 */
char const *get_player_name() { return "Amine"; }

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

enum move_type_t optimalChoice() {
  if (!p->remaining_walls)
    return MOVE;

  size_t adversary_closestObjective_distance =
      distance(p->adversary_position, adversary_closestObjective(p), p->g->t);

  if (adversary_closestObjective_distance == WALL) {
    return WALL;
  }
  return MOVE;
}

// vertex_t optimalVertex(const struct move_t previous_move) {
// version simple : renvoie un sommet accessible & vide
// (void)previous_move;
// vertex_t *possibilities = neighbors(p->position, p->g->t);
// vertex_t *adversary_possibilities = neighbors(p->adversary_position,
// p->g->t); vertex_t choice; size_t count = 0; size_t count2 = 0; while
// (possibilities[count] != p->g->t->size1) {
//   count++;
// }
// while (adversary_possibilities[count2] != p->g->t->size1) {
//   count2++;
// }
// if (count) {
//   int chosen = 0;
//   while (!chosen) {
//     int i = rand() % count;
//     if (possibilities[i] != p->adversary_position) {
//       choice = possibilities[i];
//       chosen = 1;
//     } else {
//       i = rand() % count2;
//       if (adversary_possibilities[i] != p->position) {
//         choice = adversary_possibilities[i];
//         chosen = 1;
//         printf("player %s%c%s jumped\n", COLOR(p->color), LETTER(p->color),
//                RESET_COLOR);
//       }
//     }
//   }
//   free(adversary_possibilities);
//   free(possibilities);
//   return choice;
// }
// free(possibilities);
// free(adversary_possibilities);
// printf("\nno new position was found !\n");
// return p->position;
// }

struct edge_t *optimalWall() {
  /* J'ai besoin de savoir la position de l'adversaire par rapport a l'objectif,
  et est ce que l'objective se trouve aux extrimités du graphe ou pas.*/
  vertex_t ACO =
      adversary_closestObjective(p); // ACO: adversary closest objective
  if (p->remaining_walls != 0) {
    struct edge_t *wall = malloc(sizeof((struct edge_t) * 2));
    if (p->g->type == TRIANGULAR) {
      wall[0].fr = ACO;
      wall[0].to = p->adversary_position;
      wall[1].fr = ACO;
      if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == E) {
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the right low or high corner
          if (has_neighbor(ACO, p->g->t, NW)) { // ACO is at the lowest corner
            wall[1].to = get_neighbor(ACO, p->g->t, NW);
            return wall;
          } else { // ACO at the highest corner
            wall[1].to = get_neighbor(ACO, p->g->t, SW);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, NW);
          return wall;
        }
      } else if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == W) {
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the left low or high corner
          if (has_neighbor(ACO, p->g->t, NW)) { // ACO is at the lowest corner
            wall[1].to = get_neighbor(ACO, p->g->t, NE);
            return wall;
          } else { // ACO at the highest corner
            wall[1].to = get_neighbor(ACO, p->g->t, SE);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, NE);
          return wall;
        }
      }
      else if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == SE){
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the low left or right corner
          if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
            wall[1].to = get_neighbor(ACO, p->g->t, W);
            return wall;
          } else { // ACO at the left corner
            wall[1].to = get_neighbor(p->adversary_position , p->g->t , E);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, W);
          return wall;
        }
      }

      else if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == SW){
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the low left or right corner
          if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
            wall[1].to = get_neighbor(p->adversary_position , p->g->t, W);
            return wall;
          } else { // ACO at the left corner
            wall[1].to = get_neighbor(ACO, p->g->t, E);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, W);
          return wall;
        }
      }
      else if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == NE){
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the high left or right corner
          if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
            wall[1].to = get_neighbor(ACO , p->g->t, W);
            return wall;
          } else { // ACO at the left corner
            wall[1].to = get_neighbor(p->adversary_position , p->g->t, E);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, W);
          return wall;
        }
      }
      else if (gsl_matrix_get(p->g->t, p->adversary_position, ACO) == NW){
        if (num_neighbors(ACO, p->g->t) == 3) { // means that ACO is at the high left or right corner
          if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
            wall[1].to = get_neighbor(p->adversary_position , p->g->t, W);
            return wall;
          } else { // ACO at the left corner
            wall[1].to = get_neighbor(ACO , p->g->t, E);
            return wall;
          }
        } else {
          wall[1].to = get_neighbor(ACO, p->g->t, E);
          return wall;
        }
      }
    }
  }
  else
    return;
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


 
// struct move_t play(const struct move_t previous_move) {
//   assert(p != NULL);
//   assert(p->g->t != NULL);
//   assert(p->position < p->g->t->size1);

//   update(previous_move, p);
//   struct move_t next_move;
//   next_move.c = p->color;
//   enum move_type_t op_choice = optimalChoice(previous_move);

//   if (op_choice == MOVE) {
//     vertex_t op_vertex = optimalVertex(previous_move);
//     next_move.t = MOVE;
//     next_move.m = op_vertex;
//     p->position = op_vertex;
//     checkObjective(op_vertex, p->remaining_objectives,
//                    &(p->num_remaining_objectives));
//   } else if (op_choice == WALL) {
//     struct edge_t *e = optimalEdge(previous_move);
//     next_move.t = WALL;
//     next_move.e[0] = e[0];
//     next_move.e[1] = e[1];
//     p->remaining_walls--;
//   } else {
//     next_move.t = NO_TYPE;
//   }

//   update(next_move, p);
//   return next_move;
// }

/* Clean up the resources the player has been using. Is called once at
  the end of the game.
* POSTCOND:
* - every allocation done during the calls to `initialize` and `play`
*   functions must have been freed
*/
void finalize() { finalizeCommon(p); }
