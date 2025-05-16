#ifndef COMMON_H
#define COMMON_H

#include "graph.h"
#include "move.h"
#include "state.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define VALID 1
#define WRONGID 2
#define INVALIDMOVE 3
#define INVALIDWALL 4
#define WALLSRANOUT 5

struct cost_t {
  int mask;
  size_t l;
  enum dir_t last_d;
};

struct accessibles_t {
  vertex_t *v;
  enum dir_t *d;
  size_t l;
};

struct path_t {
  vertex_t *path;
  enum dir_t *dirs;
  size_t length;
};

struct move_t
commonPlay(const struct move_t previous_move, unsigned int player_id,
           struct state_t *s,
           enum move_type_t (*Choice)(unsigned int, struct state_t *),
           vertex_t (*Vertex)(unsigned int, struct state_t *),
           struct edge_t *(*Edge)(unsigned int, struct state_t *));
void freePathContent(struct path_t path);
struct accessibles_t *accessibleFrom(vertex_t fr, enum dir_t prevDir,
                                     vertex_t jmp, int valid,
                                     gsl_spmatrix_uint *t);
vertex_t *accessiblesInDirection(vertex_t fr, enum dir_t d, int limit,
                                 gsl_spmatrix_uint *t);
struct cost_t cost_GameRules(vertex_t nodes[3], vertex_t *obj, int n,
                             enum dir_t start_dir, gsl_spmatrix_uint *t);
gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t);
gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A);

void print_csr_arrays(const gsl_spmatrix_uint *t);

// void print_cyclic_graph(const gsl_spmatrix_uint *t);

const char *direction_to_string(enum dir_t dir);

enum dir_t get_direction(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

struct edge_t *edgesCompressed(gsl_spmatrix_uint *t);

vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t);

int num_neighbors(vertex_t u, gsl_spmatrix_uint *t);

int has_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type);

vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type);

int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

int isValidWall(struct edge_t e[2], gsl_spmatrix_uint *t);

struct move_t makeWall(int id, vertex_t s, vertex_t f1, vertex_t f2);

struct move_t makeMove(int id, vertex_t to);
vertex_t *shortestPath(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

vertex_t closestObjective(unsigned int id, struct state_t *s);

struct path_t shortestPath_GameRules(vertex_t nodes[3], enum dir_t start_dir,
                                     int valid, gsl_spmatrix_uint *t);
size_t distance_GameRules(vertex_t nodes[3], enum dir_t start_dir, int valid,
                          gsl_spmatrix_uint *t);

vertex_t closestObjective_GameRules(unsigned int id, struct state_t *s);

int hasValidPathToAllObjectives(struct state_t *s);

int can_jump(struct state_t *);

vertex_t *valid_moves(unsigned int id, struct state_t *s);

int is_valid_move(vertex_t u, unsigned int id, struct state_t *s);

void dotfile(char *name, gsl_spmatrix_uint *t);

void dotfile_cyclic(char *name, gsl_spmatrix_uint *t);

void dotfile_holey(char *name, gsl_spmatrix_uint *t);

pos point_to_pos(vertex_t v, int m);

int validAction(unsigned int id, struct move_t move, struct state_t *s);

double heuristique(vertex_t start, vertex_t objective, int m);
size_t heuristiqueSmart(vertex_t start, vertex_t objective, int m);

#endif // COMMON_H