#include "common.h"
#include "player.h"
#include <dlfcn.h>

struct player_t *p;

char const *get_player_name() { return "Amin"; }

void initialize(unsigned int player_id, struct graph_t *graph) {
  p = (struct player_t *)malloc(sizeof(struct player_t));
  initializeCommon(p, player_id, graph);
}

enum move_type_t optimalChoice() {
  if (!p->remaining_walls)
    return MOVE;

  size_t adversary_closestObjective_distance =
      distance(p->adversary_position, adversary_closestObjective(p), p->g->t);

  if (adversary_closestObjective_distance == 1) {
    return WALL;
  }
  return MOVE;
}

struct edge_t *optimalWall() {
  /* J'ai besoin de savoir la position de l'adversaire par rapport a l'objectif,
  et est ce que l'objective se trouve aux extrimités du graphe ou pas.*/
  vertex_t ACO =
      adversary_closestObjective(p); // ACO: adversary closest objective
  struct edge_t *wall = malloc(sizeof(struct edge_t) * 2);
  if (p->g->type == TRIANGULAR || p->g->type == HOLEY) {
    wall[0].fr = ACO;
    wall[0].to = p->adversary_position;
    wall[1].fr = ACO;
    if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) == E) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the right low or high corner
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
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               W) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the left low or high corner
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
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               SE) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the low left or right corner
        if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
          wall[1].to = get_neighbor(ACO, p->g->t, W);
          return wall;
        } else { // ACO at the left corner
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        }
      } else {
        wall[1].to = get_neighbor(ACO, p->g->t, W);
        return wall;
      }
    }

    else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) == SW) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the low left or right corner
        if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, W);
          return wall;
        } else { // ACO at the left corner
          wall[1].to = get_neighbor(ACO, p->g->t, E);
          return wall;
        }
      } else {
        wall[1].to = get_neighbor(ACO, p->g->t, W);
        return wall;
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               NE) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the high left or right corner
        if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
          wall[1].to = get_neighbor(ACO, p->g->t, W);
          return wall;
        } else { // ACO at the left corner
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        }
      } else {
        wall[1].to = get_neighbor(ACO, p->g->t, W);
        return wall;
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               NW) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the high left or right corner
        if (has_neighbor(ACO, p->g->t, W)) { // ACO is at the right corner
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, W);
          return wall;
        } else { // ACO at the left corner
          wall[1].to = get_neighbor(ACO, p->g->t, E);
          return wall;
        }
      } else {
        wall[1].to = get_neighbor(ACO, p->g->t, E);
        return wall;
      }
    }
  } else { // Cyclic
    if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) == E) {
      if (num_neighbors(ACO, p->g->t) ==
          3) { // means that ACO is at the right low, medium or high corner
        if (has_neighbor(ACO, p->g->t,
                         NE)) { // ACO is at the lowest or medium corner
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NE);
          return wall;
        } else { // ACO at the highest corner
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SE);
          return wall;
        }
      } else { // ACO is not at the top
        if (has_neighbor(ACO, p->g->t, NW)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NE);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SE);
          return wall;
        }
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               W) {
      if (num_neighbors(ACO, p->g->t) == 3) {
        if (has_neighbor(ACO, p->g->t, NE)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NW);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SW);
          return wall;
        }
      } else {
        if (has_neighbor(ACO, p->g->t, NE)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NW);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SE);
          return wall;
        }
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               NW) {
      if (num_neighbors(ACO, p->g->t) == 3) {
        if (has_neighbor(ACO, p->g->t, E)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NE);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, W);
          return wall;
        }
      } else {
        wall[1].fr = p->adversary_position;
        wall[1].to = get_neighbor(p->adversary_position, p->g->t, NE);
        return wall;
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               NE) {
      if (num_neighbors(ACO, p->g->t) == 3) {
        if (has_neighbor(ACO, p->g->t, W)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, NW);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        }
      } else {
        wall[1].fr = p->adversary_position;
        wall[1].to = get_neighbor(p->adversary_position, p->g->t, NW);
        return wall;
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               SE) {
      if (num_neighbors(ACO, p->g->t) == 3) {
        if (has_neighbor(ACO, p->g->t, E)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SW);
          return wall;
        }
      } else {
        if (has_neighbor(p->adversary_position, p->g->t, E)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        }
        wall[1].fr = p->adversary_position;
        wall[1].to = get_neighbor(p->adversary_position, p->g->t, SW);
        return wall;
      }
    } else if (gsl_spmatrix_uint_get(p->g->t, p->adversary_position, ACO) ==
               SW) {
      if (num_neighbors(ACO, p->g->t) == 3) {
        if (has_neighbor(ACO, p->g->t, W)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, E);
          return wall;
        } else {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, SE);
          return wall;
        }
      } else {
        if (has_neighbor(p->adversary_position, p->g->t, W)) {
          wall[1].fr = p->adversary_position;
          wall[1].to = get_neighbor(p->adversary_position, p->g->t, W);
          return wall;
        }
        wall[1].fr = p->adversary_position;
        wall[1].to = get_neighbor(p->adversary_position, p->g->t, SE);
        return wall;
      }
    }
  }
}

// fonction non utilisée dans la version simple
struct edge_t *optimalEdge(const struct move_t previous_move) {
  (void)previous_move;
  return NULL;
};

vertex_t optimalVertex() {
  vertex_t obj = player_closestObjective(p);
  vertex_t *player_shortestPath = shortestPath(p->position, obj, p->g->t);
  vertex_t choice = player_shortestPath[1];
  if (choice == p->adversary_position) {
    if (p->adversary_position == obj) {
      vertex_t *neighbor = neighbors(obj, p->g->t);
      choice = neighbor[0];
      free(neighbor);
    } else {
      choice = player_shortestPath[2];
    }
  }

  free(player_shortestPath);
  return choice;
};

struct move_t play(const struct move_t previous_move) {
  assert(p != NULL);
  assert(p->g->t != NULL);
  assert(p->position < p->g->t->size1);

  update(previous_move, p);
  struct move_t next_move;
  next_move.c = p->color;
  enum move_type_t op_choice = optimalChoice();

  if (op_choice == MOVE) {
    vertex_t op_vertex = optimalVertex();
    next_move.t = MOVE;
    next_move.m = op_vertex;
    p->position = op_vertex;
    checkObjective(op_vertex, p->remaining_objectives,
                   &(p->num_remaining_objectives));
  } else if (op_choice == WALL) {
    struct edge_t *e = optimalWall();
    next_move.t = WALL;
    next_move.e[0] = e[0];
    next_move.e[1] = e[1];
    free(e);
    p->remaining_walls--;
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
