#include "common.h"
#include "state.h"
#include <dlfcn.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

void initialize_game(struct graph_t *graph1, struct graph_t *graph2) {
  initialize1(0, graph1);
  initialize2(1, graph2);
}

// Function to clean up the game
void finalize_game() {
  finalize1();
  finalize2();
}

char *resultToString(int i) {
  if (i == VALID)
    return "VALID";
  if (i == WRONGID)
    return "WRONGID";
  if (i == INVALIDMOVE)
    return "INVALIDMOVE";
  if (i == INVALIDWALL)
    return "INVALIDWALL";
  if (i == WALLSRANOUT)
    return "WALLSRANOUT";
  return "NONE";
}

// Function to simulate the game
void game(int seed, int max, struct graph_t *g, struct state_t *state,
          int verbose) {
  srand(seed);
  int max_iterations = max;
  struct move_t move = {.c = NO_COLOR, .t = NO_TYPE};

  int winner = 0;
  int current = rand() % 2;

  printf("first player : %s%c%s\n", COLOR(current), LETTER(current),
         RESET_COLOR);

  printf("player 1 : %s%c%s\nplayer 2 : %s%c%s\n\n", COLOR(0), LETTER(0),
         RESET_COLOR, COLOR(1), LETTER(1), RESET_COLOR);

  if (verbose) {
    printf("Initial state:\n");
    visualize_graph(
        g, (unsigned int[2]){stateNumObj(0, state), stateNumObj(1, state)},
        (vertex_t[2]){statePos(0, state), statePos(1, state)});
    printf("\n------------------\n");
  }

  while (max) {
    switch (current) {
    case 0:
      move = play1(move);
      max--;
      break;
    case 1:
      move = play2(move);
      break;
    }

    int r = validAction(current, move, state);
    freeData(newState(move, state));
    if (verbose)
      visualize_graph(
          g, (unsigned int[2]){stateNumObj(0, state), stateNumObj(1, state)},
          (vertex_t[2]){statePos(0, state), statePos(1, state)});

    if (r != VALID) {
      winner = 1;
      printf("Player %s%c%s have won! (reason : Adversary foul - %s)\n",
             COLOR(!current), LETTER(!current), RESET_COLOR, resultToString(r));
      break;
    }

    if (stateNumObj(current, state) == 0 &&
        statePos(current, state) == stateStart(current, state)) {
      winner = 1;
      printf("Player %s%c%s have won! (reason : all objectives checked)\n",
             COLOR(current), LETTER(current), RESET_COLOR);
      break;
    }

    current = (current) ? 0 : 1;
  }

  if (!winner) {
    printf("\nmax (%d) iterations done !\n", max_iterations);
    printf("remaining objectives for player %s%c%s : %u\n", PLAYER1_COLOR,
           LETTER(0), RESET_COLOR, stateNumObj(0, state));
    printf("remaining objectives for player %s%c%s : %u\n", PLAYER2_COLOR,
           LETTER(1), RESET_COLOR, stateNumObj(1, state));
  }
}

int main(int argc, char *argv[]) {
  int seed = 7;
  unsigned int m = 6;
  enum graph_type_t type = TRIANGULAR; // Default graph type
  int opt;
  int max = 100;
  int verbose = 1;

  while ((opt = getopt(argc, argv, "m:t:s:M:v")) != -1) {
    switch (opt) {
    case 'm': // Graph size
      m = atoi(optarg);
      break;
    case 't':
      type = atoi(optarg);
      break;
    case 's': // Seed for RNG
      seed = atoi(optarg);
      break;
    case 'M': // Max moves
      max = atoi(optarg);
      break;
    case 'v':
      verbose = 1;
      break;
    default:
      fprintf(stderr,
              "Usage: %s [-m SIZE] [-t TYPE] [-s SEED] PLAYER1_SO PLAYER2_SO\n",
              argv[0]);
      exit(1);
    }
  }

  char lib1[100] = "xrandom_onlyMoves.so";
  char lib2[100] = "tspPlayer.so";

  // After parsing options, expect exactly two player libraries
  if (optind + 2 == argc) {
    // fprintf(stderr, "Error: Expected two player library paths after
    // options\n"); exit(1);
    strcpy(lib1, argv[optind]);
    strcpy(lib2, argv[optind + 1]);
  }
  srand(seed);

  printf("lib_path1: %s\n", lib1);
  printf("lib_path2: %s\n", lib2);
  load_libraries(lib1, lib2);

  struct graph_t *graph1 = graph_create(type, m);
  struct graph_t *graph2 = graph_create(type, m);
  struct graph_t *graph = graph_create(type, m);

  initialize_game(graph1, graph2);

  struct state_t *state = initState(graph);

  game(seed, max, graph, state, verbose);

  free_graph(graph);
  freeState(state);

  finalize_game();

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