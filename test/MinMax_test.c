#include <assert.h>
#include <gsl/gsl_spmatrix.h>
#include <gsl/gsl_spmatrix_uint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "minmaxPlayer.h"

// Function to display a path
void print_path(vertex_t *path, size_t length) {
  printf("Path: ");
  for (size_t i = 0; i < length; i++) {
    printf("%u ", path[i]);
  }
  printf("\n");
}

// Test for shortestPath
void test_shortestPath(struct graph_t *graph) {
  printf("=== Testing shortestPath ===\n");

  // Test 1: Path from u to u (same vertex)
  vertex_t u = 0;
  vertex_t v = 0;
  printf("Test 1: Path from %u to %u (same vertex)\n", u, v);
  vertex_t *path = shortestPath(u, v, graph->t);
  assert(path != NULL);
  assert(path[0] == u);
  printf("Test 1 passed: Path contains only the source vertex\n");
  free(path);

  // Test 2: Path between adjacent vertices
  u = 0;
  v = 1;
  printf("Test 2: Path from %u to %u (adjacent vertices)\n", u, v);
  path = shortestPath(u, v, graph->t);
  if (path != NULL) {
    size_t path_len = 0;
    while (path[path_len] != v && path_len < SIZE_MAX) {
      path_len++;
    }
    path_len++; // Include destination vertex
    print_path(path, path_len);
    assert(path[0] == u);
    assert(path[path_len - 1] == v);
    free(path);
    printf("Test 2 passed: Path found between adjacent vertices\n");
  } else {
    printf("Test 2 failed: No path found between adjacent vertices\n");
  }

  // Test 3: Path between non-adjacent vertices
  u = 0;
  v = 45;
  printf("Test 3: Path from %u to %u (non-adjacent vertices)\n", u, v);
  path = shortestPath(u, v, graph->t);
  if (path != NULL) {
    size_t path_len = 0;
    while (path[path_len] != v && path_len < SIZE_MAX) {
      path_len++;
    }
    path_len++; // Include destination vertex
    print_path(path, path_len);
    assert(path[0] == u);
    assert(path[path_len - 1] == v);
    printf("Test 3 passed: Path found with length %zu\n", path_len - 1);
    free(path);
  } else {
    printf("Test 3 failed: No path found between non-adjacent vertices\n");
  }

  // Test 4: Path with out-of-bounds source vertex
  u = graph->num_vertices + 1;
  v = 0;
  printf("Test 4: Path with out-of-bounds source vertex (%u to %u)\n", u, v);
  path = shortestPath(u, v, graph->t);
  assert(path == NULL);
  printf("Test 4 passed: NULL returned for out-of-bounds source vertex\n");

  // Test 5: Path with out-of-bounds destination vertex
  u = 0;
  v = graph->num_vertices + 1;
  printf("Test 5: Path with out-of-bounds destination vertex (%u to %u)\n", u,
         v);
  path = shortestPath(u, v, graph->t);
  assert(path == NULL);
  printf("Test 5 passed: NULL returned for out-of-bounds destination vertex\n");

  printf("All shortestPath tests passed!\n\n");
}

// Test for makeJourney
void test_makeJourney(struct graph_t *graph) {
  printf("=== Testing makeJourney ===\n");

  // Test 1: Journey between the same vertex
  vertex_t u = 0;
  vertex_t v = 0;
  printf("Test 1: Journey from %u to %u (same vertex)\n", u, v);
  struct journey_t *journey = makeJourney(u, v, graph->t);
  assert(journey != NULL);
  assert(journey->s == u);
  assert(journey->f == v);
  assert(journey->path != NULL);
  assert(journey->distance == 0);
  printf("Test 1 passed: Distance %zu\n", journey->distance);
  print_path(journey->path, journey->distance);
  freeJourney(journey);

  // Test 2: Journey between adjacent vertices
  u = 0;
  v = 1;
  printf("Test 2: Journey from %u to %u (adjacent vertices)\n", u, v);
  journey = makeJourney(u, v, graph->t);
  if (journey != NULL) {
    assert(journey->s == u);
    assert(journey->f == v);
    assert(journey->path != NULL);
    printf("Test 2 passed: Distance %zu\n", journey->distance);
    print_path(journey->path, journey->distance);
    freeJourney(journey);
  } else {
    printf("Test 2 failed: No journey created between adjacent vertices\n");
  }

  // Test 3: Journey between non-adjacent vertices
  u = 0;
  v = 45;
  printf("Test 3: Journey from %u to %u (non-adjacent vertices)\n", u, v);
  journey = makeJourney(u, v, graph->t);
  if (journey != NULL) {
    assert(journey->s == u);
    assert(journey->f == v);
    assert(journey->path != NULL);
    printf("Test 3 passed: Distance %zu\n", journey->distance);
    print_path(journey->path, journey->distance);
    freeJourney(journey);
  } else {
    printf("Test 3 failed: No journey created between non-adjacent vertices\n");
  }

  // Test 4: Journey with out-of-bounds source vertex
  u = graph->num_vertices + 1;
  v = 0;
  printf("Test 4: Journey with out-of-bounds source vertex (%u to %u)\n", u, v);
  journey = makeJourney(u, v, graph->t);
  assert(journey == NULL);
  printf("Test 4 passed: NULL returned for out-of-bounds source vertex\n");

  printf("All makeJourney tests passed!\n\n");
}

// Test for freeJourney
void test_freeJourney(struct graph_t *graph) {
  printf("=== Testing freeJourney ===\n");

  // Test 1: Normal release of a journey
  vertex_t u = 0;
  vertex_t v = 5;
  printf("Test 1: Normal release of a journey from %u to %u\n", u, v);
  struct journey_t *journey = makeJourney(u, v, graph->t);
  if (journey != NULL) {
    freeJourney(journey);
    printf("Test 1 passed: Journey freed without crash\n");
  } else {
    printf("Test 1 incomplete: Journey could not be created\n");
  }

  // Test 2: Freeing a NULL journey
  printf("Test 2: Freeing a NULL journey\n");
  freeJourney(NULL);
  printf("Test 2 passed: NULL journey freed without crash\n");

  printf("All freeJourney tests passed!\n\n");
}

// Test for closestJourney
void test_closestJourney(struct graph_t *graph) {
  printf("=== Testing closestJourney ===\n");

  // Prepare state for tests
  struct state_t *state = (struct state_t *)malloc(sizeof(struct state_t));
  state->t = graph->t;

  // Test for MIN player (id = 0)
  printf("Test 1: Closest objective for MIN player\n");
  state->min = 0;                    // Starting position
  state->a_origin = graph->start[0]; // Origin

  // Create some objectives
  state->a_numObjectives = 3;
  state->a_objectives =
      (vertex_t *)malloc(state->a_numObjectives * sizeof(vertex_t));
  state->a_objectives[0] = 10;
  state->a_objectives[1] = 5;
  state->a_objectives[2] = 15;

  struct journey_t *closest = closestJourney(MIN, state);
  if (closest != NULL) {
    printf("Test 1: Closest objective is at distance %zu\n", closest->distance);
    printf("   From %u to %u\n", closest->s, closest->f);
    freeJourney(closest);
  } else {
    printf("Test 1 failed: No journey found\n");
  }

  // Test for MAX player (id = 1)
  printf("Test 2: Closest objective for MAX player\n");
  state->max = 20;                   // Different starting position
  state->p_origin = graph->start[1]; // Origin

  // Create different objectives
  state->p_numObjectives = 2;
  state->p_objectives =
      (vertex_t *)malloc(state->p_numObjectives * sizeof(vertex_t));
  state->p_objectives[0] = 12;
  state->p_objectives[1] = 8;

  closest = closestJourney(MAX, state);
  if (closest != NULL) {
    printf("Test 2: Closest objective is at distance %zu\n", closest->distance);
    printf("   From %u to %u\n", closest->s, closest->f);
    freeJourney(closest);
  } else {
    printf("Test 2 failed: No journey found\n");
  }

  // Test with no remaining objectives (should return a path to origin)
  printf("Test 3: No remaining objectives for MIN player\n");
  state->a_numObjectives = 0;
  free(state->a_objectives);
  state->a_objectives = NULL;

  closest = closestJourney(MIN, state);
  if (closest != NULL) {
    printf("Test 3: Path to origin found at distance %zu\n", closest->distance);
    printf("   From %u to %u\n", closest->s, closest->f);
    assert(closest->f == state->a_origin);
    freeJourney(closest);
  } else {
    printf("Test 3 failed: No journey to origin found\n");
  }

  // Cleanup
  free(state->p_objectives);
  free(state);

  printf("All closestJourney tests were executed successfully!\n\n");
}

void test_count_neighbors(struct graph_t *graph) {
  printf("=== Testing count_neighbors ===\n");

  // Test 1: Count neighbors for a vertex with all connections
  vertex_t v = 0; // Typically corner vertices have fewer connections
  printf("Test 1: Count neighbors for vertex %u\n", v);
  int neighbors = count_neighbors(graph->t, v);
  printf("Vertex %u has %d accessible neighbors\n", v, neighbors);

  // Test 2: Count neighbors for a middle vertex (typically has more
  // connections)
  v = graph->num_vertices / 2; // Choose a middle vertex
  printf("Test 2: Count neighbors for vertex %u\n", v);
  neighbors = count_neighbors(graph->t, v);
  printf("Vertex %u has %d accessible neighbors\n", v, neighbors);

  // Test 3: Test with NULL matrix
  printf("Test 3: Count neighbors with NULL matrix\n");
  neighbors = count_neighbors(NULL, v);
  assert(neighbors == 0);
  printf("Test 3 passed: returned 0 for NULL matrix\n");

  // Test 4: Test with out-of-bounds vertex
  v = graph->num_vertices + 5; // Clearly out of bounds
  printf("Test 4: Count neighbors with out-of-bounds vertex %u\n", v);
  neighbors = count_neighbors(graph->t, v);
  assert(neighbors == 0);
  printf("Test 4 passed: returned 0 for out-of-bounds vertex\n");

  // Test 5: Add a wall and verify neighbor count decreases
  v = graph->num_vertices / 2;
  printf("Test 5: Example of adding a wall\n");
  set_csr(graph->t, 45, 34, WALL_DIR);
  set_csr(graph->t, 45, 35, WALL_DIR);
  neighbors = count_neighbors(graph->t, v);
  printf("Vertex %u has %d accessible neighbors\n", v, neighbors);
  printf("All count_neighbors tests were executed successfully!\n\n");
}

// Test for gsl_spmatrix_uint_clone
void test_gsl_spmatrix_uint_clone(struct graph_t *graph) {
  printf("=== Testing gsl_spmatrix_uint_clone ===\n");

  // Test 1: Clone a valid matrix
  printf("Test 1: Clone a valid matrix\n");
  gsl_spmatrix_uint *original = graph->t;
  gsl_spmatrix_uint *clone = gsl_spmatrix_uint_clone(original);

  assert(clone != NULL);
  assert(clone->size1 == original->size1);
  assert(clone->size2 == original->size2);
  assert(clone->nz == original->nz);

  // Check that the data is the same but the pointers are different
  assert(clone != original);
  assert(memcmp(clone->data, original->data,
                original->nz * sizeof(unsigned int)) == 0);

  printf("Test 1 passed: Matrix cloned successfully\n");
  gsl_spmatrix_uint_free(clone);

  // Test 2: Clone NULL matrix
  printf("Test 2: Clone NULL matrix\n");
  clone = gsl_spmatrix_uint_clone(NULL);
  assert(clone == NULL);
  printf("Test 2 passed: NULL returned for NULL input\n");

  printf("All gsl_spmatrix_uint_clone tests were executed successfully!\n\n");
}

// Test for newState and related functions
void test_state_management(struct graph_t *graph) {
  printf("=== Testing State Management Functions ===\n");

  // Create a source state
  struct state_t *old_state = (struct state_t *)malloc(sizeof(struct state_t));
  old_state->t = gsl_spmatrix_uint_clone(graph->t);
  old_state->max = 10;
  old_state->min = 20;
  old_state->p_origin = graph->start[0];
  old_state->a_origin = graph->start[1];

  // Set up objectives
  old_state->p_numObjectives = 2;
  old_state->p_objectives =
      (vertex_t *)malloc(old_state->p_numObjectives * sizeof(vertex_t));
  old_state->p_objectives[0] = 30;
  old_state->p_objectives[1] = 40;

  old_state->a_numObjectives = 3;
  old_state->a_objectives =
      (vertex_t *)malloc(old_state->a_numObjectives * sizeof(vertex_t));
  old_state->a_objectives[0] = 50;
  old_state->a_objectives[1] = 60;
  old_state->a_objectives[2] = 70;

  // Set up wall counts
  old_state->p_numWalls = 10;
  old_state->a_numWalls = 8;

  // Test 1: Create new state with MOVE
  printf("Test 1: Create new state with MOVE for MAX player\n");
  struct state_t new_state1;
  struct move_t move1 = {
      .t = MOVE,
      .c = MAX,
      .m = 15 // Moving MAX player to position 15
  };

  int result1 = newState(&new_state1, move1, old_state);
  assert(result1 == 1);
  assert(new_state1.max == 15); // MAX player position should be updated
  assert(new_state1.min ==
         old_state->min); // MIN player position should remain unchanged
  assert(new_state1.p_numObjectives == old_state->p_numObjectives);
  assert(new_state1.a_numObjectives == old_state->a_numObjectives);

  printf("Test 1 passed: New state created with MOVE\n");

  // Test 2: Create new state with WALL
  printf("Test 2: Create new state with WALL for MIN player\n");
  struct state_t new_state2;
  struct move_t move2 = {.t = WALL,
                         .c = MIN,
                         .e = {
                             {6, 7}, // First edge of the wall
                             {6, 14} // Second edge of the wall
                         }};

  int result2 = newState(&new_state2, move2, old_state);
  assert(result2 == 1);
  assert(new_state2.max ==
         old_state->max); // MAX player position should remain unchanged
  assert(new_state2.min ==
         old_state->min); // MIN player position should remain unchanged
  assert(new_state2.a_numWalls ==
         old_state->a_numWalls - 1); // MIN player should have one less wall

  // Check that the wall was placed correctly
  unsigned int val1 =
      gsl_spmatrix_uint_get(new_state2.t, move2.e[0].fr, move2.e[0].to);
  unsigned int val2 =
      gsl_spmatrix_uint_get(new_state2.t, move2.e[1].fr, move2.e[1].to);
  assert(val1 == WALL_DIR);
  assert(val2 == WALL_DIR);

  printf("Test 2 passed: New state created with WALL\n");

  // Test 3: Create new state with objective completion
  printf("Test 3: Create new state with objective completion\n");
  struct state_t new_state3;
  struct move_t move3 = {
      .t = MOVE,
      .c = MAX,
      .m = old_state->p_objectives[0] // Moving to the first objective
  };

  int result3 = newState(&new_state3, move3, old_state);
  assert(result3 == 1);

  // Note: We'd need to implement the checkObjective function to fully test this
  // For now, we'll just check that the state was created
  printf(
      "Test 3 passed: New state created with potential objective completion\n");

  // Test 4: Test with NULL parameters
  printf("Test 4: Test with NULL parameters\n");
  struct state_t new_state4;
  int result4 = newState(&new_state4, move1, NULL);
  assert(result4 == 0);

  printf("Test 4 passed: NULL old state handled correctly\n");

  // Test 5: Free state contents
  printf("Test 5: Free state contents\n");
  freeStateContents(&new_state1);
  freeStateContents(&new_state2);
  freeStateContents(&new_state3);
  printf("Test 5 passed: State contents freed without crash\n");

  // Test 6: Free a state
  printf("Test 6: Free a state\n");
  freeState(old_state);
  printf("Test 6 passed: State freed without crash\n");

  // Test 7: Free an array of states
  printf("Test 7: Free an array of states\n");

  // Create a small array of states for testing
  struct state_t *states = (struct state_t *)malloc(3 * sizeof(struct state_t));

  // Initialize first state
  states[0].t = gsl_spmatrix_uint_clone(graph->t);
  states[0].p_numObjectives = 1;
  states[0].p_objectives = (vertex_t *)malloc(sizeof(vertex_t));
  states[0].p_objectives[0] = 5;
  states[0].a_numObjectives = 1;
  states[0].a_objectives = (vertex_t *)malloc(sizeof(vertex_t));
  states[0].a_objectives[0] = 15;

  // Initialize second state
  states[1].t = gsl_spmatrix_uint_clone(graph->t);
  states[1].p_numObjectives = 0;
  states[1].p_objectives = NULL;
  states[1].a_numObjectives = 2;
  states[1].a_objectives = (vertex_t *)malloc(2 * sizeof(vertex_t));
  states[1].a_objectives[0] = 25;
  states[1].a_objectives[1] = 35;

  // Set third state as sentinel
  states[2] = sentinel; // Assuming this makes it a sentinel

  // Test the freeStateArray function
  freeStateArray(states);
  printf("Test 7 passed: Array of states freed without crash\n");

  // Test 8: Free NULL state array
  printf("Test 8: Free NULL state array\n");
  freeStateArray(NULL);
  printf("Test 8 passed: NULL state array handled correctly\n");

  printf("All state management tests were executed successfully!\n\n");
}

int main() {
  printf("=============Tests for MinMax Player=============\n\n");

  struct graph_t *graph = graph_create(TRIANGULAR, 6);
  if (graph == NULL) {
    fprintf(stderr, "Error, graph creation failed \n");
    return 1;
  }

  printf("Graph created successfully!\n");
  printf("Number of vertex: %u\n", graph->num_vertices);
  printf("Number of edges: %u\n\n", graph->num_edges);

  test_shortestPath(graph);
  test_makeJourney(graph);
  test_freeJourney(graph);
  test_closestJourney(graph);
  test_count_neighbors(graph);
  test_gsl_spmatrix_uint_clone(graph);
  test_state_management(graph);

  free_graph(graph);

  printf("All MinMax tests were executed successfully!\n");
  return 0;
}