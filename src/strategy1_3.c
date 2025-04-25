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
char const *get_player_name() { return "Aziz"; }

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
  if (!p->remaining_walls ||
      p->adversary_num_remaining_objectives >= p->num_remaining_objectives)
    return MOVE;

  size_t player_closestObjective_distance =
      distance_GameRules(p->position, playerClosestObjective_GameRules(p),
                         p->adversary_position, p->previous_dir, p->g->t);
  size_t adversary_closestObjective_distance = distance_GameRules(
      p->adversary_position, adversaryClosestObjective_GameRules(p),
      p->position, p->adversary_previous_dir, p->g->t);

  if (player_closestObjective_distance > adversary_closestObjective_distance) {
    return WALL;
  }
  return MOVE;
}

vertex_t *optimalVertex() {

  vertex_t obj = player_closestObjective(p);
  vertex_t *shortest_path = shortestPath(
      p->position, obj,
      p->g->t); // les sommets sont deja verifie "accessible" (pas de wall) mais
                // il reste à verifier que le mouvement vers le sommet choisi
                // est "valide" (selon les regles du jeu)

  vertex_t choice = p->g->t->size1;
  vertex_t pre_choice = p->position;

  unsigned int i = 0;
  while (shortest_path[i] != obj) {
    if (is_valid_move(shortest_path[i + 1], p->position, p->adversary_position,
                      p->previous_dir, p->g->t)) {
      choice = shortest_path[i + 1];
      pre_choice = shortest_path[i];
      // printf("chose %u\n",choice); // just to test smthng
    }
    i++;
  }

  if (choice == p->g->t->size1) {
    pre_choice = p->adversary_position;
    vertex_t *n = neighbors(p->adversary_position, p->g->t);
    size_t l = 0;
    while (n[l++] != p->g->t->size1) {
      if (n[l] != p->position) {
        choice = n[l];
        break;
      }
    }
    free(n);
    if (choice == p->g->t->size1) {
      pre_choice = p->position;
      n = neighbors(p->position, p->g->t);
      size_t k = 0;
      while (n[k++] != p->g->t->size1) {
        if (n[k] != p->adversary_position) {
          choice = n[k];
          break;
        }
      }
    }
    assert(choice < p->g->t->size1);
  }

  free(shortest_path);

  vertex_t *t = (vertex_t *)malloc(2 * sizeof(vertex_t));
  t[0] = pre_choice;
  t[1] = choice;
  return t;
};

struct edge_t *optimalEdge() {
  vertex_t objective = adversary_closestObjective(p);
  vertex_t *adversary_shortestPath =
      shortestPath(p->adversary_position, objective, p->g->t);

  struct edge_t *edges = (struct edge_t *)malloc(2 * sizeof(struct edge_t));

  size_t i = 0;
  while (adversary_shortestPath[i] != objective) {

    vertex_t start = adversary_shortestPath[i];
    vertex_t chosen_edge = adversary_shortestPath[i + 1];
    vertex_t *adv_neighbors = neighbors(start, p->g->t);
    enum dir_t a, b;

    edges[0].fr = start;
    edges[0].to = chosen_edge;
    edges[1].fr = start;
    size_t j = 0;
    while (adv_neighbors[j] != p->g->t->size1) {
      if (areNeighbors(adv_neighbors[j], chosen_edge, p->g->t)) {
        edges[1].to = adv_neighbors[j];
        a = set_csr(p->g->t, start, edges[0].to, WALL_DIR);
        b = set_csr(p->g->t, start, edges[1].to, WALL_DIR);
        if (hasValidPathToAllObjectives(
                p->color, p->position, p->remaining_objectives,
                p->num_remaining_objectives, p->adversary_position,
                p->adversary_remaining_objectives,
                p->adversary_num_remaining_objectives, p->g)) {
          a = set_csr(p->g->t, start, edges[0].to, a);
          b = set_csr(p->g->t, start, edges[1].to, b);
          free(adv_neighbors);
          free(adversary_shortestPath);
          return edges;
        }
        a = set_csr(p->g->t, start, edges[0].to, a);
        b = set_csr(p->g->t, start, edges[1].to, b);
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
  assert(p != NULL);
  assert(p->g->t != NULL);
  assert(p->position < p->g->t->size1);

  update(previous_move, p);
  struct move_t next_move;
  next_move.c = p->color;
  enum move_type_t op_choice = optimalChoice();

  if (op_choice == MOVE) {
    vertex_t *move = optimalVertex();
    next_move.t = MOVE;
    next_move.m = move[1];
    p->previous_dir = get_direction(move[0], move[1], p->g->t);
    free(move);
  } else if (op_choice == WALL) {
    struct edge_t *e = optimalEdge();
    if (e == NULL) {
      vertex_t *move = optimalVertex();
      next_move.t = MOVE;
      next_move.m = move[1];
      p->previous_dir = get_direction(move[0], move[1], p->g->t);
      free(move);
    } else {
      next_move.t = WALL;
      next_move.e[0] = e[0];
      next_move.e[1] = e[1];
      p->remaining_walls--;
      free(e);
      printf(
          "\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
          COLOR(p->color), LETTER(p->color), RESET_COLOR, next_move.e[0].fr,
          next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);
    }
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
void finalize() { finalizeCommon(p); }
