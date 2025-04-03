#ifndef COMMON_H
#define COMMON_H

#include "graph.h"
#include "move.h"
#include <assert.h>
#include <stdio.h>

#include <string.h>

#define PLAYER1_COLOR "\033[0;32m"
#define PLAYER2_COLOR "\033[0;31m"
#define RESET_COLOR "\033[0m"
#define COLOR(i) (i ? PLAYER2_COLOR : PLAYER1_COLOR)
#define LETTER(i) (i ? 'B' : 'A')

struct player_t {
  enum player_color_t color;
  vertex_t position;
  unsigned int remaining_walls;
  unsigned int remaining_objectives;
  vertex_t *objectives;
  vertex_t adversary;
  vertex_t start;
  gsl_spmatrix_uint *t;
  int m;
};

void initializeCommon(struct player_t *p, unsigned int player_id,
                      struct graph_t *graph);
void update(const struct move_t previous_move, struct player_t *p);
int checkObjective(struct player_t *p);
size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
struct edge_t *edgesCompressed(gsl_spmatrix_uint *t);
vertex_t closest_objective(struct player_t *p, gsl_spmatrix_uint *t);
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t);
void visualize_graph(struct player_t *p);
void dotfile(char *name, gsl_spmatrix_uint *t);
void finalizeCommon(struct player_t *p);
gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t);

#endif // COMMON_H