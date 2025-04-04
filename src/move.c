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

// TODO: compute all possible moves based on the previous move
// vertex_t *possible_moves(struct graph_t *graph, struct move_t *previous_move)
// {
//   // si le déplacement se fait dans la même direction que le mouvement
//   // précédent, le pion peut se déplacer jusqu'à une distance 3 dans la même
//   // direction; si le déplacement se fait dans une direction à 30° du
//   mouvement
//   // précédent, le pion peut se déplacer jusqu'à une distance 2 dans la même
//   // direction; sinon le déplacement se déplace sur un sommet voisin.

//   // Saut par dessus l'adversaire peut être réalisé que dans le cas où le
//   pion
//   // de l'adversaire est adjacent au pion du joueur. Dans ce cas, celui-ci
//   peut
//   // choisir de déplacer son pion en sautant par dessus l'adversaire. La
//   // position d'arrivée doit dans ce cas être une case adjacente à la
//   position
//   // de l'adversaire, sans être la position de départ.

//   vertex_t *t[10];

//   return t;
// }
