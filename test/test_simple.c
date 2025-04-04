#include "../src/common.h"
#include <assert.h>
#include <dlfcn.h>

void test_initialize() {
  printf("%s\t", __func__);
  for (size_t i = 0; i < 2; i++) {
    struct graph_t *graph = graph_create(3, 0);
    struct player_t *p = (struct player_t *)malloc(sizeof(struct player_t));
    initializeCommon(p, i, graph);
    assert(p->color == i);
    assert(p->g == graph);
    finalizeCommon(p);
  }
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
            size_t dist = distance(u, v, graph->t);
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
            } 
            else if (u == 6 && v == 6) {
                assert(distance(u, v, graph->t) == 0);
                assert(path[0] == 6);          
            }            
            else if (u == 0 && v == 4) {
                assert(distance(u, v, graph->t) == 4);
                assert(path[0] == 0);
                assert(path[1] == 1 || path[1] == 18);
                assert(path[2] == 2 || path[2] == 19);  
                assert(path[3] == 3 || path[3] == 20);
                assert(path[4] == 4);
            }
            else if (u == 0 && v == 6) {
                assert(distance(u, v, graph->t) == 6);
                assert(path[0] == 0);
                assert(path[1] == 1 || path[1] == 18);
                assert(path[2] == 2 || path[2] == 19);  
                assert(path[3] == 3 || path[3] == 20);
                assert(path[4] == 4 || path[4] == 21);
                assert(path[5] == 5 || path[5] == 22);
                assert(path[6] == 6 || path[6] == 23);
            }      
            else if (u == 26 && v == 20) {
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
            size_t dist = distance(u, v, graph->t);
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
            } 
            else if (u == 6 && v == 6) {
                assert(distance(u, v, graph->t) == 0);
                assert(path[0] == 6);          
            }            
            else if (u == 0 && v == 4) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 0);
                assert(path[1] == 1 || path[1] == 3);
                assert(path[2] == 4);    
            }
            else if (u == 0 && v == 6) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 0);
                assert(path[1] == 3);
                assert(path[2] == 6);      
            }      
            else if (u == 1 && v == 5) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 1);
                assert(path[1] == 3);
                assert(path[2] == 5);
            }
            else if (u == 1 && v == 2) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 1);
                assert(path[1] == 3 || path[1] == 0);
                assert(path[2] == 2);
            }            
            else if (u == 2 && v == 6) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 2);
                assert(path[1] == 3 || path[1] == 5);
                assert(path[2] == 6);
            }
            else if (u == 3 && v == 5) {
                assert(distance(u, v, graph->t) == 1);
                assert(path[0] == 3);
                assert(path[1] == 5);
            }
            else if (u == 4 && v == 6) {
                assert(distance(u, v, graph->t) == 1);
                assert(path[0] == 4);
                assert(path[1] == 6);
            }
            else if (u == 4 && v == 2) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 4);
                assert(path[1] == 3);
                assert(path[2] == 2);
            }            
            else if (u == 5 && v == 4) {
                assert(distance(u, v, graph->t) == 2);
                assert(path[0] == 5);
                assert(path[1] == 3 || path[1] == 6);
                assert(path[2] == 4);
            }


            free(path);
        }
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
  struct graph_t *graph = graph_create(1, 5);
  gsl_spmatrix_uint *t = csrToNormal(graph->t);
  for (unsigned int i = 0; i < 12 * 5 - 18; i++) {
    printf("%u : ", i);
    print_neighbors(t, graph->num_vertices, i);
  }
  dotfile("C.dot", graph->t);
  gsl_spmatrix_uint_free(t);
  free_graph(graph);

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
  test_cyclic();
  test_graph_triangulaire();
  test_distance_et_shortestPath_Circulaire();
  test_distance_et_shortestPath_Tringulaire();
  return 0;
}