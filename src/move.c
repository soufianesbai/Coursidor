#include "move.h"
#include "graph.h"
#include "player.h"

// TODO: check if the move is legal
int is_valid_move(struct move *move, vertex_t *start) {
  // il faut que toutes les cases (arrivée, et cases intermédiaires en cas de
  // déplacement d'une longueur ≥ 1) soient valides (i.e correspondent à une
  // arête du graphe) et libres (i.e pas d'adversaire dessus).
}

// TODO: compute all possible moves based on the previous move
vertex_t *possible_moves(struct graph_t *graph, struct move *previous_move) {
  // si le déplacement se fait dans la même direction que le mouvement
  // précédent, le pion peut se déplacer jusqu'à une distance 3 dans la même
  // direction; si le déplacement se fait dans une direction à 30° du mouvement
  // précédent, le pion peut se déplacer jusqu'à une distance 2 dans la même
  // direction; sinon le déplacement se déplace sur un sommet voisin.

  // Saut par dessus l'adversaire peut être réalisé que dans le cas où le pion
  // de l'adversaire est adjacent au pion du joueur. Dans ce cas, celui-ci peut
  // choisir de déplacer son pion en sautant par dessus l'adversaire. La
  // position d'arrivée doit dans ce cas être une case adjacente à la position
  // de l'adversaire, sans être la position de départ.

  vertex_t *t[10];

  return t;
}

enum move_type_t optimal_choice(struct graph_t *graph) {
  // TODO: retourner le type de mouvement optimal
  // soit MOVE soit WALL
}
struct move optimal_vertex(struct graph_t *graph, vertex_t *possible_moves) {
  // TODO: retourner le sommet optimal pour le deplacement
}

struct edge_t *optimal_edge(struct graph_t *graph) {
  // TODO: retourner les 2 arêtes optimals pour la construction d'un mur
}