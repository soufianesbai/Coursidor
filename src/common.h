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
  unsigned int remaining_walls;
  unsigned int num_remaining_objectives;
  vertex_t *remaining_objectives;
  vertex_t adversary_position;
  unsigned int adversary_num_remaining_objectives;
  vertex_t *adversary_remaining_objectives;
  struct graph_t *g;
  int m;
};

gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t);
enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
                   enum dir_t val);
void print_csr_arrays(const gsl_spmatrix_uint *t);
void initializeCommon(struct player_t *p, unsigned int player_id,
                      struct graph_t *graph);
void update(const struct move_t previous_move, struct player_t *p);
int checkObjective(vertex_t pos, vertex_t *remaining_objectives,
                   unsigned int *n);
struct edge_t *edgesCompressed(gsl_spmatrix_uint *t);
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t);
int num_neighbors(vertex_t u, gsl_spmatrix_uint *t);
int has_neighbor(vertex_t u, gsl_spmatrix_uint *t , enum move_type_t type);
vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum move_type_t type);
int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
vertex_t *shortestPath(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
vertex_t player_closestObjective(struct player_t *p);
vertex_t adversary_closestObjective(struct player_t *p);
int hasValidPathToAllObjectives(struct player_t *p);
int can_jump(vertex_t player_pos, vertex_t opponent_pos, gsl_spmatrix_uint *t);

vertex_t *accessible_vertices(struct player_t *p, enum dir_t previous_dir,
                              gsl_spmatrix_uint *t);
void dotfile(char *name, gsl_spmatrix_uint *t);
void dotfile_cyclic(char *name, gsl_spmatrix_uint *t);
void finalizeCommon(struct player_t *p);

#endif // COMMON_H