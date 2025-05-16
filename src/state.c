#include "state.h"
#include <assert.h>
#include <string.h>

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
  int checkedObj; // au max 3
  vertex_t obj[3];
};

// Removes a vertex from the list of remaining objectives if it matches pos.
// Returns 1 if removed, 0 otherwise.
int removeObjective(vertex_t pos, vertex_t *remaining_objectives,
                    unsigned int *n) {
  // checking if we are on one of the remaining objectives
  unsigned int k = *n;
  for (unsigned int i = 0; i < k; i++) {
    if (remaining_objectives[i] == pos) {
      for (unsigned int j = i; j < (k - 1); j++) {
        remaining_objectives[j] = remaining_objectives[j + 1];
      }
      *n = k - 1;
      return 1;
    }
  }
  return 0;
}

// Checks if the movement from nodes[0] to nodes[1] is valid according to game
// rules, and updates remaining objectives accordingly.
void checkObjective(vertex_t nodes[3], enum dir_t prevDir,
                    vertex_t *remaining_objectives, unsigned int *n,
                    gsl_spmatrix_uint *t, struct data_t *x) {
  int count = 0;
  vertex_t fr = nodes[0];
  vertex_t to = nodes[1];
  enum dir_t d[6] = {NW, NE, E, SE, SW, W};
  int limit[6] = {1, 1, 1, 1, 1, 1};
  vertex_t currentList[5] = {UINT_MAX, UINT_MAX, UINT_MAX, UINT_MAX, UINT_MAX};

  for (int i = 0; i < 6; i++) {
    if (d[i] == prevDir) {
      limit[i] = 3;
    } else if (d[i] == prev_dir(prevDir) || d[i] == next_dir(prevDir)) {
      limit[i] = 2;
    }
  }
  for (int i = 0; i < 6; i++) { // toute les directions
    vertex_t current = fr;
    for (int j = 0; j < limit[i]; j++) { // on s'arrete à la limite des moves
                                         // valides dans cette direction
      vertex_t next = t->size1;
      for (int k = t->p[current]; k < t->p[current + 1];
           k++) { // find next neighbor in the same direction
        if ((enum dir_t)t->data[k] == d[i]) {
          next = t->i[k];
          break;
        }
      }
      if (next == t->size1) { // if no neighbor found in this direction we quit
        break;
      } else {
        currentList[count] = next;
        count++;
        current = next;
      }
      if (current == to) { // if we reach the destination
        break;
      }
    }
    if (current == to) { // if we reach the destination
      break;
    }
    count = 0;
  }

  if (count == 0 && gsl_spmatrix_uint_get(t, nodes[2], to) != WALL_DIR &&
      gsl_spmatrix_uint_get(t, nodes[2], to) !=
          NO_EDGE) { // case of jumping over the adversary
    currentList[count++] = to;
  }

  // for (int i = 0; i < count; i++) {
  //   printf("currentList[%d] = %u ", i, currentList[i]);
  // }
  // printf("\n");
  x->checkedObj = 0;
  for (int i = 0; i < count; i++) {
    if (currentList[i] == nodes[2])
      continue; // we jumped over the adversary
    int k = removeObjective(currentList[i], remaining_objectives, n);
    if (k) {
      assert(x->checkedObj < 3);
      x->obj[x->checkedObj] = currentList[i];
      x->checkedObj++;
    }
  }
}

// Sets the value at position (i, j) in a CSR sparse matrix and returns the old
// value. Returns NUM_DIRS on invalid input.
enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
                   enum dir_t val) {
  if (!mat || i >= mat->size1 || (unsigned int)j >= mat->size1) {
    fprintf(stderr, "Invalid indices or NULL matrix.\n");
    return NUM_DIRS;
  }
  unsigned int row_start = mat->p[i];
  unsigned int row_end = mat->p[i + 1];
  for (unsigned int k = row_start; k < row_end; k++) {
    if ((vertex_t)(mat->i[k]) == j &&
        mat->data[k] != val) { // Found the edge (i, j)
      unsigned int old_val = mat->data[k];
      mat->data[k] = val;
      return old_val;
    }
  }
  return val;
}

// Finds the direction to move to reach 'to' vertex from the current position
// using up to two steps.
enum dir_t findDirectionTwice(vertex_t to, unsigned int id, struct state_t *s) {

  enum dir_t d0 = s->directions[id];
  enum dir_t d1 = next_dir(s->directions[id]);
  enum dir_t d2 = prev_dir(s->directions[id]);
  vertex_t fr = s->p[id];
  vertex_t fr0 = UINT_MAX;
  vertex_t fr1 = UINT_MAX;
  vertex_t fr2 = UINT_MAX;
  for (int i = s->t->p[fr]; i < s->t->p[fr + 1]; i++) {
    if (s->t->data[i] == d0) {
      fr0 = s->t->i[i];
    }
    if (s->t->data[i] == d1) {
      fr1 = s->t->i[i];
    }
    if (s->t->data[i] == d2) {
      fr2 = s->t->i[i];
    }
  }
  if (fr0 != UINT_MAX) {
    enum dir_t d = gsl_spmatrix_uint_get(s->t, fr0, to);
    if (d == d0)
      return d0;
  }
  if (fr1 != UINT_MAX) {
    enum dir_t d = gsl_spmatrix_uint_get(s->t, fr1, to);
    if (d == d1)
      return d1;
  }
  if (fr2 != UINT_MAX) {
    enum dir_t d = gsl_spmatrix_uint_get(s->t, fr2, to);
    if (d == d2)
      return d2;
  }
  return NO_EDGE;
}

// Finds the direction to reach 'to' vertex using exactly three consecutive
// steps.
enum dir_t findDirectionThree(vertex_t to, unsigned int id, struct state_t *s) {
  enum dir_t d0 = s->directions[id];
  vertex_t fr = s->p[id];
  vertex_t fr1 = UINT_MAX;
  vertex_t fr2 = UINT_MAX;
  for (int i = s->t->p[fr]; i < s->t->p[fr + 1]; i++) {
    if (s->t->data[i] == d0) {
      fr1 = s->t->i[i];
    }
  }
  if (fr1 == UINT_MAX) {
    return NO_EDGE;
  }
  for (int i = s->t->p[fr1]; i < s->t->p[fr1 + 1]; i++) {
    if (s->t->data[i] == d0) {
      fr2 = s->t->i[i];
    }
  }
  if (fr2 == UINT_MAX) {
    return NO_EDGE;
  }
  enum dir_t d = gsl_spmatrix_uint_get(s->t, fr2, to);
  if (d == d0) {
    return d0;
  }
  return NO_EDGE;
}

// Finds the direction related to jumping over the adversary to reach 'to'.
enum dir_t findDirectionJump(vertex_t to, unsigned int id, struct state_t *s) {
  // vertex_t fr = s->p[id];
  vertex_t adv = s->p[!id];
  // assert(gsl_spmatrix_uint_get(s->t, fr, adv) != WALL_DIR &&
  //        gsl_spmatrix_uint_get(s->t, fr, adv) != NO_EDGE);
  return gsl_spmatrix_uint_get(s->t, adv, to);
}

// Determines the direction from the current position to 'to', trying multiple
// methods. Asserts that the direction is valid and not a wall.
enum dir_t findDirection(vertex_t to, unsigned int id, struct state_t *s) {
  assert(s->p[id] != to);

  enum dir_t d = gsl_spmatrix_uint_get(s->t, s->p[id], to);
  if (d == WALL_DIR || d == NO_EDGE) {
    d = findDirectionTwice(to, id, s);
  }
  if (d == NO_EDGE) {
    d = findDirectionThree(to, id, s);
  }
  if (d == NO_EDGE) {
    d = findDirectionJump(to, id, s);
  }
  // assert(d != NO_EDGE && d != WALL_DIR);
  assert(d != WALL_DIR);
  return d;
}

// Initializes a new game state from the given graph structure.
struct state_t *initState(struct graph_t *g) {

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

  s->numWalls[0] = g->num_edges / 16;
  s->numWalls[1] = g->num_edges / 16;

  s->move.t = NO_TYPE;

  return s;
}

// Returns the sparse matrix representing the state graph.
gsl_spmatrix_uint *stateMatrix(struct state_t *s) { return s->t; }

// Returns the position of the player with the given id in the state.
vertex_t statePos(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->p[id];
}

// Returns the current direction of the player with the given id.
enum dir_t stateDir(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->directions[id];
}

// Returns a pointer to the list of objectives for the player with the given id.
vertex_t *stateObj(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->objectives[id];
}

// Returns the starting position of the player with the given id.
vertex_t stateStart(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->start[id];
}

// Returns the number of remaining objectives for the player with the given id.
unsigned int stateNumObj(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->numObjectives[id];
}

// Returns the number of walls remaining for the player with the given id.
unsigned int stateNumWalls(unsigned int id, struct state_t *s) {
  assert(id <= 1);
  return s->numWalls[id];
}
/////////////////////////////////////////////////////////////////////////////

// Creates a new state based on a move applied to an old state, updating
// positions and objectives.
struct data_t *newState(struct move_t move, struct state_t *old) {
  struct data_t *x = malloc(sizeof(*x));
  x->oldMove = old->move;
  // Apply move effects on the new state
  switch (move.t) {
  case MOVE:
    x->p = old->p[move.c];
    x->dir = old->directions[move.c];

    checkObjective(
        (vertex_t[3]){old->p[move.c], move.m, statePos(!(move.c), old)},
        old->directions[move.c], old->objectives[move.c],
        &(old->numObjectives[move.c]), old->t, x);

    old->directions[move.c] = findDirection(move.m, move.c, old);
    old->p[move.c] = move.m;
    break;
  case WALL:
    old->numWalls[move.c]--;
    x->d[0] = set_csr(old->t, move.e[0].fr, move.e[0].to, WALL_DIR);
    set_csr(old->t, move.e[0].to, move.e[0].fr, WALL_DIR);
    x->d[1] = set_csr(old->t, move.e[1].fr, move.e[1].to, WALL_DIR);
    set_csr(old->t, move.e[1].to, move.e[1].fr, WALL_DIR);
    break;
  case NO_TYPE:
    break;
  }
  // Record the move that led to this state
  old->move = move;
  return x;
}

// Reverts the given state to a previous one using saved data from oldData.
void revertState(struct state_t *s, struct data_t *oldData) {
  if (s->move.t == NO_TYPE) {
    return;
  }
  struct move_t move = s->move;
  switch (move.t) {
  case MOVE:
    s->p[move.c] = oldData->p;
    s->directions[move.c] = oldData->dir;
    for (int i = 0; i < oldData->checkedObj; i++) {
      s->objectives[move.c][s->numObjectives[move.c]] = oldData->obj[i];
      s->numObjectives[move.c]++;
    }
    break;
  case WALL:
    s->numWalls[move.c]++;
    set_csr(s->t, move.e[0].fr, move.e[0].to, oldData->d[0]);
    set_csr(s->t, move.e[0].to, move.e[0].fr, opposite_dir(oldData->d[0]));

    set_csr(s->t, move.e[1].fr, move.e[1].to, oldData->d[1]);
    set_csr(s->t, move.e[1].to, move.e[1].fr, opposite_dir(oldData->d[1]));
    break;
  case NO_TYPE:
    break;
  }
  s->move = oldData->oldMove;
}

// Sets the direction of the player with the given id in the state.
void setDir(unsigned int id, struct state_t *s, enum dir_t d) {
  assert(id <= 1);
  s->directions[id] = d;
}

// Frees memory associated with a state, including objectives and sparse matrix.
void freeState(struct state_t *s) {
  if (s) {
    free(s->objectives[0]);
    free(s->objectives[1]);
    gsl_spmatrix_uint_free(s->t);
    free(s);
  }
}

// Frees memory allocated for a data_t structure.
void freeData(struct data_t *d) { free(d); }