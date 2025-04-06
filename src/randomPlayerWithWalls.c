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
char const *get_player_name() { return "Random (moving & placing walls)"; }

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
vertex_t *allobjectives;
void initialize(unsigned int player_id, struct graph_t *graph) {
  p = (struct player_t *)malloc(sizeof(struct player_t));
  allobjectives = (vertex_t *)malloc(graph->num_objectives * sizeof(vertex_t));
  for (unsigned int i = 0; i < graph->num_objectives; i++) {
    allobjectives[i] = graph->objectives[i];
  }

  initializeCommon(p, player_id, graph);
}

enum move_type_t optimalChoice(const struct move_t previous_move) {
  // version simple : choisit 'MOVE' toujours
  (void)previous_move;
  return (p->remaining_walls && (rand() % 2)) ? WALL : MOVE;
}

vertex_t optimalVertex(const struct move_t previous_move) {
  // version simple : renvoie un sommet accessible & vide
  (void)previous_move;
  vertex_t *possibilities = neighbors(p->position, p->g->t);
  vertex_t choice;
  vertex_t *adversary_possibilities = neighbors(p->adversary_position, p->g->t);
  size_t count = 0;
  size_t count2 = 0;
  while (possibilities[count] != p->g->t->size1) {
    count++;
  }
  while (adversary_possibilities[count2] != p->g->t->size1) {
    count2++;
  }
  if (count) {
    int chosen = 0;
    while (!chosen) {
      int i = rand() % count;
      if (possibilities[i] != p->adversary_position) {
        choice = possibilities[i];
        chosen = 1;
      } else {
        i = rand() % count2;
        if (adversary_possibilities[i] != p->position) {
          choice = adversary_possibilities[i];
          chosen = 1;
          printf("player %s%c%s jumped %u -> %u -> %u\n", COLOR(p->color),
                 LETTER(p->color), RESET_COLOR, p->position,
                 p->adversary_position, choice);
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
  return p->position;
}
// function that checks if the player and his adversary can reach all objectives
// and their starts
int existpaths() {
  int result = 1;
  vertex_t *path3 =
      shortestPath(p->adversary_position, p->g->start[!p->color], p->g->t);
  vertex_t *path4 = shortestPath(p->position, p->g->start[p->color], p->g->t);
  if (!(path3 && path4)) {
    result = 0;
    free(path3);
    free(path4);
  } else {
    free(path3);
    free(path4);
    for (unsigned int k = 0; k < p->g->num_objectives; k++) {
      vertex_t *path1 = shortestPath(p->position, allobjectives[k], p->g->t);
      if (path1 == NULL) {
        result = 0;
        free(path1);
        break;
      }
      free(path1);
      vertex_t *path2 =
          shortestPath(p->adversary_position, allobjectives[k], p->g->t);
      if (path2 == NULL) {
        result = 0;
        free(path2);
        break;
      }
      free(path2);
    }
  }
  return result;
}
// fonction non utilisée dans la version simple
struct edge_t *optimalEdge(const struct move_t previous_move) {
  (void)previous_move;
  struct edge_t *edges = (struct edge_t *)malloc(2 * sizeof(struct edge_t));
  vertex_t start = p->adversary_position;
  vertex_t *neighbor_adv = neighbors(p->adversary_position, p->g->t);
  size_t l = 0;
  enum dir_t a, b;
  while (1) {
    vertex_t *neighbor = neighbors(start, p->g->t);
    for (size_t i = 0; i < p->g->t->size1; i++) {
      if (neighbor[i] == p->g->t->size1) {
        break;
      }
      for (size_t j = i + 1; j < p->g->t->size1; j++) {
        if (neighbor[j] == p->g->t->size1) {
          break;
        }
        if (areNeighbors(neighbor[i], neighbor[j], p->g->t)) {
          a = set_csr(p->g->t, start, neighbor[j], WALL_DIR);
          b = set_csr(p->g->t, start, neighbor[i], WALL_DIR);
          if (existpaths()) {
            edges[0].fr = start;
            edges[0].to = neighbor[i];
            edges[1].fr = start;
            edges[1].to = neighbor[j];
            set_csr(p->g->t, start, neighbor[j], a);
            set_csr(p->g->t, start, neighbor[i], b);
            free(neighbor);
            free(neighbor_adv);
            return edges;
          }
          set_csr(p->g->t, start, neighbor[j], a);
          set_csr(p->g->t, start, neighbor[i], b);
        }
      }
    }
    if (l < p->g->t->size1 && neighbor_adv[l] < p->g->t->size1) {
      start = neighbor_adv[l];
      l++;
    } else {
      start = (start + 1) % p->g->t->size1;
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
  (void)previous_move;
  assert(p != NULL);
  assert(p->g->t != NULL);
  assert(p->position < p->g->t->size1);

  update(previous_move, p);

  struct move_t next_move;
  next_move.c = p->color;
  enum move_type_t op_choice = optimalChoice(previous_move);

  if (op_choice == MOVE) {
    vertex_t op_vertex = optimalVertex(previous_move);
    next_move.t = MOVE;
    next_move.m = op_vertex;
    p->position = op_vertex;
    checkObjective(op_vertex, p->remaining_objectives,
                   &(p->num_remaining_objectives));
  } else if (op_choice == WALL) {
    struct edge_t *e = optimalEdge(previous_move);
    next_move.t = WALL;
    next_move.e[0] = e[0];
    next_move.e[1] = e[1];
    free(e);
    p->remaining_walls--;
    printf("\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
           COLOR(p->color), LETTER(p->color), RESET_COLOR, next_move.e[0].fr,
           next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);
  } else {
    next_move.t = NO_TYPE;
  }

  update(next_move, p);
  return next_move;
}

/* Clean up the resources the player has been using. Is called once at
  the end of the game.
* POSTCOND:
* - every allocation done during the calls to `initialize` and `play`
*   functions must have been freed
*/
void finalize() {
  finalizeCommon(p);
  free(allobjectives);
}