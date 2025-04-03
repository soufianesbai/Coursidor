#include "../src/common.h"
#include <assert.h>
#include <dlfcn.h>

struct graph_t *graph_create(enum graph_type_t type, unsigned int m);
void free_graph(struct graph_t *);

gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t){
  unsigned int n = t->size1;
  gsl_spmatrix_uint *normal = gsl_spmatrix_uint_alloc(n, n);
  for (unsigned int i = 0; i < n; i++) {
    for (int j = t->p[i]; j < t->p[i + 1]; j++) {
      unsigned int col = t->i[j];
      unsigned int val = t->data[j];
      gsl_spmatrix_uint_set(normal, i, col, val);
    }
  }
  return normal;
}

void test_initialize() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(3, 0);
  for (size_t i = 0; i < 2; i++) {
    struct player_t *p = (struct player_t *)malloc(sizeof(struct player_t));
    initializeCommon(p, i, graph);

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


void print_neighbors(gsl_spmatrix_uint *t, unsigned int size, unsigned int i) {
  printf("[ ");
  for (unsigned int k = 0; k < size; k++) {
    if (gsl_spmatrix_uint_get(t, i, k) != 0) {
      printf("%u ", k);
    }
  }
  printf("]\n");
}

void test_cyclic() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(1, 5);
  gsl_spmatrix_uint *t = csrToNormal(graph->t);
  for (unsigned int i = 0; i < 12 * 5 - 18; i++) {
    printf("%u : ", i);
    print_neighbors(graph->t, graph->num_vertices, i);
  }
  dotfile("graph.dot", t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph);

  printf("OK\n");
}

void test_graph_triangulaire() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(0, 3);
  gsl_spmatrix_uint *t = csrToNormal(graph->t);
  assert(graph->num_vertices == 19);
  assert(graph->num_objectives == 4);
  assert(graph->objectives[0] == 4);
  assert(graph->objectives[1] == 5);
  assert(graph->objectives[2] == 13);
  assert(graph->objectives[3] == 14);
  dotfile("TRIANGULAIRE_M3.dot", t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph);

  
  struct graph_t *graph1 = graph_create(0, 2);
  t= csrToNormal(graph1->t);
  assert(graph1->num_vertices == 7);
  assert(graph1->num_edges == 12);
  assert(graph1->num_objectives == 2);
  assert(graph1->objectives[0] == 0);
  assert(graph1->objectives[1] == 6);
  dotfile("TRIANGULAIRE_M2.dot", t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph1);

  struct graph_t *graph2 = graph_create(0, 4);
  t= csrToNormal(graph2->t);
  assert(graph2->num_vertices == 37);
  assert(graph2->num_objectives == 4);
  assert(graph2->objectives[0] == 10);
  assert(graph2->objectives[1] == 13);
  assert(graph2->objectives[2] == 23);
  assert(graph2->objectives[3] == 26);
  dotfile("TRIANGULAIRE_M4.dot", t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph2);

  struct graph_t *graph3 = graph_create(0, 5);
  t= csrToNormal(graph3->t);
  assert(graph3->num_objectives == 4);
  assert(graph3->objectives[0] == 12);
  assert(graph3->objectives[1] == 16);
  assert(graph3->objectives[2] == 44);
  assert(graph3->objectives[3] == 48);
  assert(graph3->num_vertices == 61);
  dotfile("TRIANGULAIRE_M5.dot", t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph3);

  printf("OK\n");
}

// mafyash li idirhom f graph.h hhhh
typedef struct {
  int q, r;
} pos;
pos nextPos(pos p, int m);
vertex_t posToIndex(pos p, int m);
//----------------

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
  test_initialize();
  // // test_distance();
  test_graph_triangulaire();
  test_cyclic();
  return 0;
}