#include "state.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int spmatrix_uint_equal(const gsl_spmatrix_uint *m1,
                        const gsl_spmatrix_uint *m2) {
  // Check if pointers are the same
  if (m1 == m2)
    return 1;

  // Check if either matrix is NULL
  if (m1 == NULL || m2 == NULL)
    return 0;

  // Check dimensions
  if (m1->size1 != m2->size1 || m1->size2 != m2->size2)
    return 0;

  // Check number of non-zero elements
  if (m1->nz != m2->nz)
    return 0;

  if (m1->sptype != GSL_SPMATRIX_CSR || m2->sptype != GSL_SPMATRIX_CSR)
    return 0;

  // Check row pointers
  for (size_t i = 0; i <= m1->size1; i++) {
    if (m1->p[i] != m2->p[i])
      return 0;
  }

  // Check column indices and values
  for (size_t i = 0; i < m1->nz; i++) {
    if (m1->i[i] != m2->i[i] || m1->data[i] != m2->data[i])
      return 0;
  }

  return 1;
}

int arrays_equal(const unsigned int *arr1, const unsigned int *arr2,
                 size_t length) {
  // Check if pointers are the same
  if (arr1 == arr2)
    return 1;

  // Check if either array is NULL
  if (arr1 == NULL || arr2 == NULL)
    return 0;

  // Compare each element
  for (size_t i = 0; i < length; i++) {
    if (arr1[i] != arr2[i])
      return 0;
  }

  return 1;
}

// Helper function to check if two states are equal in key ways
int states_equal(struct state_t *s1, struct state_t *s2) {
  // Check player positions
  if (statePos(0, s1) != statePos(0, s2) || statePos(1, s1) != statePos(1, s2))
    return 0;

  // Check number of walls
  if (stateNumWalls(0, s1) != stateNumWalls(0, s2) ||
      stateNumWalls(1, s1) != stateNumWalls(1, s2))
    return 0;

  // Check number of objectives
  if (stateNumObj(0, s1) != stateNumObj(0, s2) ||
      stateNumObj(1, s1) != stateNumObj(1, s2))
    return 0;

  if (!arrays_equal(stateObj(0, s1), stateObj(0, s2), stateNumObj(0, s2)) ||
      !arrays_equal(stateObj(1, s1), stateObj(1, s2), stateNumObj(1, s2)))
    return 0;

  if (!spmatrix_uint_equal(stateMatrix(s1), stateMatrix(s2)))
    return 0;

  return 1;
}

// Helper to print state info for debugging
void print_state_info(struct state_t *s) {
  printf("Player 0 at: %u, Player 1 at: %u\n", statePos(0, s), statePos(1, s));
  printf("Player 0 walls: %u, Player 1 walls: %u\n", stateNumWalls(0, s),
         stateNumWalls(1, s));
  printf("Player 0 objectives: %u, Player 1 objectives: %u\n",
         stateNumObj(0, s), stateNumObj(1, s));
}

// Test 1: Initialize state from graph
void test_init_state() {
  printf("Running test_init_state...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 3);
  struct state_t *s = initState(g);

  // Verify state was initialized correctly
  assert(statePos(0, s) == g->start[0]);
  assert(statePos(1, s) == g->start[1]);

  assert(stateStart(0, s) == g->start[0]);
  assert(stateStart(1, s) == g->start[1]);

  assert(stateDir(0, s) == 0);
  assert(stateDir(1, s) == 0);

  assert(stateNumObj(0, s) == g->num_objectives);
  assert(stateNumObj(1, s) == g->num_objectives);

  for (unsigned int i = 0; i < g->num_objectives; i++)
    assert(stateObj(0, s)[i] == g->objectives[i] &&
           stateObj(1, s)[i] == g->objectives[i]);

  // Clean up
  freeState(s);
  free_graph(g);

  printf("test_init_state passed!\n\n");
}

// Test 2: Apply and revert move operations
void test_move_operations() {
  printf("Running test_move_operations...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 3);
  struct state_t *s = initState(g);

  // Create a move (player 0 moves to vertex 1)
  struct move_t move;
  move.c = 0;
  move.t = MOVE;
  move.m = 1; // Target vertex

  // Save original state
  vertex_t original_pos = statePos(0, s);

  // Apply move
  struct data_t *data = newState(move, s);

  // Verify move was applied
  assert(statePos(0, s) == 1);
  assert(statePos(0, s) != original_pos);

  // Revert move
  revertState(s, data);

  // Verify state was reverted correctly
  assert(statePos(0, s) == original_pos);

  // Clean up
  freeData(data);
  freeState(s);
  free_graph(g);

  printf("test_move_operations passed!\n\n");
}

// Test 3: Apply and revert wall operations
void test_wall_operations() {
  printf("Running test_wall_operations...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 3);
  struct state_t *s = initState(g);

  // Get initial wall count
  unsigned int initial_walls = stateNumWalls(0, s);

  // Create a wall move
  struct move_t move;
  move.c = BLACK; // Player 0
  move.t = WALL;
  move.e[0].fr = 1;
  move.e[0].to = 2;
  move.e[1].fr = 1;
  move.e[1].to = 2;

  // Apply move
  struct data_t *data = newState(move, s);

  // Verify wall was placed (wall count decreased)
  assert(stateNumWalls(0, s) == initial_walls - 1);

  // Revert move
  revertState(s, data);

  // Verify wall placement was reverted
  assert(stateNumWalls(0, s) == initial_walls);

  // Clean up
  freeData(data);
  freeState(s);
  free_graph(g);

  printf("test_wall_operations passed!\n\n");
}

// Test 4: Test objective capturing
void test_objectives() {
  printf("Running test_objectives...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 6);
  struct state_t *s = initState(g);

  // Get initial objective count
  unsigned int initial_objectives = stateNumObj(0, s);

  vertex_t obj = stateObj(0, s)[0];
  // Create a move to an objective
  struct move_t move;
  move.c = 0;
  move.t = MOVE;
  move.m = obj;

  // Apply move
  struct data_t *data = newState(move, s);

  // Verify player position
  assert(statePos(0, s) == obj);

  // Verify objective count decreased (indicating the objective was captured)
  // Note: This will only work if checkObjective function is properly
  // implemented
  if (stateNumObj(0, s) != (initial_objectives - 1)) {
    printf("Warning: Objective count didn't decrease. Ensure checkObjective "
           "function works correctly.\n");
  }

  assert(stateObj(0, s)[0] != obj);

  // Revert move
  revertState(s, data);

  // Verify objective count is restored
  assert(stateNumObj(0, s) == initial_objectives);

  assert(stateObj(0, s)[initial_objectives - 1] == obj);

  // Clean up
  freeData(data);

  freeData(newState(move, s));
  freeData(newState((struct move_t){.m = 43, .c = 0, .t = MOVE}, s));
  data = newState((struct move_t){.m = 24, .c = 0, .t = MOVE}, s);

  assert(statePos(0, s) == 24);
  assert(stateNumObj(0, s) == initial_objectives - 3);

  revertState(s, data);
  assert(statePos(0, s) == 43);
  assert(stateNumObj(0, s) == initial_objectives - 1);

  freeData(data);

  freeState(s);
  free_graph(g);

  printf("test_objectives completed\n\n");
}

// Test 5: Test multiple sequential moves
void test_sequential_moves() {
  printf("Running test_sequential_moves...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 3);
  struct state_t *s = initState(g);

  // Move 1: Player 0 moves to vertex 1
  struct move_t move1;
  move1.c = BLACK;
  move1.t = MOVE;
  move1.m = 1;

  // Move 2: Player 1 moves to vertex 7
  struct move_t move2;
  move2.c = WHITE;
  move2.t = MOVE;
  move2.m = 7;

  // Apply move 1
  struct data_t *data1 = newState(move1, s);

  // Verify
  assert(statePos(0, s) == 1);

  // Apply move 2
  struct data_t *data2 = newState(move2, s);

  // Verify
  assert(statePos(1, s) == 7);

  // Revert in reverse order
  revertState(s, data2);
  revertState(s, data1);

  // Verify state is back to initial
  assert(statePos(0, s) == g->start[0]);
  assert(statePos(1, s) == g->start[1]);

  // Clean up
  freeData(data1);
  freeData(data2);
  freeState(s);
  free_graph(g);

  printf("test_sequential_moves passed!\n\n");
}

// Test all accessor functions
void test_accessors() {
  printf("Running test_accessors...\n");

  struct graph_t *g = graph_create(TRIANGULAR, 3);
  struct state_t *s = initState(g);

  // Test each accessor
  assert(statePos(0, s) == g->start[0]);
  assert(statePos(1, s) == g->start[1]);

  assert(stateStart(0, s) == g->start[0]);
  assert(stateStart(1, s) == g->start[1]);

  assert(stateNumObj(0, s) == g->num_objectives);
  assert(stateNumObj(1, s) == g->num_objectives);

  // Test objectives - we need to check they were copied correctly
  vertex_t *objectives0 = stateObj(0, s);
  vertex_t *objectives1 = stateObj(1, s);

  for (unsigned int i = 0; i < g->num_objectives; i++) {
    assert(objectives0[i] == g->objectives[i]);
    assert(objectives1[i] == g->objectives[i]);
  }

  // Direction should be initialized to 0
  assert(stateDir(0, s) == 0);
  assert(stateDir(1, s) == 0);

  // Clean up
  freeState(s);
  free_graph(g);

  printf("test_accessors passed!\n\n");
}

int main() {
  printf("Starting state TAD tests...\n\n");

  // Run all tests
  test_init_state();
  test_move_operations();
  test_wall_operations();
  test_objectives();
  test_sequential_moves();
  test_accessors();

  printf("All tests completed successfully!\n");
  return 0;
}