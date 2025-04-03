#include "common.h"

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

void initializeCommon(struct player_t *player, unsigned int player_id,
                      struct graph_t *graph) {
  player->color = (player_id == 0) ? BLACK : WHITE;
  player->position = graph->start[player_id];
  player->adversary = graph->start[!player_id];
  player->start = graph->start[player_id];
  player->remaining_objectives = graph->num_objectives;

  // calcul de m : needed for the graph T
  if (graph->type == TRIANGULAR)
    player->m = -1 * (graph->num_edges - 3 * graph->num_vertices - 3) / 6;
  else
    player->m = -1;
  
  // constante à chaque début de jeux àcompleter;
  player->remaining_walls = 0; 

  player->objectives =
      (vertex_t *)malloc(graph->num_objectives * sizeof(vertex_t));
  memcpy(player->objectives, graph->objectives,
         graph->num_objectives * sizeof(vertex_t));

  // copie de la matrice d'adjacence       
  player->t = NULL;
  player->t = csrToNormal(graph->t);
  gsl_spmatrix_uint *c = gsl_spmatrix_uint_compress(player->t,GSL_SPMATRIX_CSR);
  gsl_spmatrix_uint_free(player->t);
  player->t = c;

  // getting rid of the graph : all the infos are in player
  free_graph(graph);
}
void remove_edge_csr(gsl_spmatrix_uint *mat, unsigned int i,int j) {
  if (!mat || i >= mat->size1 || (unsigned int)j >= mat->size1) {
      fprintf(stderr, "Invalid indices or NULL matrix.\n");
      return;
  }
  unsigned int row_start = mat->i[i];
  unsigned int row_end = mat->i[i + 1];
  for (unsigned int k = row_start; k < row_end; k++) {
      if (mat->p[k] == j) {  // Found the edge (i, j)
          
          for (unsigned int m = k; m < mat->nz - 1; m++) {
              mat->data[m] = mat->data[m + 1];
              mat->p[m] = mat->p[m + 1];
          }

          mat->nz--;  

          for (unsigned int r = i + 1; r <= mat->size1; r++) {
              mat->i[r]--;  
          }

          remove_edge_csr(mat, j, i);
          return;
      }
  }
}
void update(const struct move_t previous_move, struct player_t *p) {
  switch (previous_move.t) {
  case WALL:
    remove_edge_csr(p->t, previous_move.e[0].fr, previous_move.e[0].to);
    remove_edge_csr(p->t, previous_move.e[1].fr, previous_move.e[1].to);
    break;
  case MOVE:
    if (previous_move.c != p->color)
      p->adversary = previous_move.m;
    break;
  default:
    break;
  }
}

int checkObjective(struct player_t *p) {
  if (p->remaining_objectives == 0 && p->position == p->start)
    return 1;

  for (size_t i = 0; i < p->remaining_objectives; i++) {
    if (p->objectives[i] == p->position) {
      printf("\nPlayer %s%c%s has reached objective %u\n", COLOR(p->color),
             LETTER(p->color), RESET_COLOR, p->objectives[i]);
      for (size_t j = i; j < (p->remaining_objectives) - 1; j++) {
        p->objectives[j] = p->objectives[j + 1];
      }
      p->remaining_objectives--;
      break;
    }
  }
  return 0;
}

// fonction qui renvoie la list des aretes du graphes utilisant compressed
// sparse collumn : CSC
struct edge_t *edgesCompressed(gsl_spmatrix_uint *t) {
  struct edge_t *edges = (struct edge_t *)malloc((t->size1 * t->size1 + 1) * sizeof(struct edge_t));
  int count = 0;
  for (unsigned int i = 0; i < t->size1; i++) { 
    for (int j = t->p[i]; j < t->p[i + 1]; j++) {
      edges[count].fr = i;
      edges[count].to = t->i[j];;
      count++;
    }
  }
  edges[count].to = t->size1;
  return edges;
}
void dotfile(char *name, gsl_spmatrix_uint *t) {
  FILE *file = fopen(name, "w");
  fprintf(file,
          "graph G {\n"); // Use "graph" instead of "digraph" for undirected
  fprintf(file, "node [shape=circle];\n");
  fprintf(file, "edge [dir=none];\n"); // Remove arrowheads
  struct edge_t *arretes = edgesCompressed(t);
  for (vertex_t i = 0; i < t->size1; i++) {
    fprintf(file, "%u;\n", i);
  }
  for (size_t i = 0; i < t->size1 * t->size1; i++) {
    if (arretes[i].to == t->size1)
      break;
    // Only print each edge once (assuming undirected/symmetric matrix)
    if (arretes[i].fr <= arretes[i].to) {
      fprintf(file, "%u--%u;\n", arretes[i].fr,
              arretes[i].to); // Use -- for undirected
    }
  }
  fprintf(file, "}\n");
  fclose(file);
  free(arretes);
}

// fonction qui retourne la liste des voisins d'un sommet
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  vertex_t *neighbors = (vertex_t *)malloc(((t->size1) + 1) * sizeof(vertex_t));
  size_t count = 0;
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    neighbors[count++] =
        t->i[i]; // on récupère l'indice du ligne de chaque élement non nul
  }
  neighbors[count] = t->size1; // Indicate end of list
  return neighbors;
}
size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t);
//     size_t n = t->size1; // Nombre de sommets
//     size_t dist[n];
//     int visited[n];

//     for (size_t i = 0; i < n; i++) {
//         dist[i] = INFINITY;
//         visited[i] = 0;
//     }
//     dist[u] = 0;

//     for (size_t i = 0; i < n; i++) {
//         int min_vertex = -1;
//         size_t min_distance = INFINITY;

//         for (size_t j = 0; j < n; j++) {
//             if (!visited[j] && dist[j] < min_distance) {
//                 min_distance = dist[j];
//                 min_vertex = j;
//             }
//         }

//         if (min_vertex == -1) {
//             break; // Aucun sommet atteignable restant
//         }

//         visited[min_vertex] = 1;

//         for (size_t j = 0; j < n; j++) {
//             if (!visited[j]) {
//                 unsigned int weight = gsl_spmatrix_uint_get(t, min_vertex,
//                 j); if (weight > 0 && dist[min_vertex] != INFINITY &&
//                 dist[min_vertex] + weight < dist[j]) {
//                     dist[j] = dist[min_vertex] + weight;
//                 }
//             }
//         }
//     }

//     return dist[v];
// }

// fonction pour retourner l'objective le plus proche de la position actuel du
// joueur
//  vertex_t closestObjective(struct player_t *p) {
//    size_t min_distance=distance(p->position, p->objectives[0], p->t);
//    vertex_t closest_objective;

//   for (size_t i = 1; i < p->remaining_objectives; i++) {
//     size_t current_distance = distance(p->position, p->objectives[i], p->t);
//     if (current_distance < min_distance) {
//       min_distance = current_distance;
//       closest_objective = p->objectives[i];
//     }
//   }
//   return closest_objective;
// }
typedef struct {
  int q, r;
} pos;
pos nextPos(pos p, int m);
void visualize_graph(struct player_t *p) {
  printf("player %s%c%s \nremaining objectives: %u, start %u, position %u\n",
         COLOR(p->color), LETTER(p->color), RESET_COLOR,
         p->remaining_objectives, p->start, p->position);
  if (p->m == -1) {
    printf("this graph type visualiser not implemented yet\n");
    return;
  }
  /*
  print the graphe in the shape :
        V0 -- V1
      V2 -- V3 -- V4
        V5 -- V6
  for m = 2 for example
  */
  int m = p->m;
  pos pos = {0, 0};
  int space;
  for (unsigned int i = 0; i < p->t->size1; i++) {
    if ((pos.r <= m - 1 && pos.q != -pos.r) ||
        (pos.r > (m - 1) && pos.q != -m + 1)) {
      space = 0;
    } else if (pos.r <= (m - 1)) {
      if (pos.r)
        printf("\n\n");
      space = m - 1 - pos.r;
    } else {
      printf("\n\n");
      space = pos.r - m + 1;
    }
    while (space--) {
      printf("  ");
    }

    if (i == p->position) {
      printf("  %s%c%s ", COLOR(p->color), LETTER(p->color), RESET_COLOR);
    } else if (i == p->adversary) {
      printf("  %s%c%s ", COLOR(!p->color), LETTER(!p->color), RESET_COLOR);
    } else {
      printf(" %u ", i);
    }

    pos = nextPos(pos, m);
  }
  printf("\n");
}

void finalizeCommon(struct player_t *p) {
  free(p->objectives);
  gsl_spmatrix_uint_free(p->t);
  free(p);
  p = NULL;
}