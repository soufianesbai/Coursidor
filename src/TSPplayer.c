#include "common.h"
#include "player.h"
#include <dlfcn.h>
#include <limits.h>
#include <stdlib.h>

// global variable holding the player created by 'initialize'
unsigned int id;
struct state_t *s;

char const *get_player_name() { return "TSPplayer"; }

// gets the subset of objectives corresponding to the mask
// returns a list that end with UINT_MAX
vertex_t *getSubset(int mask, int n, vertex_t *objectives) {
  int count = 0;
  for (int i = 0; i < n; i++) {
    if (mask & (1 << i)) {
      count++;
    }
  }
  vertex_t *subset = malloc((count + 1) * sizeof(vertex_t));
  int index = 0;
  for (int i = 0; i < n; i++) {
    if (mask & (1 << i)) {
      subset[index++] = objectives[i];
    }
  }
  subset[index] = UINT_MAX;
  return subset;
}

// gets the mask of the subset "subset" requires that "subset" has UINT_MAX at
// the end and that "objectives" is the list of objectives of size n
int getMask(vertex_t *subset, vertex_t *objectives, int n) {
  int mask = 0;
  for (int i = 0; i < n; i++) {
    int j = 0;
    while (subset[j] != UINT_MAX) {
      if (subset[j] == objectives[i]) {
        mask |= (1 << i);
        break;
      }
      j++;
    }
  }
  return mask;
}

// Prints the subset of vertices
void printSubset(vertex_t *subset, int n) {
  printf("{ ");
  for (int i = 0; i < n && subset[i] != UINT_MAX; i++) {
    printf("%u ", subset[i]);
  }
  printf("}\n");
}
// Define infinity value for dists
#define INF INT_MAX

typedef struct {
  vertex_t *path; // Stores the path vertices
  int cost;       // Total cost of the path
} tsp_result_t;

/**
 * Solves the TSP problem using Held-Karp algorithm (dynamic programming)
 *
 * @param objectives Array of vertices to visit
 * @param n Number of vertices
 * @param t Adjacency matrix
 * @param dist Function to calculate dist between vertices
 * @return The optimal TSP tour
 */

// Solves the Traveling Salesman Problem using Held-Karp algorithm
tsp_result_t solve_tsp(vertex_t *objectives, int n, gsl_spmatrix_uint *t) {
  // Special case: if n == 1, just return the single vertex
  if (n == 1) {
    tsp_result_t result;
    result.path = malloc(3 * sizeof(vertex_t));
    result.path[0] = objectives[0];
    result.path[1] = stateStart(id, s); // Terminator
    result.path[2] = UINT_MAX;          // Terminator
    result.cost = 0;                    // c pas utilisé dans ce cas
    return result;
  }

  // Need 2^n entries in our DP table
  int num_subsets = 1 << n;

  // DP[mask][i] = minimum dist of path visiting all vertices in mask and ending
  // at vertex i
  int **dp = malloc(num_subsets * sizeof(int *));
  int **parent = malloc(num_subsets * sizeof(int *)); // To reconstruct the path
  // enum dir_t **dir = malloc(num_subsets * sizeof(enum dir_t *));

  for (int i = 0; i < num_subsets; i++) {
    dp[i] = malloc(n * sizeof(int));
    parent[i] = malloc(n * sizeof(int));
    for (int j = 0; j < n; j++) {
      dp[i][j] = INF;
      parent[i][j] = -1;
    }
  }

  // Base cases: direct paths from g_start to each objective
  for (int i = 0; i < n; i++) {
    dp[1 << i][i] = distance(statePos(id, s), objectives[i], t);
  }
  // Fill the DP table
  for (int mask = 1; mask < num_subsets; mask++) {
    for (int curr = 0; curr < n; curr++) {
      // Skip if current vertex is not in the mask
      if (!(mask & (1 << curr)))
        continue;

      // Skip if only looking at one vertex (base case already handled)
      if (mask == (1 << curr))
        continue;

      // Calculate best path to current vertex through all possible last
      // vertices
      int mask_without_curr = mask & ~(1 << curr);
      for (int prev = 0; prev < n; prev++) {
        // Skip if prev is not in the mask or if prev is curr
        if (prev == curr || !(mask_without_curr & (1 << prev)))
          continue;

        int dis = dp[mask_without_curr][prev] +
                  distance(objectives[prev], objectives[curr], t);

        if (dis < dp[mask][curr]) {
          dp[mask][curr] = dis;
          parent[mask][curr] = prev;
        }
      }
    }
  }

  // Find minimum cost to return to starting vertex
  int final_mask = num_subsets - 1; // All vertices visited
  int min_cost = INF;
  int last_vertex = -1;

  for (int i = 0; i < n; i++) {
    int dis = dp[final_mask][i] + distance(objectives[i], stateStart(id, s), t);
    if (dis < min_cost) {
      min_cost = dis;
      last_vertex = i;
    }
  }

  // Reconstruct the path
  tsp_result_t result;
  result.path = malloc((n + 2) * sizeof(vertex_t));
  result.cost = min_cost;

  // Reconstruct path in reverse
  int curr_mask = final_mask;
  int curr_vertex = last_vertex;
  vertex_t *temp_path = malloc((n + 1) * sizeof(vertex_t));
  int path_idx = 0;

  while (curr_vertex != -1) {
    temp_path[path_idx++] = objectives[curr_vertex];
    int next_vertex = parent[curr_mask][curr_vertex];
    if (next_vertex == -1)
      break;
    curr_mask &= ~(1 << curr_vertex);
    curr_vertex = next_vertex;
  }

  // Reverse the path to get the correct order
  for (int i = 0; i < path_idx; i++) {
    result.path[i] = temp_path[path_idx - 1 - i];
  }
  result.path[path_idx++] = stateStart(id, s);
  result.path[path_idx] = UINT_MAX; // Terminator

  // Free memory
  free(temp_path);
  for (int i = 0; i < num_subsets; i++) {
    free(dp[i]);
    free(parent[i]);
  }
  free(dp);
  free(parent);

  return result;
}

// Initializes player state with the given graph
void initialize(unsigned int player_id, struct graph_t *graph) {
  id = player_id;
  s = initState(graph);
  free_graph(graph);
}

// Finds the best next vertex to move to among given destinations
vertex_t bestChoice(vertex_t jmp, vertex_t dests[3], struct accessibles_t *acc,
                    gsl_spmatrix_uint *t) {
  int twoDests = (dests[0] != dests[1]);
  int threeDests = (dests[1] != dests[2]);
  vertex_t best = UINT_MAX;
  size_t min0_1 = UINT_MAX;
  size_t min1_2 = UINT_MAX;
  size_t min2_3 = UINT_MAX;

  int valid = 0;
  for (int i = 0; acc->v[i] != t->size1; i++) {
    if (acc->v[i] == jmp)
      continue; // skip the jump vertex
    struct path_t path0_1 = shortestPath_GameRules(
        (vertex_t[3]){acc->v[i], dests[0], jmp}, acc->d[i], valid, t);

    struct path_t path1_2;
    if (twoDests) {
      enum dir_t d =
          (path0_1.length) ? path0_1.dirs[path0_1.length - 2] : acc->d[i];
      path1_2 = shortestPath_GameRules((vertex_t[3]){dests[0], dests[1], jmp},
                                       d, valid, t);
    }

    struct path_t path2_3;
    if (threeDests)
      path2_3 =
          shortestPath_GameRules((vertex_t[3]){dests[1], dests[2], jmp},
                                 path1_2.dirs[path1_2.length - 2], valid, t);

    // check if acc->v[i] is a better choice
    int change =
        path0_1.length < min0_1 ||
        (path0_1.length == min0_1 && twoDests &&
         (path1_2.length < min1_2 ||
          (path1_2.length == min1_2 && threeDests && path2_3.length < min2_3)));

    if (i == 0 || change) { // first iteration or better choice
      best = acc->v[i];
      min0_1 = path0_1.length;
      min1_2 = path1_2.length;
      if (threeDests)
        min2_3 = path2_3.length;
    }
    freePathContent(path0_1);
    if (twoDests)
      freePathContent(path1_2);
    if (threeDests)
      freePathContent(path2_3);
  }
  return best;
}

// Chooses the best objective vertex to target next
vertex_t bestObjective(tsp_result_t result, unsigned int id,
                       struct state_t *s) {
  vertex_t dest = result.path[0];
  vertex_t dest1 =
      (stateNumObj(id, s) > 1) ? result.path[1] : stateStart(id, s);
  vertex_t dest2 =
      (stateNumObj(id, s) > 2) ? result.path[2] : stateStart(id, s);
  struct accessibles_t *acc = accessibleFrom(
      statePos(id, s), stateDir(id, s), statePos(!id, s), 1, stateMatrix(s));

  int i = 0;
  enum dir_t dest_dir; // direction to the destination
  int dest_is_acc = 0;
  int dest1_is_acc = 0;

  while (acc->v[i] != stateMatrix(s)->size1) {
    if (acc->v[i] == dest) {
      dest_is_acc = 1;
      dest_dir = acc->d[i];
    }
    if (acc->v[i] == dest1) {
      dest1_is_acc = 1;
    }
    if (dest_is_acc && dest1_is_acc) {
      break;
    }
    i++;
  }

  // if adversary is on the destination
  if (statePos(!id, s) == dest) { // check if dest1 is valid
    if (dest1_is_acc) {
      free(acc->v);
      free(acc->d);
      free(acc);
      return dest1;
    }
    vertex_t to =
        bestChoice(statePos(!id, s), (vertex_t[3]){dest, dest1, dest2}, acc,
                   stateMatrix(s)); // best choice
    free(acc->v);
    free(acc->d);
    free(acc);
    assert(to !=
           UINT_MAX); // dead end , logically its impossible to end up here !!
    return to;
  }

  vertex_t st = statePos(id, s);
  vertex_t to;
  if (!dest_is_acc) {
    to = bestChoice(statePos(!id, s), (vertex_t[3]){dest, dest1, dest2}, acc,
                    stateMatrix(s));
    free(acc->v);
    free(acc->d);
    free(acc);
    return to;
  } else {
    int limit = (dest_dir == stateDir(id, s)) ? 3
                : (dest_dir == prev_dir(stateDir(id, s)) ||
                   (dest_dir == next_dir(stateDir(id, s))))
                    ? 2
                    : 1;
    vertex_t *accInDir =
        accessiblesInDirection(st, dest_dir, limit, stateMatrix(s));

    vertex_t to = dest;
    vertex_t dest3 =
        stateNumObj(id, s) > 3 ? result.path[3] : stateStart(id, s);
    vertex_t prev = st;
    for (int i = 0; accInDir[i] != stateMatrix(s)->size1; i++) {
      if (accInDir[i] == dest) {
        free(accInDir);
        int newLimit = limit - i;
        if (!newLimit)
          break;
        accInDir =
            accessiblesInDirection(prev, dest_dir, newLimit, stateMatrix(s));
        struct accessibles_t *acc2 = malloc(sizeof(*acc2));
        int p = 0;
        while (accInDir[p] != stateMatrix(s)->size1) {
          if (accInDir[p] == statePos(!id, s)) {
            accInDir[p] = stateMatrix(s)->size1;
            break;
          }
          p++;
        }
        acc2->v = accInDir;
        acc2->d = (enum dir_t *)malloc(newLimit * sizeof(enum dir_t));
        for (int j = 0; j < newLimit; j++) {
          acc2->d[j] = dest_dir;
        }
        to = bestChoice(statePos(!id, s), (vertex_t[3]){dest1, dest2, dest3},
                        acc2, stateMatrix(s));

        free(acc2->v);
        free(acc2->d);
        free(acc2);
        break;
      }
      prev = accInDir[i];
    }
    free(acc->v);
    free(acc->d);
    free(acc);
    return to == UINT_MAX ? dest : to;
  }
}

// Computes the optimal next vertex to move to
vertex_t optimalVertex(unsigned int id, struct state_t *s) {
  tsp_result_t result =
      solve_tsp(stateObj(id, s), stateNumObj(id, s), stateMatrix(s));
  vertex_t to = bestObjective(result, id, s);
  free(result.path);
  return to;
}

// Returns the optimal move type
enum move_type_t optimalChoice(unsigned int id, struct state_t *s) {
  id = id;
  s = s;
  return MOVE;
}

struct move_t play(const struct move_t previous_move) {
  return commonPlay(previous_move, id, s, optimalChoice, optimalVertex, NULL);
}

void finalize() { freeState(s); }