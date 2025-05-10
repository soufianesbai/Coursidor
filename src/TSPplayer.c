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
tsp_result_t solve_tsp(vertex_t *objectives, int n, gsl_spmatrix_uint *t,
                       enum dir_t prevDir) {
  // Special case: if n <= 1, just return the single vertex
  if (n == 0) {
    tsp_result_t result;
    result.path = malloc(1 * sizeof(vertex_t));
    result.path[0] = UINT_MAX; // Terminator
    result.cost = (statePos(id, s) == stateStart(id, s))
                      ? 0
                      : distance_GameRules((vertex_t[3]){statePos(id, s),
                                                         stateStart(id, s),
                                                         statePos(!id, s)},
                                           prevDir, t);
    return result;
  }

  // Need 2^n entries in our DP table
  int num_subsets = 1 << n;

  // DP[mask][i] = minimum dist of path visiting all vertices in mask and ending
  // at vertex i
  int **dp = malloc(num_subsets * sizeof(int *));
  int **parent = malloc(num_subsets * sizeof(int *)); // To reconstruct the path
  enum dir_t **dir = malloc(num_subsets * sizeof(enum dir_t *));

  for (int i = 0; i < num_subsets; i++) {
    dp[i] = malloc(n * sizeof(int));
    parent[i] = malloc(n * sizeof(int));
    dir[i] = malloc(n * sizeof(enum dir_t));
    for (int j = 0; j < n; j++) {
      dp[i][j] = INF;
      parent[i][j] = -1;
      dir[i][j] = NO_EDGE;
    }
  }

  // Base cases: direct paths from g_start to each objective
  for (int i = 0; i < n; i++) {
    struct cost_t c = cost_GameRules(
        (vertex_t[3]){statePos(id, s), objectives[i], statePos(!id, s)},
        objectives, n, prevDir, t);
    dp[1 << i][i] = c.l;
    dir[1 << i][i] = c.last_d;
    if (c.mask) {
      dp[c.mask][i] = c.l;
      dir[c.mask][i] = c.last_d;
    }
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

        struct cost_t c = cost_GameRules(
            (vertex_t[3]){objectives[prev], objectives[curr], statePos(!id, s)},
            objectives, n, dir[mask_without_curr][prev], t);

        int dis = dp[mask_without_curr][prev] + c.l;

        if (dis < dp[mask][curr]) {
          dp[mask][curr] = dis;
          parent[mask][curr] = prev;
          dir[mask][curr] = c.last_d;
        }
      }
    }
  }

  // Find minimum cost to return to starting vertex
  int final_mask = num_subsets - 1; // All vertices visited
  int min_cost = INF;
  int last_vertex = -1;

  for (int i = 0; i < n; i++) {
    int dis = dp[final_mask][i] +
              distance_GameRules((vertex_t[3]){objectives[i], stateStart(id, s),
                                               statePos(!id, s)},
                                 dir[final_mask][i], t);
    if (dis < min_cost) {
      min_cost = dis;
      last_vertex = i;
    }
  }

  // Reconstruct the path
  tsp_result_t result;
  result.path = malloc((n + 1) * sizeof(vertex_t));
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
  result.path[path_idx] = UINT_MAX; // Terminator

  // Free memory
  free(temp_path);
  for (int i = 0; i < num_subsets; i++) {
    free(dp[i]);
    free(parent[i]);
    free(dir[i]);
  }
  free(dp);
  free(dir);
  free(parent);

  return result;
}

void initialize(unsigned int player_id, struct graph_t *graph) {
  id = player_id;
  s = initState(graph);
  free_graph(graph);
}

// on supposant que le numObjectives >= 1
vertex_t bestObjective(tsp_result_t result, unsigned int id,
                       struct state_t *s) {
  vertex_t dest = result.path[0];
  vertex_t next_dest =
      (stateNumObj(id, s) > 1) ? result.path[1] : stateStart(id, s);
  struct accessibles_t *acc = accessibleFrom(
      statePos(id, s), stateDir(id, s), statePos(!id, s), 0, stateMatrix(s));

  int i = 0;
  enum dir_t dest_dir;
  int dest_is_acc = 0;

  while (acc->v[i] != stateMatrix(s)->size1) {
    if (acc->v[i] == dest) {
      dest_is_acc = 1;
      dest_dir = acc->d[i];
      break;
    }
    i++;
  }

  if (statePos(!id, s) == dest && dest_is_acc) {
    if (distance_GameRules(
            (vertex_t[3]){statePos(id, s), next_dest, statePos(!id, s)},
            stateDir(id, s), stateMatrix(s)) == 1) {
      free(acc->v);
      free(acc->d);
      free(acc);
      return next_dest;
    } else {
      vertex_t *acc_1 = accessiblesInDirection(
          statePos(id, s), dest_dir, 3, stateMatrix(s));
      vertex_t to = UINT_MAX;
      int i = 0;
      while(acc_1[i] != stateMatrix(s)->size1) {
        if(acc_1[i] == statePos(!id, s)) break;
        to = acc_1[i];
        i++;
      }
      free(acc_1);
      if(to != UINT_MAX) { // we can go in the direction dest_dir without reaching the adversary
        free(acc->v);
        free(acc->d);
        free(acc);
        return to;
      }
      // here means that the player and adversary are adjacent 
      // we try to go in the two 30° directions of dest_dir :
      vertex_t *acc_2 = accessiblesInDirection(statePos(id,s),next_dir(dest_dir), 1, stateMatrix(s));
      if(acc_2[0] != stateMatrix(s)->size1) {
        to = acc_2[0];
        free(acc_2);
        free(acc->v);
        free(acc->d);
        free(acc);
        return to;
      }
      free(acc_2);
      vertex_t *acc_3 = accessiblesInDirection(
          statePos(id, s), prev_dir(dest_dir), 1, stateMatrix(s));

      if (acc_3[0] != stateMatrix(s)->size1) {
        to = acc_3[0];
        free(acc_3);
        free(acc->v);
        free(acc->d);
        free(acc);
        return to;
      }
      // here we cant go in the directions 30 ° of dest_dir
      // we try a nieghbor of the adversary
      vertex_t *n = neighbors(statePos(!id, s), stateMatrix(s));
      if(n[1] == stateMatrix(s)->size1) {free(n); n = neighbors(statePos(id, s), stateMatrix(s));} // if the adversary has only one neighbor , it has to be the player
      int j = 0;
      while(n[j] != stateMatrix(s)->size1) {
        if(n[j] != statePos(id, s) && n[j] != statePos(!id,s)){
          to = n[j];
          free(n);
          free(acc->v);
          free(acc->d);
          free(acc);
          return to;
        }
        j++;
      }
    }
    assert(0); // dead end , logically its impossible to get out of this if
               // statement
  }

  vertex_t st = statePos(id, s);

  if (!dest_is_acc) {
    free(acc->v);
    free(acc->d);
    free(acc);
    struct path_t path =
        shortestPath_GameRules((vertex_t[3]){st, dest, statePos(!id, s)},
                               stateDir(id, s), stateMatrix(s));
    assert(path.path && path.dirs && path.length);
    vertex_t to = path.path[1];
    free(path.path);
    free(path.dirs);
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
    size_t min = SIZE_MAX;
    int start = 0;
    for (int i = 0; accInDir[i] != stateMatrix(s)->size1; i++) {
      if (accInDir[i] == dest) {
        start = 1;
      }
      if (start) {
        size_t k = distance_GameRules(
            (vertex_t[3]){accInDir[i], next_dest, statePos(!id, s)}, dest_dir,
            stateMatrix(s));
        if (min >= k) {
          min = k;
          to = accInDir[i];
        }
      }
    }
    free(accInDir);
    free(acc->v);
    free(acc->d);
    free(acc);
    return to == UINT_MAX ? dest : to;
  }
}

vertex_t optimalVertex(unsigned int id, struct state_t *s) {

  vertex_t to;
  if (stateNumObj(id, s) == 0) { // go home
    struct path_t path = shortestPath_GameRules(
        (vertex_t[3]){statePos(id, s), stateStart(id, s), statePos(!id, s)},
        stateDir(id, s), stateMatrix(s));
    if (path.dirs != NULL) {
      free(path.dirs);
    }
    to = path.path[1];
    free(path.path);
  } else { // find best move to check maximu amount of objectives in one move ,
           // and get closer to Start
    tsp_result_t result = solve_tsp(stateObj(id, s), stateNumObj(id, s),
                                    stateMatrix(s), stateDir(id, s));
    printf("Optimal TSP path: ");
    for (int i = 0; result.path[i] != UINT_MAX; i++) {
      printf("%u ", result.path[i]);
    }
    printf("\nCost: %d\n", result.cost);
    to = bestObjective(result, id, s);
    free(result.path);
  }
  return to;
}
struct move_t play(const struct move_t previous_move) {
  freeData(newState(previous_move, s));

  vertex_t to = optimalVertex(id, s);

  struct move_t next_move = makeMove(id, to);

  freeData(newState(next_move, s));
  return next_move;
}

void finalize() { freeState(s); }
