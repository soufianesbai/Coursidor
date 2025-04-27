#ifndef _MinMax_
#define _MinMax_

#include "common.h"
#include "graph.h"
#include "move.h"
#include "player.h"

// Define MAX (player) and MIN (opponent)
#define MAX 1
#define MIN 0
// #define MIN !(p->color)
// #define MAX (p->color)

// ======================================================================
// Data structures for game state and journey
// ======================================================================

// STATE: Represents the complete game state
struct stateMM_t {
  // Players positions on the board
  vertex_t max; // Position of player (MAX)
  vertex_t min; // Position of opponent (MIN)

  // Objectives and origins for each player
  vertex_t *p_objectives;       // Remaining objectives for MAX player to visit
  vertex_t p_origin;            // Starting cell for MAX player
  unsigned int p_numObjectives; // Number of remaining objectives for MAX
  unsigned int p_numWalls;      // Number of walls available for MAX player

  vertex_t *a_objectives; // Remaining objectives for MIN player (opponent)
  vertex_t a_origin;      // Starting cell for MIN player
  unsigned int a_numObjectives; // Number of remaining objectives for MIN
  unsigned int a_numWalls;      // Number of walls available for MIN player

  // Current board
  gsl_spmatrix_uint *t;

  // The move that led to this state
  struct move_t move;
};

// JOURNEY: Represents a path between two vertices
struct journey_t {
  vertex_t s, f;   // Start and finish vertices
  size_t distance; // Path distance
  vertex_t *path;  // Array of vertices representing the shortest path
};

int is_sentinel(const struct stateMM_t state);

extern const struct stateMM_t sentinel;

vertex_t *shortestPath(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
struct journey_t *makeJourney(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
void freeJourney(struct journey_t *j);
struct journey_t *closestJourney(unsigned int id, struct stateMM_t *s);
int count_neighbors(const gsl_spmatrix_uint *t, vertex_t v);
gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A);
int newStateMM(struct stateMM_t *new, struct move_t move,
               const struct stateMM_t *old);
void freeStateContents(struct stateMM_t *s);
void freeStateMM(struct stateMM_t *s);
void freeStateArray(struct stateMM_t *states);

#endif // _MinMax_