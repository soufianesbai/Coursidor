#include "graph.h"
#include "move.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Functions des deux joueurs
void (*initialize1)(unsigned int player_id, struct graph_t *graph);
void (*initialize2)(unsigned int player_id, struct graph_t *graph);
struct move_t (*play1)(const struct move_t previous_move);
struct move_t (*play2)(const struct move_t previous_move);
void (*finalize1)();
void (*finalize2)();

void *client1;
void *client2;
// void *commmon;
// Function to load the libraries dynamically
void load_libraries(const char *lib_path1, const char *lib_path2) {

  // // library common
  // commmon = dlopen(common_lib_path, RTLD_NOW | RTLD_GLOBAL);
  // if (!commmon) {
  //   fprintf(stderr, "Error loading %s: %s\n", common_lib_path, dlerror());
  //   exit(1);
  // }

  // library client 1
  client1 = dlopen(lib_path1, RTLD_NOW);
  if (!client1) {
    fprintf(stderr, "Error loading %s: %s\n", lib_path1, dlerror());
    exit(1);
  }

  // library client 2
  client2 = dlopen(lib_path2, RTLD_NOW);
  if (!client2) {
    fprintf(stderr, "Error loading %s: %s\n", lib_path2, dlerror());
    exit(1);
  }

  // load les fonctions du 1er client
  initialize1 = dlsym(client1, "initialize");
  play1 = dlsym(client1, "play");
  finalize1 = dlsym(client1, "finalize");

  // load les fonctions du 2eme client
  initialize2 = dlsym(client2, "initialize");
  play2 = dlsym(client2, "play");
  finalize2 = dlsym(client2, "finalize");

  // Check for errors loading functions
  if (!initialize1 || !play1 || !finalize1) {
    fprintf(stderr, "Error loading functions from %s: %s\n", lib_path1,
            dlerror());
    exit(1);
  }

  if (!initialize2 || !play2 || !finalize2) {
    fprintf(stderr, "Error loading functions from %s: %s\n", lib_path2,
            dlerror());
    exit(1);
  }
}

void initialize_game(struct graph_t *graph) {
  initialize1(0, graph);
  initialize2(1, graph);
}

// Function to simulate the game
void game(int seed) {
  srand(seed);
  struct move_t move = {.c = NO_COLOR, .t = NO_TYPE};
  int winner = 0;
  int max = 10;
  int current = rand() % 2;
  printf("first player : %d\n", current + 1);
  printf("player 1 : %s%c%s\nplayer 2 : %s%c%s\n", "\033[0;32m", 'A', "\033[0m",
         "\033[0;31m", 'B', "\033[0m");
  while (max && !winner) {
    switch (current) {
    case 0:
      move = play1(move);
      break;
    case 1:
      move = play2(move);
      break;
    }
    // max--;
    if (move.t == NO_TYPE) {
      winner = 1;
      printf("Player %s a gagné\n",
             (move.c == BLACK) ? "\033[0;32mA\033[0m" : "\033[0;31mB\033[0m");
    }
    current = (current) ? 0 : 1;
  }
}

// Function to clean up the game
void finalize_game() {
  finalize1();
  finalize2();
}
struct graph_t *graph_create(enum graph_type_t type, unsigned int m);
void free_graph(struct graph_t *graph);
int main(int argc, char *argv[]) {
  int seed = 0;
  if (argc == 2)
    seed = atoi(argv[1]);

  char lib_path1[100]="client_random1.so";
  int done1=0;
  char lib_path2[100]="client_random2.so";
  int done2=0;  
  for(int i = 1; i < argc; i++) {
    if (strlen(argv[i]) > 10) {
      if (!done1) {strcpy(lib_path1, argv[i]);done1=1;}
      else if (!done2) {strcpy(lib_path2, argv[i]);done2=1;}
      else break;
    }
  }
  printf("lib_path1: %s\n", lib_path1);
  printf("lib_path2: %s\n", lib_path2);
  load_libraries(lib_path1,lib_path2);

  struct graph_t *graph = graph_create(0, 4);

  initialize_game(graph);

  game(seed);

  finalize_game();

  free_graph(graph);

  if (client1) {
    dlclose(client1);
    client1 = NULL;
  }
  if (client2) {
    dlclose(client2);
    client2 = NULL;
  }
  return 0;
}