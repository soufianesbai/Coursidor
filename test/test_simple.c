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

void test_dot() {
  struct graph_t *graph = graph_create(3, 0);
  dotfile(graph->t);
  free_graph(graph);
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

void print_neighbors(gsl_spmatrix_uint *t, unsigned int size, unsigned int i)
{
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
  for (unsigned int i=0 ; i<12*5 - 18 ; i++){
    printf("%u : " , i);
    print_neighbors(graph->t , graph->num_vertices , i);
  }
  dotfile(graph->t);
  free_graph(graph);
  //free(neighbors_list);
  printf("OK\n");
}
int main() {
  test_initialize();
  // test_distance();
  test_dot();
  test_neighbors();
  test_cyclic();
  return 0;
}