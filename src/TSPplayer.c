#include "common.h"
#include "player.h"
#include <dlfcn.h>
#include <stdlib.h>
#include <limits.h>

// global variable holding the player created by 'initialize'
unsigned int id;
struct state_t *s;

char const *get_player_name(){
  return "TSPplayer";
}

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

// gets the mask of the subset "subset" requires that "subset" has UINT_MAX at the end
// and that "objectives" is the list of objectives of size n
int getMask(vertex_t *subset,vertex_t *objectives, int n) {
  int mask = 0;
  for (int i = 0; i < n; i++) {
    int j =0;
    while(subset[j] != UINT_MAX) {
      if (subset[j] == objectives[i]) {
        mask |= (1 << i);
        break;
      }
      j++;
    }
  }
  return mask;
}

void printSubset(vertex_t *subset,int n) {
  printf("{ ");
  for (int i = 0; i<n && subset[i]!=UINT_MAX; i++) {
    printf("%u ", subset[i]);
  }
  printf("}\n");
}
// Define infinity value for dists
#define INF INT_MAX

typedef struct {
    vertex_t *path;     // Stores the path vertices
    int cost;           // Total cost of the path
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
tsp_result_t solve_tsp(vertex_t *objectives, int n, gsl_spmatrix_uint* t, size_t (*dist)(vertex_t, vertex_t, gsl_spmatrix_uint*)) {
    // Special case: if n <= 1, just return the single vertex
    if (n == 0) {
        tsp_result_t result;
        result.path = malloc(1 * sizeof(vertex_t));
        result.path[0] = UINT_MAX;  // Terminator
        result.cost = (statePos(id,s)==stateStart(id,s)) ? 0 : dist(statePos(id,s), stateStart(id,s), t);
        return result;
    }
    
    // Need 2^n entries in our DP table
    int num_subsets = 1 << n;
    
    // DP[mask][i] = minimum dist of path visiting all vertices in mask and ending at vertex i
    int **dp = malloc(num_subsets * sizeof(int*));
    int **parent = malloc(num_subsets * sizeof(int*));  // To reconstruct the path
    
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
      dp[1 << i][i] = dist(statePos(id,s), objectives[i], t);
    }
    // Fill the DP table
    for (int mask = 1; mask < num_subsets; mask++) {
        for (int curr = 0; curr < n; curr++) {
            // Skip if current vertex is not in the mask
            if (!(mask & (1 << curr))) continue;
            
            // Skip if only looking at one vertex (base case already handled)
            if (mask == (1 << curr)) continue;
            
            // Calculate best path to current vertex through all possible last vertices
            int mask_without_curr = mask & ~(1 << curr);
            for (int prev = 0; prev < n; prev++) {
                // Skip if prev is not in the mask or if prev is curr
                if (prev == curr || !(mask_without_curr & (1 << prev))) continue;
                
                int dis = dp[mask_without_curr][prev] + dist(objectives[prev], objectives[curr], t);
                if (dis < dp[mask][curr]) {
                    dp[mask][curr] = dis;
                    parent[mask][curr] = prev;
                }
            }
        }
    }
    
    // Find minimum cost to return to starting vertex
    int final_mask = num_subsets - 1;  // All vertices visited
    int min_cost = INF;
    int last_vertex = -1;
    
    for (int i = 0; i < n; i++) { 
        int dis = dp[final_mask][i] + dist(objectives[i], stateStart(id,s), t);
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
        if (next_vertex == -1) break;
        curr_mask &= ~(1 << curr_vertex);
        curr_vertex = next_vertex;
    }
        
    // Reverse the path to get the correct order
    for (int i = 0; i < path_idx; i++) {
        result.path[i] = temp_path[path_idx - 1 - i];
    }
    result.path[path_idx] = UINT_MAX;  // Terminator
    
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


void initialize(unsigned int player_id, struct graph_t *graph) {
  id = player_id;
  s = initState(graph);
  free_graph(graph);
}
struct move_t play(const struct move_t previous_move){
  freeData(newState(previous_move, s));
  struct move_t next_move;
  next_move.c = id;
  next_move.t = MOVE;
  tsp_result_t result = solve_tsp(stateObj(id,s), stateNumObj(id,s), stateMatrix(s), distance);
  printf("Optimal TSP path: ");
  for (int i = 0; result.path[i] != UINT_MAX; i++) {
    printf("%u ", result.path[i]);
  }
  vertex_t st = statePos(id,s);
  vertex_t dest = result.path[0] == UINT_MAX ? stateStart(id,s) : result.path[0];
  vertex_t *path = shortestPath(st, dest, stateMatrix(s));
  int i = 0;
  int bool = 1;
  while(path[i-1] != dest) {
    if (is_valid_move(path[i], id, s)) {
      next_move.m = path[i];
      bool = 1;
    }
    i++;
  }
  if (!bool) {
    if(path[1] == statePos(!id, s)) {
      vertex_t *n = neighbors(statePos(!id, s), stateMatrix(s));
      size_t l = 0;
      while (n[l] != stateMatrix(s)->size1) {
        if (n[l] != statePos(id, s)) {
          next_move.m = n[l];
          break;
        }
        l++;
      }
      free(n);
    } else {
      next_move.m = path[1];
    }
  }
  free(path);
  free(result.path);

  freeData(newState(next_move, s));
  return next_move;
}

void finalize() { freeState(s); }
// int main() {
//   struct graph_t *g = graph_create(TRIANGULAR, 6);
//   initialize(0,g);
//   printSubset(stateObj(id,s),stateNumObj(id,s));
//   tsp_result_t result = solve_tsp(stateObj(id,s), stateNumObj(id,s), stateMatrix(s), distance); 
//   printf("Optimal TSP path: ");
//   for (int i = 0; result.path[i] != UINT_MAX; i++) {
//     printf("%u ", result.path[i]);
//   }
//   printf("\nCost: %d\n", result.cost);
//   free(result.path);
//   finalize();
//   return 0;
// }













