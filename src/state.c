#include "state.h"
#include <assert.h>

// STATE: Represents the complete game state
struct state_t {
  vertex_t p[NUM_PLAYERS];

  vertex_t *objectives[NUM_PLAYERS];
  vertex_t start[NUM_PLAYERS];
  unsigned int numObjectives[NUM_PLAYERS];
  unsigned int numWalls[NUM_PLAYERS];
  enum dir_t directions[NUM_PLAYERS];

  gsl_spmatrix_uint *t;

  struct move_t move;
};

struct data_t {
  vertex_t p;
  enum dir_t dir;
  struct move_t oldMove;
  enum dir_t d[2];
  int onObjective;
};

struct state_t *initState(struct graph_t *g) {

  int m = (g->num_edges - 3 * g->num_vertices - 3) / 6;

  struct state_t *s = malloc(sizeof(*s));

  memcpy(s->p, g->start, NUM_PLAYERS * sizeof(vertex_t));

  memcpy(s->start, g->start, NUM_PLAYERS * sizeof(vertex_t));

  s->numObjectives[0] = g->num_objectives;
  s->numObjectives[1] = g->num_objectives;

  s->objectives[0] = malloc(g->num_objectives * sizeof(vertex_t));
  s->objectives[1] = malloc(g->num_objectives * sizeof(vertex_t));
  memcpy(s->objectives[0], g->objectives, g->num_objectives * sizeof(vertex_t));
  memcpy(s->objectives[1], g->objectives, g->num_objectives * sizeof(vertex_t));

  s->directions[0] = 0;
  s->directions[1] = 0;

  s->t = gsl_spmatrix_uint_clone(g->t);

  s->numWalls[0] = g->num_edges / (m * m) - 1;
  s->numWalls[1] = g->num_edges / (m * m) - 1;

  s->move.t = NO_TYPE;

  return s;
}

// function for getting basic infos

gsl_spmatrix_uint *stateMatrix(struct state_t *s) { return s->t; }
vertex_t statePos(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->p[id];
}

enum dir_t stateDir(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->directions[id];
}
vertex_t *stateObj(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->objectives[id];
}
vertex_t stateStart(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->start[id];
}
unsigned int stateNumObj(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->numObjectives[id];
}
unsigned int stateNumWalls(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->numWalls[id];
}

/////////////////////////////////////////////////////////////////////////////

struct data_t *newState(struct move_t move, struct state_t *old) {
  struct data_t *x = malloc(sizeof(*x));
  x->oldMove = old->move;
  // Apply move effects on the new state
  switch (move.t) {
  case MOVE:
    x->p = old->p[move.c];
    old->p[move.c] = move.m;
    x->dir = old->directions[move.c];
    old->directions[move.c] =
        get_direction(old->p[move.c], old->p[move.c], old->t);
    x->onObjective = checkObjective(old->p[move.c], old->objectives[move.c],
                                    &(old->numObjectives[move.c]));
    break;
  case WALL:
    old->numWalls[move.c]--;
    x->d[0] = set_csr(old->t, move.e[0].fr, move.e[0].to, WALL_DIR);
    x->d[1] = set_csr(old->t, move.e[1].fr, move.e[1].to, WALL_DIR);
    break;
  case NO_TYPE:
    break;
  }
  // Record the move that led to this state
  old->move = move;
  return x;
}

void revertState(struct state_t *s, struct data_t *oldData) {
  if (s->move.t == NO_TYPE) {
    return;
  }
  struct move_t move = s->move;
  switch (move.t) {
  case MOVE:
    s->p[move.c] = oldData->p;
    s->directions[move.c] = oldData->dir;
    if (oldData->onObjective) {
      (s->objectives[move.c])[s->numObjectives[move.c]++] = move.m;
    }
    break;
  case WALL:
    s->numWalls[move.c]++;
    set_csr(s->t, move.e[0].fr, move.e[0].to, oldData->d[0]);
    set_csr(s->t, move.e[1].fr, move.e[1].to, oldData->d[1]);
    break;
  case NO_TYPE:
    break;
  }
  s->move = oldData->oldMove;
}
// Free memory allocated for a state
void freeState(struct state_t *s) {
  if (s) {
    free(s->objectives[0]);
    free(s->objectives[1]);
    gsl_spmatrix_uint_free(s->t);
    free(s);
  }
}

void freeData(struct data_t *d) { free(d); }