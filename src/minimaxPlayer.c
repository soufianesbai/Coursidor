#include "common.h"
#include "player.h"
#include <dlfcn.h>

#define MAX 1
#define MIN 0

struct state_t {
  vertex_t player;
  vertex_t adversary;

  vertex_t *p_objectives;
  vertex_t p_original;
  unsigned int p_numObjectives;
  unsigned int p_numWalls;

  vertex_t *a_objectives;
  vertex_t a_original;
  unsigned int a_numObjectives;
  unsigned int a_numWalls;

  gsl_spmatrix_uint *t;
};

size_t distClosestObjective(int id, struct state_t *state) {
  unsigned int numObjectives =
      (id == MIN) ? state->a_numObjectives : state->p_numObjectives;
  vertex_t start = (id == MIN) ? state->adversary : state->player;
  vertex_t original = (id == MIN) ? state->a_original : state->p_original;

  if (!numObjectives)
    return distance(state, original, state->t);

  vertex_t *objectives =
      (id == MIN) ? state->a_objectives : state->p_objectives;

  size_t min_distance = distance(start, objectives[0], state->t);
  vertex_t closest_objective = objectives[0];

  for (size_t i = 1; i < numObjectives; i++) {
    size_t current_distance = distance(start, objectives[i], state->t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = objectives[i];
    }
  }
  return min_distance;
}

int evaluate_state(struct state_t *state) {
  int p_obj_dist = distClosestObjective(MAX, state);
  int a_obj_dist = distClosestObjective(MIN, state);
  int score = 0;

  score += (state->a_numObjectives - state->p_numObjectives) * 100;
  score += (a_obj_dist - p_obj_dist) * 20;
  return score;
}

struct state_t *newState(struct move_t move, const struct state_t *old) {
  struct state_t *new = (struct state_t *)malloc(sizeof(struct state_t));
  new->p_original = old->p_original;
  new->a_original = old->a_original;

  new->player = (move.t == MOVE && move.c == MAX) ? move.m : old->player;
  new->adversary = (move.t == MOVE && move.c == MIN) ? move.m : old->player;

  new->p_objectives = malloc(sizeof(vertex_t) * old->p_numObjectives);
  memcpy(new->p_objectives, old->p_objectives,
         sizeof(vertex_t) * old->p_numObjectives);
  new->p_objectives = malloc(sizeof(vertex_t) * old->p_numObjectives);
  memcpy(new->p_objectives, old->p_objectives,
         sizeof(vertex_t) * old->p_numObjectives);

  new->p_numObjectives = old->p_numObjectives;
  new->p_numWalls = old->p_numWalls;
  new->a_numObjectives = old->a_numObjectives;
  new->a_numWalls = old->a_numWalls;

  new->t = gsl_spmatrix_uint_clone(old->t);

  switch (move.t) {
  case MOVE:
    if (move.c == MAX) {
      checkObjective(new->player, new->p_objectives, &(new->p_numObjectives));
    } else {
      checkObjective(new->adversary, new->a_objectives,
                     &(new->a_numObjectives));
    }
    break;
  case WALL:
    if (move.c == MAX) {
      new->p_numWalls--;
    } else {
      new->a_numWalls--;
    }
    gsl_spmatrix_uint_set(new->t, move.e[0].fr, move.e[0].to, WALL_DIR);
    gsl_spmatrix_uint_set(new->t, move.e[1].fr, move.e[1].to, WALL_DIR);
    break;
  }
}
struct state_t *Move_ChildrenStates(int id, struct state_t *state) {
  vertex_t start = (id == MAX) ? state->player : state->adversary;
  vertex_t *voisins = neighbors(start, state->t);
  struct state_t **result =
      (struct state_t *)malloc(sizeof(struct state_t *) * 7);
  size_t i = 0;
  while (voisins[i] != state->t->size1) {
    result[i] =
        newState((struct move_t){.t = MOVE, .c = id, .m = voisins[i]}, state);
    i++;
  }
  result = realloc(result, sizeof(struct move_t *) * i + 1);
  result[i] = NULL;
  return result;
}
struct state_t *childrenStates(int id, struct state_t *state) {
  if (id == MAX && state->a_numObjectives > state->p_numObjectives)
    return Move_ChildrenStates(id, state);
  if (id == MIN && state->p_numObjectives > state->a_numObjectives)
    return Move_ChildrenStates(id, state);
  return Move_Wall_ChildrenStates(id, state);
}