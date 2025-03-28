#include "common.h"

struct player_t *initializeCommon(unsigned int player_id,
                                  struct graph_t *graph) {
  struct player_t *player = (struct player_t *)malloc(sizeof(*player));
  player->color = (player_id == 0) ? BLACK : WHITE;
  player->position = graph->start[player_id];
  player->adversary = graph->start[!player_id];
  player->start = graph->start[player_id];

  player->remaining_walls = 0; // constante à chaque début de jeux àcompleter;

  player->remaining_objectives = graph->num_objectives;
  player->objectives =
      (vertex_t *)malloc(graph->num_objectives * sizeof(vertex_t));
  memcpy(player->objectives, graph->objectives,
         graph->num_objectives * sizeof(vertex_t));

  player->t = gsl_spmatrix_uint_alloc(graph->num_vertices, graph->num_vertices);
  gsl_spmatrix_uint_memcpy(player->t, graph->t);

  return player;
}

void update(const struct move_t previous_move, struct player_t *p) {
  switch (previous_move.t) {
  case WALL:
    gsl_spmatrix_uint_set(p->t, previous_move.e[0].fr, previous_move.e[0].to,
                          NO_EDGE);
    gsl_spmatrix_uint_set(p->t, previous_move.e[0].to, previous_move.e[0].fr,
                          NO_EDGE);
    gsl_spmatrix_uint_set(p->t, previous_move.e[1].fr, previous_move.e[1].to,
                          NO_EDGE);
    gsl_spmatrix_uint_set(p->t, previous_move.e[1].to, previous_move.e[1].fr,
                          NO_EDGE);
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

//fonction qui renvoie la list des aretes du graphes
struct edge_t *edges(gsl_spmatrix_uint *t) {
  struct edge_t *edges = (struct edge_t *)malloc(t->size1 * t->size1 * sizeof(struct edge_t));
  size_t count = 0;
  for (size_t i = 0; i < t->size1; i++) {
    for (size_t j = 0; j < t->size1; j++) {
      if (gsl_spmatrix_uint_get(t, i, j)!= NO_EDGE) {
        edges[count].fr = i;
        edges[count].to = j;
        count++;
      }
    }
  }
  edges[count].to = t->size1*t->size1 + 1;
  return edges;
} 

//fonction qui renvoie la liste des sommets du graphe
vertex_t *vertices(gsl_spmatrix_uint *t) {
  vertex_t *vertices = (vertex_t *)malloc(t->size1 * sizeof(vertex_t));
  for (size_t i = 0; i < t->size1; i++) {
    vertices[i] = i;
  }
  return vertices;
}

void dotfile(gsl_spmatrix_uint *t){
  FILE *file = fopen("graph.dot", "w");
  fprintf(file, "digraph G {\n");
  fprintf(file, "node [shape=circle];\n");
  struct edge_t *sommets = edges(t);
  vertex_t *vertex = vertices(t);
  for (size_t i = 0; i < t->size1; i++) {
    fprintf(file, "%u;\n", vertex[i]);
  }
  for (size_t i = 0; i < t->size1 * t->size1; i++) {
    if(sommets[i].to == t->size1 * t->size1 +1)
      break;
    fprintf(file, "%u -> %u;\n", sommets[i].fr, sommets[i].to);
  }
  fprintf(file, "}\n");
  fclose(file);
}

//fonction qui retourne la liste des voisins d'un sommet
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  vertex_t *neighbors = (vertex_t *)malloc(t->size1 * sizeof(vertex_t));
  size_t count = 0;
  for (vertex_t i = 0; i < t->size1; i++) {
    if (gsl_spmatrix_uint_get(t, u, i)!= NO_EDGE) {
      neighbors[count++] = i;
    }
  }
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
//                 unsigned int weight = gsl_spmatrix_uint_get(t, min_vertex, j);
//                 if (weight > 0 && dist[min_vertex] != INFINITY && dist[min_vertex] + weight < dist[j]) {
//                     dist[j] = dist[min_vertex] + weight;
//                 }
//             }
//         }
//     }

//     return dist[v];
// }

//fonction pour retourner l'objective le plus proche de la position actuel du joueur
// vertex_t closestObjective(struct player_t *p) {
//   size_t min_distance=distance(p->position, p->objectives[0], p->t);
//   vertex_t closest_objective;

//   for (size_t i = 1; i < p->remaining_objectives; i++) {
//     size_t current_distance = distance(p->position, p->objectives[i], p->t);
//     if (current_distance < min_distance) {
//       min_distance = current_distance;
//       closest_objective = p->objectives[i];
//     }
//   }
//   return closest_objective;
// }

void visualize_graph(struct player_t *p) {
  printf("player %s%c%s \nremaining objectives: %u, start %u, position %u\n",
         COLOR(p->color), LETTER(p->color), RESET_COLOR,
         p->remaining_objectives, p->start, p->position);
  // Loop through all vertices
  for (size_t i = 0; i < p->t->size1; i++) {
    // Print the vertex number
    if (i == p->position) {
      // Print player vertex in green
      printf("%s%c%ld%s", COLOR(p->color), LETTER(p->color), i, RESET_COLOR);
    } else if (i == p->adversary) {
      // Print adversary vertex in red
      printf("%s%c%ld%s", COLOR(!p->color), LETTER(!p->color), i, RESET_COLOR);
    } else {
      // Print other vertices normally
      printf("V%ld", i);
    }

    // Print the edges for this vertex
    for (size_t j = 0; j < p->t->size2; j++) {
      if (gsl_spmatrix_uint_get(p->t, i, j) != 0) {
        printf(" -- ");
        if (j == p->position) {
          // Print player vertex in green
          printf("%s%c%ld%s", COLOR(p->color), LETTER(p->color), j,
                 RESET_COLOR);
        } else if (j == p->adversary) {
          // Print adversary vertex in red
          printf("%s%c%ld%s", COLOR(!p->color), LETTER(!p->color), j,
                 RESET_COLOR);
        } else {
          printf("V%ld", j);
        }
      }
    }
    printf("\n");
  }
}

void finalizeCommon(struct player_t *p) {
  free(p->objectives);
  gsl_spmatrix_uint_free(p->t);
  free(p);
  p = NULL;
}