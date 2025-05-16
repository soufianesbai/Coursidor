#include "common.h"

/* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
 */

struct move_t
commonPlay(const struct move_t previous_move, unsigned int player_id,
           struct state_t *s,
           enum move_type_t (*Choice)(unsigned int, struct state_t *),
           vertex_t (*Vertex)(unsigned int, struct state_t *),
           struct edge_t *(*Edge)(unsigned int, struct state_t *)) {

  freeData(newState(previous_move, s));

  struct move_t next_move;
  next_move.c = player_id;
  enum move_type_t op_choice = Choice(player_id, s);

  if (op_choice == MOVE) {
    assert(Vertex);
    vertex_t move = Vertex(player_id, s);
    next_move.t = MOVE;
    next_move.m = move;
  } else if (op_choice == WALL) {
    assert(Edge);
    struct edge_t *e = Edge(player_id, s);
    if (e == NULL) {
      assert(Vertex);
      vertex_t move = Vertex(player_id, s);
      next_move.t = MOVE;
      next_move.m = move;
    } else {
      next_move.t = WALL;
      next_move.e[0] = e[0];
      next_move.e[1] = e[1];
      free(e);
      printf(
          "\nPlayer %s%c%s has placed a wall between %u -- %u and %u -- %u\n",
          COLOR(player_id), LETTER(player_id), RESET_COLOR, next_move.e[0].fr,
          next_move.e[0].to, next_move.e[1].fr, next_move.e[1].to);
    }
  } else {
    next_move.t = NO_TYPE;
  }
  freeData(newState(next_move, s));
  return next_move;
}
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

// function that returns the direction (N, NE, ...) from the enum_dir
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

// function that returns the direction between two vertices
enum dir_t get_direction(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  return (gsl_spmatrix_uint_get(t, u, v));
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

// Function that returns the list of neighbors of a given vertex.
vertex_t *neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  assert(u < t->size1);
  vertex_t *neighbors = (vertex_t *)malloc(7 * sizeof(vertex_t));
  size_t count = 0;
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    if (t->data[i] == WALL_DIR)
      continue;                   // walls are not taken into account
    neighbors[count++] = t->i[i]; // get the row index of each non-zero element
  }
  neighbors[count] = t->size1; // Indicate end of list
  return neighbors;
}

// returns the number of neighbors of a given vertex
int num_neighbors(vertex_t u, gsl_spmatrix_uint *t) {
  vertex_t *neighbs = neighbors(u, t);
  int i = 0;
  while (neighbs[i] != t->size1) {
    i++;
  }
  return i;
}

// boolean that checks whether a vertex has a neighbor or not
int has_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type) {
  for (size_t i = 0; i < t->size2; i++) {
    if (gsl_spmatrix_uint_get(t, u, i) == type) {
      return 1;
    }
  }
  return 0;
}

// return the neighbor of a vertex in a given direction
vertex_t get_neighbor(vertex_t u, gsl_spmatrix_uint *t, enum dir_t type) {
  for (int i = t->p[u]; i < t->p[u + 1]; i++) {
    if (t->data[i] == type) {
      return t->i[i];
    }
  }
  return t->size2;
}

// checks if two vertices are neighbors
int areNeighbors(vertex_t u, vertex_t v, gsl_spmatrix_uint *t) {
  return gsl_spmatrix_uint_get(t, u, v) != NO_EDGE &&
         gsl_spmatrix_uint_get(t, u, v) != WALL_DIR;
}

// checks if the wall placement is valid
int isValidWall(struct edge_t e[2], gsl_spmatrix_uint *t) {

  return (e[0].fr <= t->size1 && e[0].to <= t->size1 && e[1].fr <= t->size1 &&
          e[1].to <= t->size1 && areNeighbors(e[0].to, e[1].to, t) &&
          (e[0].fr == e[1].fr) &&
          gsl_spmatrix_uint_get(t, e[0].fr, e[0].to) != WALL_DIR &&
          gsl_spmatrix_uint_get(t, e[1].fr, e[1].to) != WALL_DIR &&
          gsl_spmatrix_uint_get(t, e[0].fr, e[0].to) != NO_EDGE &&
          gsl_spmatrix_uint_get(t, e[1].fr, e[1].to) != NO_EDGE);
}

// placement of a wall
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

// move towards a given vertex
struct move_t makeMove(int id, vertex_t to) {
  struct move_t m;
  m.c = id;   // Player making the move
  m.t = MOVE; // Move type is movement
  m.m = to;   // Target vertex for the move
  return m;
}

// checks if an action (move or wall) is valid
int validAction(unsigned int id, struct move_t move, struct state_t *s) {

  if (move.c != id) {
    return WRONGID;
  }

  // Check if the move is valid
  if (move.t == MOVE) {
    if (!(move.m <= stateMatrix(s)->size1 && is_valid_move(move.m, id, s)))
      return INVALIDMOVE;
  }
  if (move.t == WALL) {
    if (!stateNumWalls(id, s)) {
      return WALLSRANOUT;
    }
    gsl_spmatrix_uint *t = stateMatrix(s);
    int res = isValidWall(move.e, t);
    struct data_t *d = newState(move, s);
    res = res && hasValidPathToAllObjectives(s);
    revertState(s, d);
    freeData(d);
    if (!res) {
      return INVALIDWALL;
    }
  }
  return VALID;
}

// Returns the shortest path between two vertices u and v. Moving only one step.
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
  int *visited = calloc(n, sizeof(int));
  size_t front = 0, rear = 0;

  for (size_t i = 0; i < n; i++) {
    dist[i] = SIZE_MAX;
    parent[i] = -1;
  }

  dist[u] = 0;
  queue[rear++] = u;

  while (front < rear) {
    vertex_t current = queue[front++];
    visited[current] = 1;

    for (int i = t->p[current]; i < t->p[current + 1]; i++) {
      if (t->data[i] == WALL_DIR)
        continue;

      vertex_t neighbor = t->i[i];

      if (!visited[neighbor] && dist[neighbor] > dist[current] + 1) {
        dist[neighbor] = dist[current] + 1;
        parent[neighbor] = current;
        queue[rear++] = neighbor;

        if (neighbor == v)
          break;
      }
    }
  }

  if (dist[v] == SIZE_MAX) {
    // No path found
    free(dist);
    free(parent);
    free(queue);
    free(visited);
    return NULL;
  }

  // Reconstruct the path from v to u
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
  free(visited);
  return path;
}

// Returns the length of the shortest path between vertices u and v.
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

// Function that returns the closest objective (among those not yet checked)
// from the player's current position.
vertex_t closestObjective(unsigned int id, struct state_t *s) {
  unsigned int numObj = stateNumObj(id, s);
  if (numObj == 0)
    return stateStart(id, s);

  gsl_spmatrix_uint *t = stateMatrix(s);
  vertex_t *obj = stateObj(id, s);
  vertex_t pos = statePos(id, s);

  size_t min_distance = distance(pos, obj[0], t);
  vertex_t closest_objective = obj[0];

  for (size_t i = 1; i < numObj; i++) {
    size_t current_distance = distance(pos, obj[i], t);
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = obj[i];
    }
  }
  return closest_objective;
}

vertex_t *accessiblesInDirection(vertex_t fr, enum dir_t d, int limit,
                                 gsl_spmatrix_uint *t) {
  assert(limit >= 0 && limit < 4);
  assert(d > 0 && d <= 6);

  vertex_t *acc = (vertex_t *)malloc(4 * sizeof(vertex_t));
  int count = 0;
  vertex_t current = fr;
  for (int depth = 0; depth < limit; depth++) {
    vertex_t next = t->size1;

    for (int k = t->p[current]; k < t->p[current + 1]; k++) {
      if ((enum dir_t)t->data[k] == d) {
        next = t->i[k];
        break;
      }
    }

    if (next == t->size1) {
      break;
    }
    acc[count++] = next;
    current = next;
  }
  acc[count] = t->size1; // Indicate end of list
  return acc;
}

// Function to find neighbors in the same direction, or at +30° and -30° angles,
// up to 2 vertices away, then add the remaining neighbors not yet considered
// (also checks for walls).
struct accessibles_t *accessibleFrom(vertex_t fr, enum dir_t prevDir,
                                     vertex_t jmp, int valid,
                                     gsl_spmatrix_uint *t) {
  if (prevDir == NO_EDGE) {
    vertex_t *n = neighbors(fr, t);
    vertex_t *acc = (vertex_t *)malloc(7 * sizeof(vertex_t));
    enum dir_t *d = (enum dir_t *)malloc(6 * sizeof(enum dir_t));
    int i = 0;
    for (int j = 0; n[j] != t->size1; j++) {
      if (valid && n[j] == jmp)
        continue;
      acc[i] = n[j];
      d[i] = gsl_spmatrix_uint_get(t, fr, n[j]);
      i++;
    }
    acc[i] = t->size1;
    free(n);
    struct accessibles_t *a = malloc(sizeof(struct accessibles_t));
    a->v = acc;
    a->d = d;
    a->l = i;
    return a;
  }
  int count = 0;

  vertex_t *accessible = (vertex_t *)malloc(16 * sizeof(vertex_t));
  enum dir_t *directions = (enum dir_t *)malloc(16 * sizeof(enum dir_t));
  struct accessibles_t *a = malloc(sizeof(struct accessibles_t));
  a->v = accessible;
  a->d = directions;

  // Array to track which neighbors have already been added
  vertex_t added[t->size1];
  for (size_t i = 0; i < t->size1; i++) {
    added[i] = 0;
  }

  vertex_t *forward = accessiblesInDirection(fr, prevDir, 3, t);
  int k = 0;
  while (forward[k] != t->size1)
    k++;
  for (int i = 0; forward[i] != t->size1; i++) { // copy
    if (valid && forward[i] == jmp)
      break;
    accessible[count] = forward[i];
    directions[count] = prevDir;
    count++;
    added[forward[i]] = 1;
  }
  free(forward);

  // 2. Search in the +30° and -30° directions up to 2 vertices in each
  // direction
  enum dir_t sides[2] = {next_dir(prevDir), prev_dir(prevDir)};
  for (int i = 0; i < 2; i++) {
    enum dir_t direction = sides[i];

    vertex_t *side = accessiblesInDirection(fr, direction, 2, t);
    for (int i = 0; side[i] != t->size1; i++) { // copy
      if (valid && side[i] == jmp)
        break;
      accessible[count] = side[i];
      directions[count] = direction;
      count++;
      added[side[i]] = 1;
    }
    free(side);
  }

  // 3. Add all remaining neighbors not yet considered
  for (int k = t->p[fr]; k < t->p[fr + 1]; k++) {
    if (t->data[k] == WALL_DIR)
      continue;
    if (valid && (vertex_t)t->i[k] == jmp)
      continue;
    vertex_t neighbor = t->i[k];
    if (!added[neighbor]) {
      accessible[count] = neighbor;
      directions[count] = (enum dir_t)t->data[k];
      count++;
      added[neighbor] = 1;
    }
  }

  // 4. Search for adjacent opponents and possible jump
  if (areNeighbors(fr, jmp, t)) {
    // Find the squares adjacent to the opponent
    for (int k = t->p[jmp]; k < t->p[jmp + 1]; k++) {
      if (t->data[k] == WALL_DIR)
        continue;
      vertex_t adjacent = t->i[k];
      if (adjacent != fr && !added[adjacent]) {
        accessible[count] = adjacent;
        directions[count] = (enum dir_t)t->data[k];
        count++;
        added[adjacent] = 1;
      }
    }
  }
  accessible[count] = t->size1; // Indicate end of list

  a->l = count;
  return a;
}

// Returns the shortest path between two vertices u and v considering all
// possible moves allowed by the game rules.
struct path_t shortestPath_GameRules(vertex_t nodes[3], enum dir_t start_dir,
                                     int valid, gsl_spmatrix_uint *t) {

  for (int i = 0; i < 3; i++) {
    assert(nodes[i] <= t->size1);
  }

  if (nodes[1] == nodes[0]) {
    vertex_t *path = malloc(sizeof(vertex_t));
    path[0] = nodes[0];
    return (struct path_t){path, NULL, 0};
  }

  size_t n = t->size1;
  size_t *dist = malloc(n * sizeof(size_t));
  vertex_t *parent = malloc(n * sizeof(vertex_t));

  int *visited = calloc(n, sizeof(int));
  enum dir_t *dir_from =
      malloc(n * sizeof(enum dir_t)); // to keep the arrival direction
  vertex_t *queue = malloc(n * sizeof(vertex_t));
  size_t front = 0, rear = 0;

  for (size_t i = 0; i < n; i++) {
    dist[i] = SIZE_MAX;
    parent[i] = -1;
    dir_from[i] = 0;
  }

  vertex_t fr = nodes[0];
  vertex_t to = nodes[1];
  vertex_t jmp = nodes[2];

  dist[fr] = 0;
  dir_from[fr] = start_dir;
  queue[rear++] = fr;

  while (front < rear) {
    vertex_t current = queue[front++];
    visited[current] = 1;

    struct accessibles_t *a =
        accessibleFrom(current, dir_from[current], jmp, valid, t);
    vertex_t *accessibles = a->v;
    enum dir_t *directions = a->d;
    for (size_t i = 0; i < a->l; i++) {
      vertex_t next = accessibles[i];

      if (!visited[next] && dist[next] > (dist[current] + 1)) {
        dist[next] = dist[current] + 1;
        parent[next] = current;

        // new direction
        dir_from[next] = directions[i];

        queue[rear++] = next;

        if (next == to)
          break;
      }
    }
    free(accessibles);
    free(directions);
    free(a);
  }

  if (dist[to] == SIZE_MAX) {
    free(dist);
    free(parent);
    free(queue);
    free(visited);
    free(dir_from);
    return (struct path_t){NULL, NULL, SIZE_MAX};
  }

  // Reconstruct the path
  size_t len = dist[to] + 1;
  vertex_t *path = malloc(len * sizeof(vertex_t));
  enum dir_t *path_dir = malloc((len - 1) * sizeof(enum dir_t));
  vertex_t temp = to;
  enum dir_t temp_dir = dir_from[to];
  for (size_t i = len - 1; i > 0; i--) {
    path[i] = temp;
    temp = parent[temp];

    path_dir[i - 1] = temp_dir;
    temp_dir = dir_from[temp];
  }
  path[0] = fr;

  free(dist);
  free(parent);
  free(queue);
  free(visited);
  free(dir_from);

  return (struct path_t){path, path_dir, len};
}

// frees the content of the path
void freePathContent(struct path_t path) {
  if (path.path != NULL) {
    free(path.path);
  }
  if (path.dirs != NULL) {
    free(path.dirs);
  }
}

// Returns the length of the shortest path between u and v considering all
// possible moves allowed by the game rules..
size_t distance_GameRules(vertex_t nodes[3], enum dir_t start_dir, int valid,
                          gsl_spmatrix_uint *t) {
  struct path_t path = shortestPath_GameRules(nodes, start_dir, valid, t);
  if (path.path != NULL) {
    free(path.path);
  }
  if (path.dirs != NULL) {
    free(path.dirs);
  }

  return path.length - 1;
}

struct cost_t cost_GameRules(vertex_t nodes[3], vertex_t *obj, int n,
                             enum dir_t start_dir, gsl_spmatrix_uint *t) {
  struct path_t path = shortestPath_GameRules(nodes, start_dir, 0, t);
  struct cost_t p;

  p.l = path.length - 1;

  if (path.dirs == NULL) {
    assert(path.length <= 1);
    p.mask = 0;
    p.last_d = NO_EDGE;
    free(path.path);
    return p;
  }

  int mask = 0;
  for (int j = 0; path.path[j] != nodes[1]; j++) {
    for (int i = 0; i < n; i++) {
      if (path.path[j] == obj[i]) {
        mask |= (1 << i);
      }
    }
  }

  p.mask = mask;
  p.last_d = path.dirs[path.length - 2];

  free(path.path);
  free(path.dirs);

  return p;
}

// Function to return the closest objective (among those not yet checked)
// from the player's current position using all valid moves.
vertex_t closestObjective_GameRules(unsigned int id, struct state_t *s) {
  unsigned int numObj = stateNumObj(id, s);
  vertex_t pos = statePos(id, s);
  vertex_t *obj = stateObj(id, s);
  if (numObj == 0)
    return stateStart(id, s);
  size_t min_distance =
      distance_GameRules((vertex_t[3]){pos, obj[0], statePos(!id, s)},
                         stateDir(id, s), 1, stateMatrix(s));
  vertex_t closest_objective = obj[0];

  for (size_t i = 1; i < numObj; i++) {
    size_t current_distance =
        distance_GameRules((vertex_t[3]){pos, obj[i], statePos(!id, s)},
                           stateDir(id, s), 1, stateMatrix(s));
    if (current_distance < min_distance) {
      min_distance = current_distance;
      closest_objective = obj[i];
    }
  }
  return closest_objective;
}

// Function that checks for both players that there is at least one valid path
// to each of their objectives from their current positions.
int hasValidPathToAllObjectives(struct state_t *s) {
  vertex_t p = statePos(0, s);
  vertex_t a = statePos(1, s);
  gsl_spmatrix_uint *t = stateMatrix(s);
  if (distance(p, stateStart(0, s), t) == SIZE_MAX ||
      distance(a, stateStart(1, s), t) == SIZE_MAX)
    return 0;

  vertex_t *o = stateObj(0, s);
  for (size_t i = 0; i < stateNumObj(0, s); i++) {
    if (distance(p, o[i], t) == SIZE_MAX)
      return 0;
  }
  vertex_t *a_o = stateObj(0, s);
  for (size_t i = 0; i < stateNumObj(0, s); i++) {
    if (distance(a, a_o[i], t) == SIZE_MAX)
      return 0;
  }
  return 1;
}

// Function to check if a jump move is possible.
int can_jump(struct state_t *s) {
  if (!areNeighbors(statePos(0, s), statePos(1, s), stateMatrix(s))) {
    return 0;
  }
  return 1;
}

// Function to find neighbors in the same direction, or at +30° and -30°
// up to 2 vertices away, then add the remaining neighbors not yet considered
// (also checks for walls)
vertex_t *valid_moves(unsigned int id, struct state_t *s) {
  struct accessibles_t *a = accessibleFrom(statePos(id, s), stateDir(id, s),
                                           statePos(!id, s), 1, stateMatrix(s));
  vertex_t *acc_vertices = (vertex_t *)malloc((a->l + 1) * sizeof(vertex_t));
  memcpy(acc_vertices, a->v, (a->l) * sizeof(vertex_t));
  acc_vertices[a->l] = stateMatrix(s)->size1; // Indicate end of list
  free(a->v);
  free(a->d);
  free(a);
  return acc_vertices;
}

// Function to check if the move to the given vertex is valid
int is_valid_move(vertex_t u, unsigned int id, struct state_t *s) {
  if (u == statePos(id, s) || u == statePos(!id, s)) {
    return 0;
  }
  vertex_t *acc_vertices = valid_moves(id, s);
  int i = 0;
  gsl_spmatrix_uint *t = stateMatrix(s);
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

  // Adding vertices
  for (vertex_t i = 0; i < t->size1; i++) {
    fprintf(file, "  %u;\n", i);
  }

  // Adding edges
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

void dotfile_holey(char *name, gsl_spmatrix_uint *t) {
  FILE *file = fopen(name, "w");
  if (!file) {
    perror("Erreur lors de l'ouverture du fichier DOT");
    return;
  }

  fprintf(file, "graph G {\n");
  fprintf(file, "  layout=neato;\n");  // permet une disposition libre
  fprintf(file, "  overlap=false;\n"); // évite que les nœuds se chevauchent
  fprintf(file, "  node [shape=circle, fixedsize=true, width=0.3, fontsize=8, "
                "style=filled, fillcolor=gray];\n");
  fprintf(file, "  edge [color=red, penwidth=0.5];\n");

  size_t n = t->size1;

  // Ajout des sommets sans coordonnées
  for (vertex_t i = 0; i < n; i++) {
    fprintf(file, "  %u;\n", i);
  }

  // Ajout des arêtes (suppose edgesCompressed retourne des arêtes valides)
  struct edge_t *edges = edgesCompressed(t);
  for (size_t i = 0; i < n * n; i++) {
    if (edges[i].to == n)
      break;
    if (edges[i].fr < edges[i].to) {
      fprintf(file, "  %u -- %u;\n", edges[i].fr, edges[i].to);
    }
  }

  fprintf(file, "}\n");
  fclose(file);
  free(edges);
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

// Converts a vertex index to its corresponding position (q, r)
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

// Computes the Euclidean distance between two positions on the grid.
double euclideenne(pos a, pos b) {
  int dq = a.q - b.q;
  int dr = a.r - b.r;
  return sqrt(dq * dq + dr * dr);
}

// Heuristic function estimating the distance between start and objective
// vertices using Euclidean distance.
double heuristique(vertex_t start, vertex_t objective, int m) {
  return euclideenne(point_to_pos(start, m), point_to_pos(objective, m));
}

// A smarter heuristic estimating distance between vertices using hex grid
// properties and alternative path calculations.
size_t heuristiqueSmart(vertex_t start, vertex_t objective, int m) {
  pos a = indexToPos(start, m);
  pos b = indexToPos(objective, m);
  int dq = a.q - b.q;
  int dqp = (dq > 0) ? dq : -dq;
  int dr = a.r - b.r;
  int drp = (dr > 0) ? dr : -dr;
  // vertex_t upperlimit =
  //     (vertex_t)((m + 2) * (m - 1) + (((m - 2) * (m - 1)) / 2));
  if (a.r == b.r) {
    return (size_t)dqp;
  }
  if (a.q == b.q || a.q + a.r == b.q + b.r) {
    return (size_t)drp;
  }
  pos x = {.q = a.q, .r = b.r};
  pos x1 = {.q = b.q, .r = a.r};
  int delta = a.q + a.r - b.q - b.r;
  pos x2 = {.q = a.q - delta, .r = a.r};
  pos x3 = {.q = a.q, .r = a.r - delta};
  pos x4 = {.q = a.q - dq, .r = a.r + dq};
  pos x5 = {.q = a.q - dr, .r = a.r + dr};
  pos t[6] = {x, x1, x2, x3, x4, x5};
  size_t min = SIZE_MAX;
  for (int i = 0; i < 6; i++) {
    if (isValid(t[i], m)) {
      size_t d = heuristiqueSmart(start, posToIndex(t[i], m), m) +
                 heuristiqueSmart(posToIndex(t[i], m), objective, m);
      if (d < min) {
        min = d;
      }
    }
  }
  return min;
}
