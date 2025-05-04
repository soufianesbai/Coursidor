#include "common.h"
#include "player.h"
#include <dlfcn.h>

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

void printSubset(vertex_t *subset) {
  printf("{ ");
  for (int i = 0; subset[i]!=UINT_MAX; i++) {
    printf("%u ", subset[i]);
  }
  printf("}\n");
}
int main() {
  // Array of cities
  vertex_t cities[3] = {0,1,2};
  int n = 3;

  printf("All subsets of cities:\n");
  int num = 1 << n;
  
  for (int i = 0; i < num; i++) {
    vertex_t *subset = getSubset(i, n, cities);
    printf("Subset %d: ", i);
    printSubset(subset);
    printf("Mask: %d\n\n", getMask(subset, cities, n));
    free(subset);
  }

  return 0;
}












void initialize(unsigned int player_id, struct graph_t *graph);

struct move_t play(const struct move_t previous_move);

void finalize();
