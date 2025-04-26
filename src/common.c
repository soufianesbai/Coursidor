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

gsl_spmatrix_uint *gsl_spmatrix_uint_clone(const gsl_spmatrix_uint *A) {
  if (A == NULL)
      return NULL;

  gsl_spmatrix_uint *B =
      gsl_spmatrix_uint_alloc_nzmax(A->size1, A->size2, A->nzmax, A->sptype);
  if (B == NULL)
      return NULL;

  if (gsl_spmatrix_uint_memcpy(B, A) != GSL_SUCCESS) {
      gsl_spmatrix_uint_free(B);
      return NULL;
  }

  return B;
}

// enum dir_t set_csr(gsl_spmatrix_uint *mat, unsigned int i, unsigned int j,
//                    enum dir_t val) {
//   enum dir_t a = gsl_spmatrix_uint_get(mat, i, j);
//   gsl_spmatrix_uint_csr_set(mat, i, j, val);
//   gsl_spmatrix_uint_csr_set(mat, j, i,
//                         (val == WALL_DIR) ? WALL_DIR : opposite_dir(val));
//   return a;
// }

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

// void print_cyclic_graph(const gsl_spmatrix_uint *t) {
//   if (!t) {
//       printf("Matrice invalide.\n");
//       return;
//   }

//   printf("\nGraphe cyclique :\n");

//   // Parcours de chaque sommet
//   for (size_t row = 0; row < t->size1; ++row) {
//       printf("Sommet %zu -> [", row);

//       // Récupération des indices de début et fin pour la ligne courante
//       size_t start = t->p[row];
//       size_t end = t->p[row + 1];

//       // Affichage des voisins
//       for (size_t k = start; k < end; ++k) {
//           printf("%d", t->i[k]);
//           if (k < end - 1)
//               printf(", ");
//       }

//       printf("]\n");
//   }

//   // Affichage du cycle complet (optionnel)
//   printf("\nCycle complet : 0");
//   for (size_t k = 1; k < t->size1; ++k) {
//       printf(" -> %zu", k);
//   }
//   printf(" -> 0\n\n");
// }

void initializeCommon(struct player_t *player, unsigned int player_id,
                      struct graph_t *graph) {
  player->color = (player_id == 0) ? BLACK : WHITE;
  player->position = graph->start[player_id];
  player->previous_dir = 0;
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
  player->adversary_previous_dir = 0;
  // calcul de m : needed for the graph T
  if (graph->type == TRIANGULAR)
    player->m = -1 * (graph->num_edges - 3 * graph->num_vertices - 3) / 6;
  else
    player->m = -1;

  // constante à chaque début de jeux àcompleter;
  player->remaining_walls = graph->num_edges / ((player->m) * (player->m)) - 1;
  player->g = graph;
  printf("Player %s%c%s has %d walls\n", COLOR(player->color),
         LETTER(player->color), RESET_COLOR, player->remaining_walls);
}

// fonction qui retourne la direction (N,NE...) à partir de l'enum_dir
const char *direction_to_string(enum dir_t dir) {
  switch (dir) {
  case NO_EDGE:
    return "NO_EDGE";
  case NW:
    return "NW";
  case NE:
    return "NE";
  case E:
    return "E";
  case SE:
    return "SE";
  case SW:
    return "SW";
  case W:
    return "W";
  case WALL_DIR:
    return "WALL_DIR";
  default:
    return "UNKNOWN";
  }
}

// fontion qui renvoie la direction entre deux sommets
enum dir_t get_direction(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  return (gsl_spmatrix_uint_get(t, u, v));
}

void update(const struct move_t previous_move, struct player_t *p) {
  switch (previous_move.t) {
  case WALL:
    set_csr(p->g->t, previous_move.e[0].fr, previous_move.e[0].to, WALL_DIR);
    set_csr(p->g->t, previous_move.e[1].fr, previous_move.e[1].to, WALL_DIR);
    break;
  case MOVE:
    if (previous_move.c != p->color) {
      vertex_t *path =
          shortestPath(p->adversary_position, previous_move.m, p->g->t);
      size_t path_len =
          distance(p->adversary_position, previous_move.m, p->g->t);
      p->adversary_previous_dir =
          get_direction(path[path_len - 1], path[path_len], p->g->t);
      p->adversary_position = previous_move.m;
      free(path);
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

int has_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type) {
  for (size_t i = 0; i < t->size2; i++) {
    if (gsl_spmatrix_uint_get(t, u, i) == type) {
      return 1;
    }
  }
  return 0;
}

vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type) {
  for (size_t i = 0; i < t->size2; i++) {
    if (gsl_spmatrix_uint_get(t, u, i) == type) {
      return i;
    }
  }
  return t->size2;
}

int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    if ((vertex_t)(t->i[i]) == v && (enum dir_t)(t->data[i] != WALL_DIR)) {
      return 1;
    }
  }
  return 0;
}

int isValidWall(struct edge_t e1, struct edge_t e2, gsl_spmatrix_uint *t) {
  if (areNeighbors(e1.to, e2.to, t) && (e1.fr == e2.fr)) {
    return 1;
  }
  return 0;
}

struct move_t makeWall(int id, vertex_t s, vertex_t f1, vertex_t f2) {
  struct move_t m;
  m.c = id;   // Player making the move
  m.t = WALL; // Move type is wall placement

  // Define the two edges that form the wall
  m.e[0].fr = s; // First edge: from s to f1
  m.e[0].to = f1;
  m.e[1].fr = s; // Second edge: from s to f2
  m.e[1].to = f2;
  return m;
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

vertex_t *shortestPath_GameRules(vertex_t fr, vertex_t to,
                                 vertex_t opponent_pos, enum dir_t start_dir,
                                 gsl_spmatrix_uint *t) {

  if (fr >= t->size1 || to >= t->size1) {
    return NULL;
  }
  if (fr == to) {
    vertex_t *path = malloc(sizeof(vertex_t));
    path[0] = fr;
    return path;
  }

  size_t n = t->size1;
  size_t *dist = malloc(n * sizeof(size_t));
  vertex_t *parent = malloc(n * sizeof(vertex_t));
  int *visited = calloc(n, sizeof(int));
  enum dir_t *dir_from =
      malloc(n * sizeof(enum dir_t)); // pour garder la direction d'arrivée
  vertex_t *queue = malloc(n * sizeof(vertex_t));
  size_t front = 0, rear = 0;

  for (size_t i = 0; i < n; i++) {
    dist[i] = SIZE_MAX;
    parent[i] = -1;
    dir_from[i] = 0;
  }

  dist[fr] = 0;
  dir_from[fr] = start_dir;
  queue[rear++] = fr;

  while (front < rear) {
    vertex_t current = queue[front++];
    visited[current] = 1;

    vertex_t *accessibles =
        valid_moves(current, opponent_pos, dir_from[current], t);
    for (int i = 0; accessibles[i] != t->size1; i++) {
      vertex_t next = accessibles[i];

      if (!visited[next] && dist[next] > dist[current] + 1) {
        dist[next] = dist[current] + 1;
        parent[next] = current;

        // nouvelle direction
        vertex_t *path = shortestPath(current, next, t);
        size_t path_len = distance(current, next, t);
        dir_from[next] = get_direction(path[path_len - 1], path[path_len], t);
        free(path);

        queue[rear++] = next;

        if (next == to)
          break;
      }
    }
    free(accessibles);
  }

  if (dist[to] == SIZE_MAX) {
    free(dist);
    free(parent);
    free(queue);
    free(visited);
    free(dir_from);
    return NULL;
  }

  // Reconstruire le chemin
  size_t len = dist[to] + 1;
  vertex_t *path = malloc(len * sizeof(vertex_t));
  vertex_t temp = to;
  for (size_t i = len - 1; i > 0; i--) {
    path[i] = temp;
    temp = parent[temp];
  }
  path[0] = fr;

  free(dist);
  free(parent);
  free(queue);
  free(visited);
  free(dir_from);

  return path;
}

// retourne la longeur du plus court chemin entre u et v "La Distance".

size_t distance_GameRules(vertex_t fr, vertex_t to, vertex_t opponent_pos,
                          enum dir_t start_dir, gsl_spmatrix_uint *t) {
  vertex_t *path = shortestPath_GameRules(fr, to, opponent_pos, start_dir, t);

  if (path == NULL) {
    return SIZE_MAX;
  }

  size_t path_len = 0;
  while (path[path_len] != to && path_len < SIZE_MAX) {
    path_len++;
  }

  free(path);
  return path_len;
}

// fonction pour retourner l'objective le plus proche (parmi ceux non encore
// checked) de la position actuel du joueur
vertex_t playerClosestObjective_GameRules(struct player_t *p) {
  if (p->num_remaining_objectives == 0)
    return p->g->start[p->color];
  size_t min_distance =
      distance_GameRules(p->position, p->remaining_objectives[0],
                         p->adversary_position, p->previous_dir, p->g->t);
  vertex_t closest_objective = p->remaining_objectives[0];

  for (size_t i = 1; i < p->num_remaining_objectives; i++) {
    size_t current_distance =
        distance_GameRules(p->position, p->remaining_objectives[0],
                           p->adversary_position, p->previous_dir, p->g->t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = p->remaining_objectives[i];
    }
  }
  return closest_objective;
}

// fonction pour retourner l'objective le plus proche (parmi ceux non encore
// checked) de la position actuel du joueur
vertex_t adversaryClosestObjective_GameRules(struct player_t *p) {
  if (p->adversary_num_remaining_objectives == 0)
    return p->g->start[!(p->color)];
  size_t min_distance = distance_GameRules(
      p->adversary_position, p->adversary_remaining_objectives[0], p->position,
      p->adversary_previous_dir, p->g->t);
  vertex_t closest_objective = p->adversary_remaining_objectives[0];

  for (size_t i = 1; i < p->adversary_num_remaining_objectives; i++) {
    size_t current_distance = distance_GameRules(
        p->adversary_position, p->adversary_remaining_objectives[0],
        p->position, p->adversary_previous_dir, p->g->t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = p->adversary_remaining_objectives[i];
    }
  }
  return closest_objective;
}

// fonction qui vérifie pour les deux players qu'il existe au moins un chemin
// pour chacun de ses objectibes à partir de sa position actuel
int hasValidPathToAllObjectives(enum player_color_t c, vertex_t p, vertex_t *o,
                                unsigned int n_o, vertex_t a, vertex_t *a_o,
                                unsigned int n_a_o, struct graph_t *g) {
  if (distance(p, g->start[c], g->t) == SIZE_MAX ||
      distance(a, g->start[!c], g->t) == SIZE_MAX)
    return 0;

  for (size_t i = 0; i < n_o; i++) {
    if (distance(p, o[i], g->t) == SIZE_MAX)
      return 0;
  }
  for (size_t i = 0; i < n_a_o; i++) {
    if (distance(a, a_o[i], g->t) == SIZE_MAX)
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
// jusqu'à 2 sommets, puis ajouter les voisins restants non pris en compte(en
// verifie aussi les murs(donc si accessible ou pas))
vertex_t *valid_moves(vertex_t player_pos, vertex_t adver_pos,
                      enum dir_t previous_dir, gsl_spmatrix_uint *t) {
  if (previous_dir == 0) {
    return neighbors(player_pos, t);
  }
  int count = 0;
  vertex_t from = player_pos;
  vertex_t current = from;
  vertex_t opponent = adver_pos;

  vertex_t *accessible = (vertex_t *)malloc(t->size1 * sizeof(vertex_t));

  // Tableau pour savoir quels voisins ont déjà été ajoutés
  vertex_t added[t->size1];
  for (size_t i = 0; i < t->size1; i++) {
    added[i] = 0;
  }

  // 1. Recherche dans la même direction jusqu'à 3 sommets
  for (int depth = 0; depth < 3; depth++) {
    vertex_t next = t->size1;

    for (int k = t->p[current]; k < t->p[current + 1]; k++) {
      if ((enum dir_t)t->data[k] == previous_dir &&
          (vertex_t)t->i[k] != opponent) {
        next = t->i[k];
        break;
      }
    }

    if (distance(from, next, t) == SIZE_MAX) {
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
      vertex_t next = t->size1;

      for (int k = t->p[current]; k < t->p[current + 1]; k++) {
        if ((enum dir_t)t->data[k] == direction &&
            (vertex_t)t->i[k] != opponent) {
          next = t->i[k];
          break;
        }
      }

      if (distance(from, next, t) == SIZE_MAX) {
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
  for (int k = t->p[from]; k < t->p[from + 1]; k++) {
    if (t->data[k] == WALL_DIR)
      continue;
    vertex_t neighbor = t->i[k];
    if (!added[neighbor] && (distance(from, neighbor, t) != SIZE_MAX) &&
        neighbor != opponent) {
      accessible[count++] = neighbor;
      added[neighbor] = 1;
    }
  }

  // 4. Recherche des adversaires adjacents et possibilité de saut
  if (can_jump(from, opponent, t)) {
    // Trouver les cases adjacentes à l'adversaire
    for (int k = t->p[opponent]; k < t->p[opponent + 1]; k++) {
      vertex_t adjacent = t->i[k];
      if (adjacent != from && !added[adjacent] &&
          (distance(from, adjacent, t) != SIZE_MAX)) {
        accessible[count++] = adjacent;
        added[adjacent] = 1;
      }
    }
  }
  accessible[count] = t->size1;
  return accessible;
}

// fonction pour vérifier si le move vers le sommets donée est valide
int is_valid_move(vertex_t u, vertex_t player_pos, vertex_t adver_pos,
                  enum dir_t previous_dir, gsl_spmatrix_uint *t) {

  vertex_t *acc_vertices = valid_moves(player_pos, adver_pos, previous_dir, t);
  int i = 0;
  while (acc_vertices[i] != t->size1) {
    if (acc_vertices[i] == u) {
      free(acc_vertices);
      return 1;
    }
    i++;
  }
  free(acc_vertices);
  return 0;
}

// fonction qui verifie si l'action (move ou wall) est valide
int is_valid_action(struct move_t move, enum dir_t previous_dir, vertex_t p,
                    vertex_t *o, unsigned int n_o, vertex_t a, vertex_t *a_o,
                    unsigned int n_a_o, struct graph_t *g) {
  // Check if the move is valid
  if (move.t == MOVE) {
    // cas ou previopus_move = 0 au début !!!!!
    return move.m <= g->t->size1 &&
           is_valid_move(move.m, p, a, previous_dir, g->t);
  }
  if (move.t == WALL) {
    return move.e[0].fr <= g->t->size1 && move.e[0].to <= g->t->size1 &&
           move.e[1].fr <= g->t->size1 && move.e[1].to <= g->t->size1 &&
           gsl_spmatrix_uint_get(g->t, move.e[0].fr, move.e[0].to) != 7 &&
           gsl_spmatrix_uint_get(g->t, move.e[1].fr, move.e[1].to) != 7 &&
           gsl_spmatrix_uint_get(g->t, move.e[0].fr, move.e[0].to) != 0 &&
           gsl_spmatrix_uint_get(g->t, move.e[1].fr, move.e[1].to) != 0 &&
           hasValidPathToAllObjectives(move.c, p, o, n_o, a, a_o, n_a_o, g);
  }
  return 1;
}

// fonction qui verifie si le sommet est accessible(pas de wall)
int is_accessible(vertex_t u, vertex_t player_pos, gsl_spmatrix_uint *t) {
  for (unsigned int i = 1; i < 7; i++) {
    if (gsl_spmatrix_uint_get(t, player_pos, u) == i) {
      return 1;
    }
  }
  return 0;
}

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

unsigned int sum(int fr, int to) {
  if (fr > to)
    return 0;
  unsigned int s = 0;
  for (int i = fr; i <= to; i++) {
    s += i;
  }
  return s;
}

int index(unsigned int value, unsigned int t[], int size) {
  for (int i = 1; i < size; i++) {
    if (value < t[i]) {
      return i - 1;
    }
  }
  return size - 1;
}

// pos point_to_pos(vertex_t v, int m) {
//   pos p = {0, 0};
//   unsigned int origins[m + (m - 1)];
//   origins[0] = 0;
//   for (int i = 1; i < m; i++) {
//     origins[i] = origins[i - 1] + m + i;
//   }
//   for (int i = 0; i < m - 1; i++) {
//     origins[m + i] = origins[m + i - 1] + (m + 1 - i);
//     printf(" %d " , origins[m+i]);
//   }
//   unsigned int last = sum(m, 2 * m - 1) - 1;
//   if (v <= last) {
//     unsigned int values[m];
//     values[0] = 0;
//     for (int i = 1; i < m; i++) {
//       values[i] = values[i - 1] + m + i - 1;
//     }
//     int j = index(v, values, m);
//     p.r = j;
//     if (values[j] == v) {
//       p.q = -j;
//       return p;
//     } else {
//       p.q = v - values[j] - j;
//       return p;
//     }
//   } else {
//     unsigned int values[m];
//     values[0] = last + 1;
//     for (int i = 1; i < m; i++) {
//       values[i] = values[i - 1] + m - (m - i) - 1;
//     }
//     int j = index(v, values, m);
//     p.r = m + j - 1;
//     p.q = v - origins[m + j - 1];
//     return p;
//   }
// }

pos point_to_pos(unsigned int v, int m) {
  pos p = {0, 0};
  unsigned int origins[2 * m - 1];
  origins[0] = 0;

  for (int i = 1; i < m; i++) {
      origins[i] = origins[i - 1] + m + (i - 1);
  }

  for (int i = 0; i < m - 1; i++) {
      origins[m + i] = origins[m + i - 1] + (m - i);
  }

  unsigned int last = sum(m, 2 * m - 1) - 1;

  if (v <= last) {
      unsigned int values[m];
      values[0] = 0;
      for (int i = 1; i < m; i++) {
          values[i] = values[i - 1] + m + (i - 1);
      }

      int j = index(v, values, m);
      p.r = j;
      if (values[j] == v) {
          p.q = -j;
      } else {
          p.q = (int)(v - values[j]) - j;
      }
  } else {
      unsigned int values[m - 1];
      values[0] = last + 1;
      for (int i = 1; i < m - 1; i++) {
          values[i] = values[i - 1] + (m - i);
      }

      int j = index(v, values, m - 1);
      p.r = m + j;
      p.q = (int)(v - origins[m + j]);
  }

  return p;
}

double euclidéenne(pos a, pos b) {
  int dq = a.q - b.q;
  int dr = a.r - b.r;
  return sqrt(dq * dq + dr * dr);
}

double heuristique(vertex_t start , vertex_t objective , int m){
  return euclidéenne(point_to_pos(start , m) , point_to_pos(objective , m));
}

void finalizeCommon(struct player_t *p) {
  free_graph(p->g);
  free(p->remaining_objectives);
  free(p->adversary_remaining_objectives);
  free(p);
}
