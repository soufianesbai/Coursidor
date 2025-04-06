#include "move.h"
#include "graph.h"

int is_valid_move(struct move_t move, gsl_spmatrix_uint *t) {
  // Check if the move is valid
  if (move.t == MOVE) {
    return move.m <= t->size1;
  }
  if (move.t == WALL) {
    return move.e[0].fr <= t->size1 && move.e[0].to <= t->size1 &&
           move.e[1].fr <= t->size1 && move.e[1].to <= t->size1;
  }
  return 1;
}



