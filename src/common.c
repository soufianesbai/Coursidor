#include "common.h"

gsl_spmatrix_uint *csrToNormal(gsl_spmatrix_uint *t) {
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

enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
                   enum dir_t val) {
  if (!mat || i >= mat->size1 || (unsigned int)j >= mat->size1) {
    fprintf(stderr, "Invalid indices or NULL matrix.\n");
    return NUM_DIRS;
  }
  unsigned int row_start = mat->p[i];
  unsigned int row_end = mat->p[i + 1];
  for (unsigned int k = row_start; k < row_end; k++) {
    if ((vertex_t)(mat->i[k]) == j &&
        mat->data[k] != val) { // Found the edge (i, j)
      unsigned int old_val = mat->data[k];
      mat->data[k] = val;
      set_csr(mat, j, i, val);
      return old_val;
    }
  }
  return val;
}

void print_csr_arrays(const gsl_spmatrix_uint *t) {
  if (!t) {
    printf("Matrice invalide.\n");
    return;
  }

  printf("\nCSR representation:\n");

  // Tableau i : indices de colonnes des éléments non nuls
  // printf("i (%zu éléments):\n [", t->nz);
  printf("[");
  for (size_t k = 0; k < t->nz; ++k) {
    printf("%d", t->i[k]);
    if (k < t->nz - 1)
      printf(", ");
  }
  printf("]\n");

  // Tableau data : les valeurs
  // printf("data (%zu éléments):\n [", t->nz);
  printf("[");
  for (size_t k = 0; k < t->nz; ++k) {
    printf("%u", t->data[k]);
    if (k < t->nz - 1)
      printf(", ");
  }
  printf("]\n");

  // Tableau p : début de chaque ligne
  // printf("p (%zu éléments):\n [", t->size1 + 1);
  printf("[");
  for (size_t k = 0; k < t->size1 + 1; ++k) {
    printf("%d", t->p[k]);
    if (k < t->size1)
      printf(", ");
  }
  printf("]\n\n");
}

void initializeCommon(struct player_t *player, unsigned int player_id,
                      struct graph_t *graph) {
  player->color = (player_id == 0) ? BLACK : WHITE;
  player->position = graph->start[player_id];

  player->num_remaining_objectives = graph->num_objectives;
  player->remaining_objectives =
      (vertex_t *)malloc(graph->num_objectives * sizeof(vertex_t));
  memcpy(player->remaining_objectives, graph->objectives,
         sizeof(vertex_t) * graph->num_objectives);

  player->adversary_position = graph->start[!player_id];

  player->adversary_num_remaining_objectives = graph->num_objectives;
  player->adversary_remaining_objectives = (vertex_t *)malloc(
      player->adversary_num_remaining_objectives * sizeof(vertex_t));
  memcpy(player->adversary_remaining_objectives, graph->objectives,
         sizeof(vertex_t) * graph->num_objectives);
  // calcul de m : needed for the graph T
  if (graph->type == TRIANGULAR)
    player->m = -1 * (graph->num_edges - 3 * graph->num_vertices - 3) / 6;
  else
    player->m = -1;

  // constante à chaque début de jeux àcompleter;
  player->remaining_walls = graph->num_edges / ((player->m) * (player->m));
  player->g = graph;
  printf("Player %s%c%s has %d walls\n", COLOR(player->color),
         LETTER(player->color), RESET_COLOR, player->remaining_walls);
}

void update(const struct move_t previous_move, struct player_t *p) {
  switch (previous_move.t) {
  case WALL:
    set_csr(p->g->t, previous_move.e[0].fr, previous_move.e[0].to, WALL_DIR);
    set_csr(p->g->t, previous_move.e[1].fr, previous_move.e[1].to, WALL_DIR);
    break;
  case MOVE:
    if (previous_move.c != p->color) {
      p->adversary_position = previous_move.m;
      checkObjective(p->adversary_position, p->adversary_remaining_objectives,
                     &(p->adversary_num_remaining_objectives));
    } else {
      p->position = previous_move.m;
      checkObjective(p->position, p->remaining_objectives,
                     &(p->num_remaining_objectives));
    }
    break;
  default:
    break;
  }
}

int checkObjective(vertex_t pos, vertex_t *remaining_objectives,
                   unsigned int *n) {
  // checking if we are on one of the remaining objectives
  unsigned int k = *n;
  for (unsigned int i = 0; i < k; i++) {
    if (remaining_objectives[i] == pos) {
      for (unsigned int j = i; j < (k - 1); j++) {
        remaining_objectives[j] = remaining_objectives[j + 1];
      }
      *n = k - 1;
      return 1;
    }
  }
  return 0;
}

// fonction qui retourne la liste des arêtes du graphe : csr
struct edge_t *edgesCompressed(gsl_spmatrix_uint *t) {
  struct edge_t *edges = (struct edge_t *)malloc((t->size1 * t->size1 + 1) *
                                                 sizeof(struct edge_t));
  int count = 0;
  for (unsigned int i = 0; i < t->size1; i++) {
    for (int j = t->p[i]; j < t->p[i + 1]; j++) {
      if (t->data[j] == WALL_DIR)
        continue;
      edges[count].fr = i;
      edges[count].to = t->i[j];
      count++;
    }
  }
  edges[count].to = t->size1;
  return edges;
}

// fonction qui retourne la liste des voisins d'un sommet
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  assert(u < t->size1);
  vertex_t *neighbors = (vertex_t *)malloc(((t->size1) + 1) * sizeof(vertex_t));
  size_t count = 0;
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    if (t->data[i] == WALL_DIR)
      continue; // on ne prend pas en compte les murs
    neighbors[count++] =
        t->i[i]; // on récupère l'indice du ligne de chaque élement non nul
  }
  neighbors[count] = t->size1; // Indicate end of list
  return neighbors;
}

int num_neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  vertex_t *neighbs = neighbors(u, t);
  int i = 0;
  while (neighbs[i] != t->size1) {
    i++;
  }
  return i;
}

int has_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum move_type_t type) {
  for (size_t i = 0; i < t->size2; i++) {
    if (gsl_matrix_get(u, i, t) == type) {
      return 1;
    }
  }
  return 0;
}

vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum move_type_t type) {
  for (size_t i = 0; i < t->size2; i++) {
    if (gsl_matrix_get(u, i, t) == type) {
      return i;
    }
  }
  return t->size2;
}

int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    if ((vertex_t)(t->i[i]) == v) {
      return 1;
    }
  }
  return 0;
}

//  retourne le plus court chemin entre deux sommets u et v.
vertex_t *shortestPath(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  // assert(u < t->size1);
  // assert(v < t->size1);

  if (u >= t->size1 || v >= t->size1) {
    return NULL;
  }
  if (u == v) {
    vertex_t *path = malloc(sizeof(vertex_t));
    path[0] = u;
    return path;
  }

  size_t n = t->size1;
  size_t *dist = malloc(n * sizeof(size_t));
  vertex_t *parent = malloc(n * sizeof(vertex_t));
  vertex_t *queue = malloc(n * sizeof(vertex_t));
  size_t front = 0, rear = 0;

  for (size_t i = 0; i < n; i++) {
    dist[i] = SIZE_MAX;
    parent[i] = -1; // nbr de sommets +1
  }

  dist[u] = 0;
  queue[rear++] = u;

  while (front < rear) {
    vertex_t current = queue[front++];

    for (int i = t->p[current]; i < t->p[current + 1]; i++) {
      if (t->data[i] == WALL_DIR)
        continue;

      vertex_t neighbor = t->i[i];

      if (dist[neighbor] == SIZE_MAX) {
        dist[neighbor] = dist[current] + 1;
        parent[neighbor] = current;
        queue[rear++] = neighbor;

        if (neighbor == v)
          break;
      }
    }
  }

  if (dist[v] == SIZE_MAX) {
    // Aucun chemin trouvé
    free(dist);
    free(parent);
    free(queue);
    return NULL;
  }

  // Reconstruire le chemin depuis v vers u
  size_t path_len = dist[v] + 1;
  vertex_t *path = malloc(path_len * sizeof(vertex_t));
  vertex_t temp = v;
  for (size_t i = path_len - 1; i > 0; i--) {
    path[i] = temp;
    temp = parent[temp];
  }
  path[0] = u;

  free(dist);
  free(parent);
  free(queue);
  return path;
}

// retourne la longeur du plus court chemin entre u et v "La Distance".

size_t distance(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  vertex_t *path = shortestPath(u, v, t);

  if (path == NULL) {
    return SIZE_MAX;
  }

  size_t path_len = 0;
  while (path[path_len] != v && path_len < SIZE_MAX) {
    path_len++;
  }

  free(path);
  return path_len;
}

// fonction pour retourner l'objective le plus proche (parmi ceux non encore
// checked) de la position actuel du joueur
vertex_t player_closestObjective(struct player_t *p) {
  if (p->num_remaining_objectives == 0)
    return p->g->start[p->color];
  size_t min_distance =
      distance(p->position, p->remaining_objectives[0], p->g->t);
  vertex_t closest_objective = p->remaining_objectives[0];

  for (size_t i = 1; i < p->num_remaining_objectives; i++) {
    size_t current_distance =
        distance(p->position, p->remaining_objectives[i], p->g->t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = p->remaining_objectives[i];
    }
  }
  return closest_objective;
}

// fonction pour retourner l'objective le plus proche (parmi ceux non encore
// checked) de la position actuel du joueur
vertex_t adversary_closestObjective(struct player_t *p) {
  if (p->adversary_num_remaining_objectives == 0)
    return p->g->start[!(p->color)];
  size_t min_distance = distance(p->adversary_position,
                                 p->adversary_remaining_objectives[0], p->g->t);
  vertex_t closest_objective = p->adversary_remaining_objectives[0];

  for (size_t i = 1; i < p->adversary_num_remaining_objectives; i++) {
    size_t current_distance = distance(
        p->adversary_position, p->adversary_remaining_objectives[i], p->g->t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = p->adversary_remaining_objectives[i];
    }
  }
  return closest_objective;
}
// fonction qui vérifie pour les deux players qu'il existe au moins un chemin
// pour chacun de ses objectibes à partir de sa position actuel
int hasValidPathToAllObjectives(struct player_t *p) {
  if (distance(p->position, p->g->start[p->color], p->g->t) == SIZE_MAX ||
      distance(p->adversary_position, p->g->start[!p->color], p->g->t) ==
          SIZE_MAX)
    return 0;

  for (size_t i = 0; i < p->num_remaining_objectives; i++) {
    if (distance(p->position, p->remaining_objectives[i], p->g->t) == SIZE_MAX)
      return 0;
  }
  for (size_t i = 0; i < p->adversary_num_remaining_objectives; i++) {
    if (distance(p->adversary_position, p->adversary_remaining_objectives[i],
                 p->g->t) == SIZE_MAX)
      return 0;
  }

  return 1;
}

// Fonction pour vérifier si un saut est possible
int can_jump(vertex_t player_pos, vertex_t opponent_pos, gsl_spmatrix_uint *t) {
  if (!areNeighbors(player_pos, opponent_pos, t)) {
    return 0;
  }
  return 1;
}

// Fonction pour trouver les voisins dans la même direction, ou à +30° et -30°
// jusqu'à 2 sommets, puis ajouter les voisins restants non pris en compte.
vertex_t *accessible_vertices(struct player_t *p, enum dir_t previous_dir,
                              gsl_spmatrix_uint *t) {
  int count = 0;
  vertex_t from = p->position;
  vertex_t current = from;

  vertex_t *accessible = (vertex_t *)malloc(t->size1 * sizeof(vertex_t));

  // Tableau pour savoir quels voisins ont déjà été ajoutés
  vertex_t added[p->g->t->size1];
  for (size_t i = 0; i < p->g->t->size1; i++) {
    added[i] = 0;
  }

  // 1. Recherche dans la même direction jusqu'à 3 sommets
  for (int depth = 0; depth < 3; depth++) {
    vertex_t next = p->g->t->size1;

    for (int k = t->p[current]; k < t->p[current + 1]; k++) {
      if ((enum dir_t)t->data[k] == previous_dir) {
        next = t->i[k];
        break;
      }
    }

    if (distance(from, next, p->g->t) == SIZE_MAX) {
      break;
    }

    if (!added[next]) {
      accessible[count++] = next;
      added[next] = 1;
    }

    current = next;
  }

  // 2. Recherche dans les directions +30° et -30° jusqu'à 2 sommets dans chaque
  // direction
  for (int i = -1; i <= 1; i += 2) {
    enum dir_t direction = (previous_dir + i + NUM_DIRS) % NUM_DIRS;

    current = from;
    for (int depth = 0; depth < 2; depth++) {
      vertex_t next = p->g->t->size1;

      for (int k = t->p[current]; k < t->p[current + 1]; k++) {
        if ((enum dir_t)t->data[k] == direction) {
          next = t->i[k];
          break;
        }
      }

      if (distance(from, next, p->g->t) == SIZE_MAX) {
        break;
      }

      if (!added[next]) {
        accessible[count++] = next;
        added[next] = 1;
      }

      current = next;
    }
  }

  // 3. Ajouter tous les voisins voisins restants non pris en compte
  current = from;
  for (int k = t->p[current]; k < t->p[current + 1]; k++) {
    vertex_t neighbor = t->i[k];
    if (!added[neighbor] && (distance(from, neighbor, p->g->t) != SIZE_MAX)) {
      accessible[count++] = neighbor;
      added[neighbor] = 1;
    }
  }

  // 4. Recherche des adversaires adjacents et possibilité de saut
  vertex_t opponent = p->adversary_position; // À définir selon ton jeu
  current = from;
  if (can_jump(current, opponent, t)) {
    // Trouver les cases adjacentes à l'adversaire
    for (int k = t->p[opponent]; k < t->p[opponent + 1]; k++) {
      vertex_t adjacent = t->i[k];
      if (adjacent != current && !added[adjacent] &&
          (distance(from, adjacent, p->g->t) != SIZE_MAX)) {
        accessible[count++] = adjacent;
        added[adjacent] = 1;
      }
    }
  }
  accessible[count] = p->g->t->size1;
  return accessible;
}

typedef struct {
  int q, r;
} pos;
pos nextPos(pos p, int m);

void dotfile(char *name, gsl_spmatrix_uint *t) {
  FILE *file = fopen(name, "w");
  fprintf(file, "graph G {\n");
  fprintf(file, "node [shape=circle];\n");
  fprintf(file, "edge [dir=none];\n");
  struct edge_t *arretes = edgesCompressed(t);
  for (vertex_t i = 0; i < t->size1; i++) {
    fprintf(file, "%u;\n", i);
  }
  for (size_t i = 0; i < t->size1 * t->size1; i++) {
    if (arretes[i].to == t->size1)
      break;
    if (arretes[i].fr <= arretes[i].to) {
      fprintf(file, "%u--%u;\n", arretes[i].fr, arretes[i].to);
    }
  }
  fprintf(file, "}\n");
  fclose(file);
  free(arretes);
}

void dotfile_cyclic(char *name, gsl_spmatrix_uint *t) {
  FILE *file = fopen(name, "w");
  if (!file) {
    perror("Erreur lors de l'ouverture du fichier DOT");
    return;
  }

  fprintf(file, "graph G {\n");
  fprintf(file, "  layout=neato;\n");
  fprintf(file, "  overlap=false;\n");
  fprintf(file, "  size=\"5,5\";\n");
  fprintf(file, "  ratio=fill;\n");

  fprintf(file, "  node [shape=circle, fixedsize=true, width=0.5, fontsize=10, "
                "style=filled, fillcolor=gray];\n");
  fprintf(file, "  edge [color=red, penwidth=0.5];\n");

  struct edge_t *arretes = edgesCompressed(t);

  // Ajout des sommets
  for (vertex_t i = 0; i < t->size1; i++) {
    fprintf(file, "  %u;\n", i);
  }

  // Ajout des arêtes
  for (size_t i = 0; i < t->size1 * t->size1; i++) {
    if (arretes[i].to == t->size1)
      break;
    if (arretes[i].fr <= arretes[i].to) {
      fprintf(file, "  %u -- %u;\n", arretes[i].fr, arretes[i].to);
    }
  }
  fprintf(file, "}\n");
  fclose(file);
  free(arretes);
}

void finalizeCommon(struct player_t *p) {
  free_graph(p->g);
  free(p->remaining_objectives);
  free(p->adversary_remaining_objectives);
  free(p);
}