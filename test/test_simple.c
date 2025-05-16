#include "common.h"
#include <assert.h>
#include <dlfcn.h>

void test_initialize() {
  printf("%s\t", __func__);
  for (size_t i = 0; i < 2; i++) {
    struct graph_t *graph = graph_create(0, 3);
    struct player_t *p = (struct player_t *)malloc(sizeof(struct player_t));
    initializeCommon(p, i, graph);
    assert(p->color == i);
    assert(p->g == graph);
    finalizeCommon(p);
  }
  printf("OK\n");
}

void print_neighbors(gsl_spmatrix_uint *t, unsigned int size, unsigned int i) {
  printf("[ ");
  for (unsigned int k = 0; k < size; k++) {
    if (gsl_spmatrix_uint_get(t, i, k) != 0) {
      printf("%u ", k);
    }
  }
  printf("]\n");
  printf("OK\n");
}

void test_cyclic() {
  printf("%s\t", __func__);

  // Test case 1
  struct graph_t *graph1 = graph_create(1, 4);
  assert(graph1->num_vertices == 30);
  // assert(graph1->num_objectives == 2);
  assert(graph1->num_edges == 60);
  // assert(graph1->objectives[0] == 1);
  // assert(graph1->objectives[1] == 2);
  dotfile_cyclic("cyclic_m4.dot", graph1->t);
  free_graph(graph1);

  // Test case 2
  struct graph_t *graph2 = graph_create(1, 5);
  assert(graph2->num_vertices == 42);
  assert(graph2->num_edges == 84);
  // assert(graph2->num_objectives == 2);
  // assert(graph2->objectives[0] == 1);
  // assert(graph2->objectives[1] == 2);
  dotfile_cyclic("cyclic_m5.dot", graph2->t);
  free_graph(graph2);

  // Test case 3
  struct graph_t *graph3 = graph_create(1, 6);
  assert(graph3->num_vertices == 54);
  // assert(graph3->num_objectives == 2);
  assert(graph3->num_edges == 108);
  // assert(graph3->objectives[0] == 1);
  // assert(graph3->objectives[1] == 2);
  dotfile_cyclic("cyclic_m6.dot", graph3->t);
  free_graph(graph3);

  printf("OK\n");
}

void test_holey(){
  printf("%s\t", __func__);

  struct graph_t *graph1 = graph_create(2 , 6);
  assert(graph1 != NULL);
  dotfile_holey("holey_m6.dot", graph1->t);
  free_graph(graph1);

  struct graph_t *graph2 = graph_create(2 , 9);
  assert(graph2 != NULL);
  dotfile_holey("holey_m9.dot", graph2->t);
  free_graph(graph2);

  printf("OK\n");
}

void test_graph_triangulaire() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(0, 3);
  assert(graph->num_vertices == 19);
  assert(graph->num_objectives == 4);
  assert(graph->objectives[0] == 4);
  assert(graph->objectives[1] == 5);
  assert(graph->objectives[2] == 13);
  assert(graph->objectives[3] == 14);
  dotfile("TRIANGULAIRE_M3.dot", graph->t);
  free_graph(graph);

  struct graph_t *graph1 = graph_create(0, 2);
  assert(graph1->num_vertices == 7);
  assert(graph1->num_edges == 12);
  assert(graph1->num_objectives == 2);
  assert(graph1->objectives[0] == 0);
  assert(graph1->objectives[1] == 6);
  dotfile("TRIANGULAIRE_M2.dot", graph1->t);
  free_graph(graph1);

  struct graph_t *graph2 = graph_create(0, 4);
  assert(graph2->num_vertices == 37);
  assert(graph2->num_objectives == 4);
  assert(graph2->objectives[0] == 10);
  assert(graph2->objectives[1] == 13);
  assert(graph2->objectives[2] == 23);
  assert(graph2->objectives[3] == 26);
  dotfile("TRIANGULAIRE_M4.dot", graph2->t);
  free_graph(graph2);

  struct graph_t *graph3 = graph_create(0, 5);
  assert(graph3->num_objectives == 4);
  assert(graph3->objectives[0] == 12);
  assert(graph3->objectives[1] == 16);
  assert(graph3->objectives[2] == 44);
  assert(graph3->objectives[3] == 48);
  assert(graph3->num_vertices == 61);
  dotfile("TRIANGULAIRE_M5.dot", graph3->t);
  free_graph(graph3);
  printf("OK\n");
}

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

// test de la fonction distance et shortestPath pour le graphe circulaire
void test_distance_et_shortestPath_Circulaire() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(1, 4);
  size_t n = graph->num_vertices;

  // Tester toutes les paires de sommets
  for (vertex_t u = 0; u < n; u++) {
    for (vertex_t v = 0; v < n; v++) {

      // Appel de la fonction shortestPath pour obtenir le chemin
      vertex_t *path = shortestPath(u, v, graph->t);
      // Si aucun chemin n'est trouvé, vérifier que c'est bien ce qu'on attend
      if (path == NULL) {
        printf("Aucun chemin entre %d et %d\n", u, v);
        continue;
      }

      // // Affichage des distances et chemins pour verifier
      // printf("Distance de %d à %d: %ld\n", u, v, dist);
      // size_t i = 0;
      // printf("chemin: ");
      // while (path[i] != v) {
      //     printf("%d -> ", path[i]);
      //     i++;
      // }
      // printf("%d\n", path[i]);

      if (u == 0 && v == 0) {
        assert(distance(u, v, graph->t) == 0);
        assert(path[0] == 0);
      } else if (u == 6 && v == 6) {
        assert(distance(u, v, graph->t) == 0);
        assert(path[0] == 6);
      } else if (u == 0 && v == 4) {
        assert(distance(u, v, graph->t) == 4);
        assert(path[0] == 0);
        assert(path[1] == 1 || path[1] == 18);
        assert(path[2] == 2 || path[2] == 19);
        assert(path[3] == 3 || path[3] == 20);
        assert(path[4] == 4);
      } else if (u == 0 && v == 6) {
        assert(distance(u, v, graph->t) == 6);
        assert(path[0] == 0);
        assert(path[1] == 1 || path[1] == 18);
        assert(path[2] == 2 || path[2] == 19);
        assert(path[3] == 3 || path[3] == 20);
        assert(path[4] == 4 || path[4] == 21);
        assert(path[5] == 5 || path[5] == 22);
        assert(path[6] == 6 || path[6] == 23);
      } else if (u == 26 && v == 20) {
        assert(distance(u, v, graph->t) == 6);
        assert(path[0] == 26);
        assert(path[1] == 25 || path[1] == 27);
        assert(path[2] == 24 || path[2] == 28);
        assert(path[3] == 23 || path[3] == 29);
        assert(path[4] == 22 || path[4] == 18);
        assert(path[5] == 21 || path[5] == 19);
        assert(path[6] == 20);
      }
      free(path);
    }
  }
  free_graph(graph);
  printf("OK\n");
}

// test de la fonction distance et shortestPath pour le graphe triangulaire
void test_distance_et_shortestPath_Tringulaire() {
  printf("%s\t", __func__);
  struct graph_t *graph = graph_create(0, 2);
  size_t n = graph->num_vertices;

  // Tester toutes les paires de sommets
  for (vertex_t u = 0; u < n; u++) {
    for (vertex_t v = 0; v < n; v++) {

      // Appel de la fonction shortestPath pour obtenir le chemin
      vertex_t *path = shortestPath(u, v, graph->t);
      // Si aucun chemin n'est trouvé, vérifier que c'est bien ce qu'on attend
      if (path == NULL) {
        printf("Aucun chemin entre %d et %d\n", u, v);
        continue;
      }

      // // Affichage des distances et chemins pour verifier
      // printf("Distance de %d à %d: %ld\n", u, v, dist);
      // size_t i = 0;
      // printf("chemin: ");
      // while (path[i] != v) {
      //     printf("%d -> ", path[i]);
      //     i++;
      // }
      // printf("%d\n", path[i]);

      if (u == 0 && v == 3) {
        assert(distance(u, v, graph->t) == 1);
        assert(path[0] == 0);
        assert(path[1] == 3);
      } else if (u == 6 && v == 6) {
        assert(distance(u, v, graph->t) == 0);
        assert(path[0] == 6);
      } else if (u == 0 && v == 4) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 0);
        assert(path[1] == 1 || path[1] == 3);
        assert(path[2] == 4);
      } else if (u == 0 && v == 6) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 0);
        assert(path[1] == 3);
        assert(path[2] == 6);
      } else if (u == 1 && v == 5) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 1);
        assert(path[1] == 3);
        assert(path[2] == 5);
      } else if (u == 1 && v == 2) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 1);
        assert(path[1] == 3 || path[1] == 0);
        assert(path[2] == 2);
      } else if (u == 2 && v == 6) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 2);
        assert(path[1] == 3 || path[1] == 5);
        assert(path[2] == 6);
      } else if (u == 3 && v == 5) {
        assert(distance(u, v, graph->t) == 1);
        assert(path[0] == 3);
        assert(path[1] == 5);
      } else if (u == 4 && v == 6) {
        assert(distance(u, v, graph->t) == 1);
        assert(path[0] == 4);
        assert(path[1] == 6);
      } else if (u == 4 && v == 2) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 4);
        assert(path[1] == 3);
        assert(path[2] == 2);
      } else if (u == 5 && v == 4) {
        assert(distance(u, v, graph->t) == 2);
        assert(path[0] == 5);
        assert(path[1] == 3 || path[1] == 6);
        assert(path[2] == 4);
      }

      free(path);
    }
  }
  free_graph(graph);
  printf("OK\n");
}

// void test_valid_moves() {
//   printf("%s\t", __func__);
//   struct graph_t *graph = graph_create(0, 2);
//   struct player_t *p = (struct player_t *)malloc(sizeof(struct player_t));
//   initializeCommon(p, 0, graph);
//   print_csr_arrays(p->g->t);
//   printf("adversary position: %d", p->adversary_position);
//   printf("\n(player_pos, previous_dir): accessible_vertices\n");
//   for (unsigned int i = 0; i < 7; i++) {
//     if (i == p->adversary_position)
//       continue;
//     for (int j = 1; j < 7; j++) {
//       p->position = i;
//       printf("\n(%d, %s): ", i, direction_to_string(j));
//       vertex_t *vertices = valid_moves(i, p->adversary_position, j, p->g->t);
//       size_t k = 0;
//       while (vertices[k] != p->g->t->size1) {
//         printf("%d ", vertices[k]);
//         k++;
//       }
//       free(vertices);
//     }
//   }
//   finalizeCommon(p);
// }

void test_point_to_pos() {
  printf("%s\t", __func__);
  // struct graph_t *graph = graph_create(0, 3);
  // struct player_t *p = (struct player_t *)malloc(sizeof(struct player_t));
  // initializeCommon(p, 0, graph);
  vertex_t v1 = 6;
  vertex_t v2 = 3;
  vertex_t v3 = 11;
  vertex_t v4 = 0;
  vertex_t v5 = 16;
  pos p1 = point_to_pos(v1, 3);
  pos p2 = point_to_pos(v2, 3);
  pos p3 = point_to_pos(v3, 3);
  pos p4 = point_to_pos(v4, 3);
  pos p5 = point_to_pos(v5, 3);
  assert(p1.q == 2);
  assert(p2.q == -1);
  assert(p3.q == 2);
  assert(p4.q == 0);
  assert(p1.r == 1);
  assert(p2.r == 1);
  assert(p3.r == 2);
  assert(p4.r == 0);
  printf(" for %d : (%d , %d) \n", v5, p5.q, p5.r);
  printf("OK\n");
  // finalizeCommon(p);
  // free_graph(graph);
}
void test_heuristiqueM() {
  printf("%s\t", __func__);
  struct graph_t *g = graph_create(0, 4);
  for (vertex_t i = 0; i < g->t->size1; i++) {
    for (vertex_t j = i + 1; j < g->t->size1; j++) {
      // printf("(%u (%d,%d) => %u (%d,%d)) heuristiqueM : %lu\n", i,
      //        indexToPos(i, 4).q, indexToPos(i, 4).r, j, indexToPos(j, 4).q,
      //        indexToPos(j, 4).r, heuristiqueSmart(i, j, 4));
      assert(heuristiqueSmart(i, j, 4) == heuristiqueSmart(j, i, 4));
    }
  }
  free_graph(g);
  printf("OK\n");
}

int main() {
  test_initialize();
  test_cyclic();
  test_graph_triangulaire();
  test_distance_et_shortestPath_Tringulaire();
  test_distance_et_shortestPath_Circulaire();
  // test_valid_moves();
  test_point_to_pos();
  test_heuristiqueM();
  test_holey();
  return 0;
}