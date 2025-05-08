#ifndef _CORS_GRAPH_H_
#define _CORS_GRAPH_H_

#include <gsl/gsl_spblas.h>
#include <gsl/gsl_spmatrix.h>
#include <gsl/gsl_spmatrix_uint.h>
#include <stddef.h> // Necessary for gsl

#include "move.h"

/* Possible directions of the graph */
enum dir_t {
  NO_EDGE = 0,
  NW = 1,
  NE = 2,
  E = 3,
  SE = 4,
  SW = 5,
  W = 6,
  FIRST_DIR = NW,
  LAST_DIR = W,
  NUM_DIRS = 6,
  WALL_DIR = 7,
};

/* A function to determine the opposite direction of a direction `d` */
static inline enum dir_t opposite_dir(enum dir_t d) {
  return (d == 0) ? 0 : (d >= 4) ? (d - 3) : (d + 3);
}

/* A function to determine the next dir in the counterclockwise order */
static inline enum dir_t next_dir(enum dir_t d) {
  return (d == 0) ? 0 : (d == 1) ? LAST_DIR : (d - 1);
}

/* A function to determine the previous dir in the clockwise order */
static inline enum dir_t prev_dir(enum dir_t d) {
  return (d == 0) ? 0 : (d == LAST_DIR) ? FIRST_DIR : (d + 1);
}

/* The different types of graphs on which the game is played */
enum graph_type_t { TRIANGULAR = 0, CYCLIC = 1, HOLEY = 2 };

/* The representation of a graph */
struct graph_t {
  enum graph_type_t type;    // The type of the graph
  unsigned int num_vertices; // Number of vertices in the graph
  unsigned int num_edges;    // Number of edges in the graph
  gsl_spmatrix_uint *t;      // Sparse matrix of size num_vertices*num_vertices,
                             // t[i][j] > 0 means there is an edge from i to j
                             // t[i][j] == E means that j is EAST of i
                             // t[i][j] == W means that j is WEST of i
                             // and so on
  vertex_t start[NUM_PLAYERS]; // Starting vertices of both players
  unsigned int num_objectives; // Number of objectives in the graph
  vertex_t *objectives;        // Objectives of the graph
};

// fonctions auxiliaires graph Triangulaire
typedef struct {
  int q, r; // q: column
} pos;
vertex_t posToIndex(pos p, int m);
pos indexToPos(vertex_t k, int m);

struct graph_t *graph_create(enum graph_type_t type, unsigned int m);
void free_graph(struct graph_t *);
void visualize_graph(struct graph_t *g, unsigned int obj[2], vertex_t *players);
gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A);
// Macros for visualisation
#define PLAYER1_COLOR "\033[0;32m"
#define PLAYER2_COLOR "\033[0;31m"
#define OBJECTIVE_COLOR "\033[0;33m"
#define RESET_COLOR "\033[0m"
#define COLOR(i)                                                               \
  ((i) == 1 ? PLAYER1_COLOR : (i) == 0 ? PLAYER2_COLOR : OBJECTIVE_COLOR)
#define LETTER(i) (i ? 'B' : 'A')
int isValid(pos p, int m);

#endif // _CORS_GRAPH_H_