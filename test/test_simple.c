#include "../src/common.h"
#include <assert.h>
#include <dlfcn.h>

struct graph_t *graph_create(enum graph_type_t type, unsigned int m);

void free_graph(struct graph_t *);
void test_initialize() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(3, 0);
  for (size_t i = 0; i < 2; i++) {
    struct player_t *p = initializeCommon(i, graph);

    assert(p->color == i);
    assert(p->remaining_objectives == graph->num_objectives);
    // assert(p->remaining_walls == 0);
    assert(p->position == graph->start[i]);
    assert(p->objectives[0] == graph->objectives[0]);
    assert(p->objectives[1] == graph->objectives[1]);
    assert(p->adversary == graph->start[(i + 1) % 2]);

    finalizeCommon(p);
  }
  free_graph(graph);
  printf("OK\n");
}

// test de la fonction distance
//  void test_distance() {
//    printf("%s\t", __func__);
//    struct graph_t *graph = graph_create(3, 0);

//   printf("%d\t", distance(1, 2, graph->t));
//   printf("%d\t", distance(0, 3, graph->t));
//   printf("%d\t", distance(3, 2, graph->t));
//   // assert(distance(1, 2, graph->t) == 2);
//   // assert(distance(0, 3, graph->t) == 2);
//   // assert(distance(3, 2, graph->t) == 1);

//   printf("OK\n");
// }

// void test_dot() {
//   struct graph_t *graph = graph_create(3, 0);
//   dotfile("garphSimple",graph->t);
//   free_graph(graph);
// }

void test_cyclic() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(1, 4);
  int m=4;
  //vertex_t *neighbors_list = neighbors(0, graph->t);
  int k=0;
  for (int i=0 ; i<m-1 ; i++){
    //gsl_spmatrix_uint_set(graph->t, ligne , colonne , E);
    gsl_spmatrix_uint_set(graph->t, i+k , i+k+1 , E); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, i+k+1 , i+k , W);}
  k+= 3;
  for (int j=0 ; j<m-1 ; j++){
    gsl_spmatrix_uint_set(graph->t, j+k , j+k+1 , SE); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, j+k+1 , j+k , NW);}
  k+=3;
  for (int n=0 ; n<m-1 ; n++){
    gsl_spmatrix_uint_set(graph->t, n+k , n+k+1 , SW); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, n+k+1 , n+k , NE);}
  k+=3;
  for (int o=0 ; o<m-1 ; o++){
    gsl_spmatrix_uint_set(graph->t, o+k , o+k+1 , W); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, o+k+1 , o+k , E);}
  k+=3;
  for (int p=0 ; p<m-1 ; p++){
    gsl_spmatrix_uint_set(graph->t, p+k , p+k+1 , NW); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, p+k+1 , p+k , SE);}
  k+=3;
  for (int q=0 ; q<m-2 ; q++){
    gsl_spmatrix_uint_set(graph->t, q+k , q+k+1 , NE); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, q+k+1 , q+k , SW);}
  k+=3; //k=18
  //printf("%d \n" , k);
  gsl_spmatrix_uint_set(graph->t, k-1 , 0 , NE); // i+1 est a l'ouest de i
  gsl_spmatrix_uint_set(graph->t, 0 , k-1 , SW);
  dotfile(graph->t);
  free_graph(graph);
  //free(neighbors_list);
  printf("OK\n");
}

void test_neighbors() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(3, 0);
  vertex_t *neighbors_list = neighbors(0, graph->t);

  assert(neighbors_list[0] == 1);
  assert(neighbors_list[1] == 2);
  assert(neighbors_list[2] == 4);

  free_graph(graph);
  free(neighbors_list);
  printf("OK\n");
}
void test_cyclic() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(1, 4);
  int m=4;
  //vertex_t *neighbors_list = neighbors(0, graph->t);
  int k=0;
  for (int i=0 ; i<m-1 ; i++){
    //gsl_spmatrix_uint_set(graph->t, ligne , colonne , E);
    gsl_spmatrix_uint_set(graph->t, i+k , i+k+1 , E); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, i+k+1 , i+k , W);}
  k+= 3;
  for (int j=0 ; j<m-1 ; j++){
    gsl_spmatrix_uint_set(graph->t, j+k , j+k+1 , SE); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, j+k+1 , j+k , NW);}
  k+=3;
  for (int n=0 ; n<m-1 ; n++){
    gsl_spmatrix_uint_set(graph->t, n+k , n+k+1 , SW); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, n+k+1 , n+k , NE);}
  k+=3;
  for (int o=0 ; o<m-1 ; o++){
    gsl_spmatrix_uint_set(graph->t, o+k , o+k+1 , W); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, o+k+1 , o+k , E);}
  k+=3;
  for (int p=0 ; p<m-1 ; p++){
    gsl_spmatrix_uint_set(graph->t, p+k , p+k+1 , NW); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, p+k+1 , p+k , SE);}
  k+=3;
  for (int q=0 ; q<m-2 ; q++){
    gsl_spmatrix_uint_set(graph->t, q+k , q+k+1 , NE); // i+1 est a l'ouest de i
    gsl_spmatrix_uint_set(graph->t, q+k+1 , q+k , SW);}
  k+=3; //k=18
  //printf("%d \n" , k);
  gsl_spmatrix_uint_set(graph->t, k-1 , 0 , NE); // i+1 est a l'ouest de i
  gsl_spmatrix_uint_set(graph->t, 0 , k-1 , SW);
  dotfile(graph->t);
  free_graph(graph);
  //free(neighbors_list);
  printf("OK\n");
}
void test_graph_triangulaire() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(0, 3);
  assert(graph->num_vertices == 19);
  dotfile("TRIANGULAIRE_M3.dot", graph->t);
  free_graph(graph);

  struct graph_t *graph1 = graph_create(0, 2);
  assert(graph1->num_vertices == 7);
  assert(graph1->num_edges == 12);
  dotfile("TRIANGULAIRE_M2.dot", graph1->t);
  free_graph(graph1);

  struct graph_t *graph2 = graph_create(0, 4);
  dotfile("TRIANGULAIRE_M4.dot", graph2->t);
  assert(graph2->num_vertices == 37);
  free_graph(graph2);

  struct graph_t *graph3 = graph_create(0, 5);
  dotfile("TRIANGULAIRE_M5.dot", graph3->t);
  assert(graph3->num_vertices == 61);
  free_graph(graph3);

  printf("OK\n");
}
typedef struct {
  int q, r;
} pos;
pos nextPos(pos p, int m);
vertex_t posToIndex(pos p, int m);
void test_next_pos4() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(0, 4);
  pos p = {0, 0};
  for (vertex_t i = 0; i < graph->num_vertices; i++) {
    printf("\ni:%u pos: (%d , %d) posToIndex : %u", i, p.q, p.r,
           posToIndex(p, 4));
    p = nextPos(p, 4);
  }
  printf("\n");
  free_graph(graph);
  printf("OK\n");
}
int main() {
  // test_initialize();
  // test_distance();
  test_dot();
  test_neighbors();
  test_graph_triangulaire();
  test_cyclic();
  return 0;
}