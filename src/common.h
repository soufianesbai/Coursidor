#ifndef COMMON_H
#define COMMON_H

#include "graph.h"
#include "move.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

struct player_t {
  enum player_color_t color;
  vertex_t position;
  enum dir_t previous_dir;
  unsigned int remaining_walls;
  unsigned int num_remaining_objectives;
  vertex_t *remaining_objectives;
  vertex_t adversary_position;
  unsigned int adversary_num_remaining_objectives;
  vertex_t *adversary_remaining_objectives;
  enum dir_t adversary_previous_dir;
  struct graph_t *g;
  int m;
};

typedef struct {
  int q, r;
} pos;

gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t);
gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A);

enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
                   enum dir_t val);

void print_csr_arrays(const gsl_spmatrix_uint *t);

// void print_cyclic_graph(const gsl_spmatrix_uint *t);

void initializeCommon(struct player_t *p, unsigned int player_id,
                      struct graph_t *graph);

const char *direction_to_string(enum dir_t dir);

enum dir_t get_direction(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

void update(const struct move_t previous_move, struct player_t *p);

int checkObjective(vertex_t pos, vertex_t *remaining_objectives,
                   unsigned int *n);

struct edge_t *edgesCompressed(gsl_spmatrix_uint *t);

vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t);

int num_neighbors(vertex_t u, gsl_spmatrix_uint *t);

int has_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type);

vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type);

int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

int isValidWall(struct edge_t e1, struct edge_t e2, gsl_spmatrix_uint *t);

struct move_t makeWall(int id, vertex_t s, vertex_t f1, vertex_t f2);

vertex_t *shortestPath(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);

vertex_t player_closestObjective(struct player_t *p);

vertex_t adversary_closestObjective(struct player_t *p);
vertex_t *shortestPath_GameRules(vertex_t fr, vertex_t to,
                                 vertex_t opponent_pos, enum dir_t start_dir,
                                 gsl_spmatrix_uint *t);
size_t distance_GameRules(vertex_t fr, vertex_t to, vertex_t opponent_pos,
                          enum dir_t start_dir, gsl_spmatrix_uint *t);

vertex_t playerClosestObjective_GameRules(struct player_t *p);
vertex_t adversaryClosestObjective_GameRules(struct player_t *p);

int hasValidPathToAllObjectives(enum player_color_t c, vertex_t p, vertex_t *o,
                                unsigned int n_o, vertex_t a, vertex_t *a_o,
                                unsigned int n_a_o, struct graph_t *g);

int can_jump(vertex_t player_pos, vertex_t opponent_pos, gsl_spmatrix_uint *t);

vertex_t *valid_moves(vertex_t player_pos, vertex_t adver_pos,
                      enum dir_t previous_dir, gsl_spmatrix_uint *t);

int is_valid_move(vertex_t u, vertex_t player_pos, vertex_t adver_pos,
                  enum dir_t previous_dir, gsl_spmatrix_uint *t);

int is_valid_action(struct move_t move, enum dir_t previous_dir, vertex_t p,
                    vertex_t *o, unsigned int n_o, vertex_t a, vertex_t *a_o,
                    unsigned int n_a_o, struct graph_t *g);

int is_accessible(vertex_t u, vertex_t player_pos, gsl_spmatrix_uint *t);

void dotfile(char *name, gsl_spmatrix_uint *t);

void dotfile_cyclic(char *name, gsl_spmatrix_uint *t);

pos point_to_pos(vertex_t v, int m);

void finalizeCommon(struct player_t *p);

#endif // COMMON_H