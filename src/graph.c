#include "graph.h"
#include "common.h"
#include "move.h"
#include "player.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

// Clone a sparse unsigned integer matrix A.
// Returns a new matrix that is a copy of A or NULL if A is NULL or allocation
// fails.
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

// Check if a position p is valid within a hexagonal grid of size m.
// Returns 1 if valid, 0 otherwise.
int isValid(pos p, int m) {
  int limit_l = -p.r;
  int limit_r = (p.r < (m - 1)) ? (m - 1) : (m - 1) - (p.r - (m - 1));

  if (p.r < 0 || p.r > (2 * m - 2) || p.q < (-m + 1) || p.q > (m - 1) ||
      (p.q < limit_l) || (p.q > limit_r)) {
    return 0;
  }

  return 1;
}

// Convert a hex grid position p to a linear index (vertex_t).
vertex_t posToIndex(pos p, int m) {
  if (p.r <= m - 1)
    return (vertex_t)((m * p.r + ((p.r - 1) * p.r) / 2) + p.q + p.r);
  return (vertex_t)(m * m + (m * (m - 1)) / 2 + (p.r - m) * (3 * m - 2) -
                    ((p.r - m) * (p.r + m - 1)) / 2 + p.q + m - 1);
}

// Get the next position in a hex grid in row-major order.
// If p is invalid, it returns an error position (-m, -m).
pos nextPos(pos p, int m) {
  pos next;
  int limit_q;

  if (!isValid(p, m)) {
    assert(isValid(p, m));
    printf("Error: Invalid position (%d,%d)\n", p.r, p.q);
    next.r = -m;
    next.q = -m;
    return next;
  }

  if (p.r < m - 1) {
    limit_q = m - 1;
    if (p.q < limit_q) {
      next.q = p.q + 1;
      next.r = p.r;
    } else {
      next.r = p.r + 1;
      next.q = -(next.r);
    }
    return next;
  } else {
    limit_q = 2 * (m - 1) - p.r;
    if (p.q < limit_q) {
      next.q = p.q + 1;
      next.r = p.r;
    } else {
      next.r = p.r + 1;
      next.q = -m + 1;
    }
    return next;
  }
}

// Convert a linear index k back to a hex grid position by iterating nextPos.
pos indexToPos(vertex_t k, int m) {
  pos p = {0, 0};
  for (vertex_t i = 0; i < k; i++) {
    p = nextPos(p, m);
  }
  return p;
}

// unsigned int sum(int fr, int to) {
//   if (fr < to)
//     return 0;
//   unsigned int s = 0;
//   for (int i = fr; i <= to; i++) {
//     s += i;
//   }
//   return s;
// }

// int index(unsigned int value, unsigned int t[], int size) {
//   for (int i = 0; i < size; i++) {
//     if (value <= t[i]) {
//       if (i==0)
//         return i;
//       return i-1;
//     }
//   }
//   return size - 1;
// }

// pos point_to_pos(vertex_t v, int m) {
//   pos p;
//   unsigned int last = sum(m, 2 * m - 1);
//   if (v <= last) {
//     unsigned int values[m] = {0};
//     values[0] = m;
//     for (int i = 1; i < m; i++) {
//       values[i] = values[i - 1] + m + i;
//     }
//     int j = index(v, values, m);
//     p.r = j;
//     if (values[j] == v){
//       p.q = m-1;
//       return p;
//     }
//     else{
//       p.q = v - t[i] - m;
//       return p;
//     }
//   }
// }

// Returns an array of 6 neighboring hex positions around p (NW, NE, E, SE, SW,
// W).
pos *sommetVoisins(pos p) {
  pos *n = malloc(6 * sizeof(pos));

  n[0].r = p.r - 1; // NW
  n[0].q = p.q;

  n[1].r = p.r - 1; // NE
  n[1].q = p.q + 1;

  n[2].r = p.r; // E
  n[2].q = p.q + 1;

  n[3].r = p.r + 1; // SE
  n[3].q = p.q;

  n[4].r = p.r + 1; // SW
  n[4].q = p.q - 1;

  n[5].r = p.r; // W
  n[5].q = p.q - 1;

  return n;
}

void holey_graph(gsl_spmatrix_uint *t, unsigned int m) {

  for (unsigned int i = 0; i < m - 1; i++) {
    gsl_spmatrix_uint_set(t, i, i + 1, E);
    gsl_spmatrix_uint_set(t, i + 1, i, W);
    gsl_spmatrix_uint_set(t, i, i + m, SW);
    gsl_spmatrix_uint_set(t, i + m, i, NE);
    gsl_spmatrix_uint_set(t, i, i + m + 1, SE);
    gsl_spmatrix_uint_set(t, i + m + 1, i, NW);
  }
  gsl_spmatrix_uint_set(t, m - 1, 2 * m - 1, SW);
  gsl_spmatrix_uint_set(t, 2 * m - 1, m - 1, NE);
  gsl_spmatrix_uint_set(t, m - 1, 2 * m, SE);
  gsl_spmatrix_uint_set(t, 2 * m, m - 1, NW);
  printf("\n");
  unsigned int k = m;

  for (unsigned int i = 0; i < m; i++) {

    gsl_spmatrix_uint_set(t, i + k, k + i + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }

  k += m + 1;
  // noss trous luwl lfoqani
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - m - 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 1, NE);
      gsl_spmatrix_uint_set(t, k - m - 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 1, NW);
      gsl_spmatrix_uint_set(t, k - m, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m, NE);
    } else {
      gsl_spmatrix_uint_set(t, k - m - 3 - i + 2 * (m / 3 - 1 + i), k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 3 - i + 2 * (m / 3 - 1 + i), NE);
      gsl_spmatrix_uint_set(t, k - m - 3 - i + 2 * (m / 3 - 1 + i), k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 3 - i + 2 * (m / 3 - 1 + i), NW);
      gsl_spmatrix_uint_set(t, k - m - 2 - i + 2 * (m / 3 - 1 + i), k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 - i + 2 * (m / 3 - 1 + i), NE);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        int a = m / 3 - 3;
        gsl_spmatrix_uint_set(t, k + j - m + a, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - m + a, NW);
        gsl_spmatrix_uint_set(t, k + j - m + a + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - m + a + 1, NE);
        gsl_spmatrix_uint_set(t, k + j - m + a + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m + a + 1, NW);
        gsl_spmatrix_uint_set(t, k + j - m + a + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m + a + 2, NE);
      } else {
        gsl_spmatrix_uint_set(t, k - m - 5 + 2 * m / 3 + i, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k - m - 5 + 2 * m / 3 + i, NW);
        gsl_spmatrix_uint_set(t, k - m - 4 + 2 * m / 3 + i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - m - 4 + 2 * m / 3 + i, NE);
        gsl_spmatrix_uint_set(t, k - m - 4 + 2 * m / 3 + i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m - 4 + 2 * m / 3 + i, NW);
        gsl_spmatrix_uint_set(t, k - m - 3 + 2 * m / 3 + i, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m - 3 + 2 * m / 3 + i, NE);
      }
    }

    k += m / 3 - i;
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    int a = m / 3 + 4;
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - a, k, SE);
      gsl_spmatrix_uint_set(t, k, k - a, NW);
      gsl_spmatrix_uint_set(t, k - a + 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - a + 1, NE);
      gsl_spmatrix_uint_set(t, k - a + 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - a + 1, NW);
    } else {
      gsl_spmatrix_uint_set(t, k - a + i, k, SE);
      gsl_spmatrix_uint_set(t, k, k - a + i, NW);
      gsl_spmatrix_uint_set(t, k - a + i + 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - a + i + 1, NE);
      gsl_spmatrix_uint_set(t, k - a + i + 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - a + i + 1, NW);
    }
    k += 2;
  }
  // Noss trous luwl t7tani
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - (2 + i) * 3, NE);
      gsl_spmatrix_uint_set(t, k + j - (2 + i) * 3, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - (2 + i) * 3, NW);
      gsl_spmatrix_uint_set(t, k + j - (2 + i) * 3, k + j + 1, SE);
    }

    k += 3 + i;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 7 - 3 * i, NE);
      gsl_spmatrix_uint_set(t, k + j - 7 - 3 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 7 - 3 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 7 - 3 * i, k + j + 1, SE);
    }

    k += 3 + i;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 8 - 3 * i, NE); //- 8 - 2i
      gsl_spmatrix_uint_set(t, k + j - 8 - 3 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 8 - 3 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 8 - 3 * i, k + j + 1, SE);
    }
    k += 3 + i;
  }
  // Ligne li taht trous luwlani
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1); i++) {
    gsl_spmatrix_uint_set(t, k + i, k + i + 1, E);
    gsl_spmatrix_uint_set(t, k + i + 1, k + i, W);
  }

  for (unsigned int i = 0; i < m / 3; i++) {
    gsl_spmatrix_uint_set(t, k + i, k - m + i, NE);
    gsl_spmatrix_uint_set(t, k - m + i, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - m + i, NW);
    gsl_spmatrix_uint_set(t, k - m + i, k + i + 1, SE);
    int a = 2 * m / 3 - 1;
    gsl_spmatrix_uint_set(t, k + a + i, k - 2 * m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 + i, k + a + i, SW);
    gsl_spmatrix_uint_set(t, k + a + i + 1, k - 2 * m / 3 + i, NW);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 + i, k + a + i + 1, SE);
    int b = 4 * m / 3 - 2;
    gsl_spmatrix_uint_set(t, k + b + i, k - m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - m / 3 + i, k + b + i, SW);
    gsl_spmatrix_uint_set(t, k + b + i + 1, k - m / 3 + i, NW);
    gsl_spmatrix_uint_set(t, k - m / 3 + i, k + b + i + 1, SE);
  }

  k += m + 2 * (m / 3 - 1) + 1;
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1) + 1; i++) {
    int a = m + 2 * m / 3 - 1;
    gsl_spmatrix_uint_set(t, k + i, k + i + 1, E);
    gsl_spmatrix_uint_set(t, k + i + 1, k + i, W);
    gsl_spmatrix_uint_set(t, k + i, k - a + i, NE);
    gsl_spmatrix_uint_set(t, k - a + i, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - a + i, NW);
    gsl_spmatrix_uint_set(t, k - a + i, k + i + 1, SE);
  }

  k += m + 2 * (m / 3 - 1) + 2;
  // Hna f rass dyal les 2èmes trous
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 2 * m / 3, NE);
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 * m / 3, NW);
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3 + 1, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 * m / 3 + 1, NE);
    } else {
      gsl_spmatrix_uint_set(t, k - m - 3 + 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 3 + 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - m - 3 + 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - m - 2 + 2 * i, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 + 2 * i, NE);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j - 2 - m - m / 3, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 2 - m - m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 1 - m - m / 3, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 1 - m - m / 3, NE);
        gsl_spmatrix_uint_set(t, k + j - 1 - m - m / 3, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 1 - m - m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - m - m / 3, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m - m / 3, NE);
      } else {
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 3 - 2 * m / 3, NE);
        gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 3 - 2 * m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 2 - 2 * m / 3, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 2 - 2 * m / 3, NE);
      }
    }

    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j - 5 - 2 * m / 3 + 2 * i, k + j, SE);
      gsl_spmatrix_uint_set(t, k + j, k + j - 5 - 2 * m / 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 + 2 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 + 2 * i, NE);
      gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 + 2 * i, k + j + 1, SE);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 4 - 2 * m / 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3 + 2 * i, k + j + 1, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 3 - 2 * m / 3 + 2 * i, NE);
    }

    k += m / 3 - i;
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 4 + 2 * i, k, SE);
    gsl_spmatrix_uint_set(t, k, k - 2 * m / 3 - 4 + 2 * i, NW);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 3 + 2 * i, k, SW);
    gsl_spmatrix_uint_set(t, k, k - 2 * m / 3 - 3 + 2 * i, NE);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 3 + 2 * i, k + 1, SE);
    gsl_spmatrix_uint_set(t, k + 1, k - 2 * m / 3 - 3 + 2 * i, NW);
    k += 2;
  }
  // Hna exactement milieu dyal graphe k=46
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 8, NW);
      gsl_spmatrix_uint_set(t, k - 8, k, SE);
      gsl_spmatrix_uint_set(t, k - 7, k, SW);
      gsl_spmatrix_uint_set(t, k, k - 7, NE);
      gsl_spmatrix_uint_set(t, k - 7, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 7, NW);
    } else {
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k, SE);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3 - 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 3 - 2 * m / 3 - 2 * i, NW);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j, k + j - 8, NW);
        gsl_spmatrix_uint_set(t, k + j - 8, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j - 8, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 8, NE);
      } else {
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NE);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NW);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j, k + j - 9, NW);
        gsl_spmatrix_uint_set(t, k + j - 9, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 9, NE);
        gsl_spmatrix_uint_set(t, k + j - 9, k + j + 1, SW);
      } else {
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NE);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NW);
      }
    }
    k += m / 3 - i;

    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 10, NW);
      gsl_spmatrix_uint_set(t, k - 10, k, SW);
      gsl_spmatrix_uint_set(t, k - 10, k + 1, SW);
      gsl_spmatrix_uint_set(t, k, k - 10, NE);
      gsl_spmatrix_uint_set(t, k - 9, k + 1, SE);
      gsl_spmatrix_uint_set(t, k, k - 9, NW);
    } else {
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k + 1, SW);
      gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3 - 2 * i, NE);
    }
    k += 2;
  }
  // Ta7t trous tani
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1) + 1; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }

  gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3, NW);
  gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3, k, SE);
  gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3, k, SW);
  gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3, NE);
  gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3, k + 1, SE);
  gsl_spmatrix_uint_set(t, k + 1, k - 3 - 2 * m / 3, NW);

  for (unsigned int i = 0; i < m / 3; i++) {
    int j = m / 3;
    gsl_spmatrix_uint_set(t, k + i + j, k - 2 - 2 * m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 - 2 * m / 3 + i, k + j + i, SW);
    gsl_spmatrix_uint_set(t, k - 2 - 2 * m / 3 + i, k + j + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + j + i + 1, k - 2 - 2 * m / 3 + i, NW);
  }

  for (unsigned int i = 0; i < m / 3; i++) {
    int j = m - 1;
    gsl_spmatrix_uint_set(t, k + i + j, k - 2 - m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 - m / 3 + i, k + j + i, SW);
    gsl_spmatrix_uint_set(t, k - 2 - m / 3 + i, k + j + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + j + i, k - 2 - m / 3 + i, NW);
  }

  int j = m + 2 * m / 3 - 2;
  gsl_spmatrix_uint_set(t, k + j, k - 2, NE);
  gsl_spmatrix_uint_set(t, k - 2, k + j, SW);
  gsl_spmatrix_uint_set(t, k - 2, k + j + 1, SE);
  gsl_spmatrix_uint_set(t, k + j + 1, k - 2, NW);
  gsl_spmatrix_uint_set(t, k - 1, k + j + 1, SW);
  gsl_spmatrix_uint_set(t, k + j + 1, k - 1, NE);

  k += m + 2 * (m / 3 - 1) + 2;
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1); i++) {
    int j = m + 2 * m / 3;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    gsl_spmatrix_uint_set(t, k + i, k - j + i, NW);
    gsl_spmatrix_uint_set(t, k - j + i, k + i, SE);
    gsl_spmatrix_uint_set(t, k + i, k - j + i + 1, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 1, NW);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 2, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 2, k + i + 1, SW);
  }

  k += m + 2 * (m / 3 - 1) + 1;
  // Hna f rass dyal les 3èmes trous
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        int a = m + 2 * (m / 3 - 1) + 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      } else {
        int a = m - i + 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        int a = m + m / 3;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      } else {
        int a = m - i;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k - m + j - 1, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k - m + j - 1, NW);
        gsl_spmatrix_uint_set(t, k - m + j, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - m + j, NE);
        gsl_spmatrix_uint_set(t, k - m + j, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m + j, NW);
        gsl_spmatrix_uint_set(t, k - m + j + 1, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m + j + 1, NE);
      } else {
        int a = m - i - 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;
  }
  // milieu dyal 3éme trous
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 6, NW);
      gsl_spmatrix_uint_set(t, k - 6, k, SE);
      gsl_spmatrix_uint_set(t, k, k - 5, NE);
      gsl_spmatrix_uint_set(t, k - 5, k, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - 5, NW);
      gsl_spmatrix_uint_set(t, k - 5, k + 1, SE);
    }
    k += 2;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 6, NE);
      gsl_spmatrix_uint_set(t, k + j - 6, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 6, NW);
      gsl_spmatrix_uint_set(t, k + j - 6, k + j + 1, SE);
    }
    k += 3 + i;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 7, NE);
      gsl_spmatrix_uint_set(t, k - 7, k, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - 7, NW);
      gsl_spmatrix_uint_set(t, k - 7, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 6, NE);
      gsl_spmatrix_uint_set(t, k - 6, k + 1, SW);
    }
    k += 2;
  }

  int a = 4 + m / 3;
  gsl_spmatrix_uint_set(t, k, k - a, NW);
  gsl_spmatrix_uint_set(t, k - a, k, SE);
  gsl_spmatrix_uint_set(t, k, k - a + 1, NE);
  gsl_spmatrix_uint_set(t, k - a + 1, k, SW);
  gsl_spmatrix_uint_set(t, k + 1, k - a + 1, NW);
  gsl_spmatrix_uint_set(t, k - a + 1, k + 1, SE);

  int b = m / 3;
  a -= 2;

  for (unsigned int i = 0; i < m / 3; i++) {
    gsl_spmatrix_uint_set(t, k + b + i, k - a + i, NE);
    gsl_spmatrix_uint_set(t, k - a + i, k + b + i, SW);
    gsl_spmatrix_uint_set(t, k + b + i + 1, k - a + i, NW);
    gsl_spmatrix_uint_set(t, k - a + i, k + b + i + 1, SE);
  }

  a = m - 1;
  gsl_spmatrix_uint_set(t, k + a, k - 2, NE);
  gsl_spmatrix_uint_set(t, k - 2, k + a, SW);
  gsl_spmatrix_uint_set(t, k + a + 1, k - 1, NE);
  gsl_spmatrix_uint_set(t, k - 1, k + a + 1, SW);
  gsl_spmatrix_uint_set(t, k + 1 + a, k - 2, NW);
  gsl_spmatrix_uint_set(t, k - 2, k + a + 1, SE);

  for (unsigned int i = 0; i < m; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }
  k += m + 1;
  for (unsigned int i = 0; i < m - 1; i++) {
    int j = m + 1;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    gsl_spmatrix_uint_set(t, k + i, k - j + i, NW);
    gsl_spmatrix_uint_set(t, k - j + i, k + i, SE);
    gsl_spmatrix_uint_set(t, k + i, k - j + i + 1, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 1, NW);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 2, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 2, k + i + 1, SW);
  }
  k += m;
}

void holey_graph(gsl_spmatrix_uint *t, unsigned int m) {

  for (unsigned int i = 0; i < m - 1; i++) {
    gsl_spmatrix_uint_set(t, i, i + 1, E);
    gsl_spmatrix_uint_set(t, i + 1, i, W);
    gsl_spmatrix_uint_set(t, i, i + m, SW);
    gsl_spmatrix_uint_set(t, i + m, i, NE);
    gsl_spmatrix_uint_set(t, i, i + m + 1, SE);
    gsl_spmatrix_uint_set(t, i + m + 1, i, NW);
  }
  gsl_spmatrix_uint_set(t, m - 1, 2 * m - 1, SW);
  gsl_spmatrix_uint_set(t, 2 * m - 1, m - 1, NE);
  gsl_spmatrix_uint_set(t, m - 1, 2 * m, SE);
  gsl_spmatrix_uint_set(t, 2 * m, m - 1, NW);
  printf("\n");
  unsigned int k = m;

  for (unsigned int i = 0; i < m; i++) {

    gsl_spmatrix_uint_set(t, i + k, k + i + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }

  k += m + 1;
  // noss trous luwl lfoqani
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - m - 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 1, NE);
      gsl_spmatrix_uint_set(t, k - m - 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 1, NW);
      gsl_spmatrix_uint_set(t, k - m, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m, NE);
    } else {
      gsl_spmatrix_uint_set(t, k - m - 3 - i + 2 * (m / 3 - 1 + i), k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 3 - i + 2 * (m / 3 - 1 + i), NE);
      gsl_spmatrix_uint_set(t, k - m - 3 - i + 2 * (m / 3 - 1 + i), k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 3 - i + 2 * (m / 3 - 1 + i), NW);
      gsl_spmatrix_uint_set(t, k - m - 2 - i + 2 * (m / 3 - 1 + i), k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 - i + 2 * (m / 3 - 1 + i), NE);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        int a = m / 3 - 3;
        gsl_spmatrix_uint_set(t, k + j - m + a, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - m + a, NW);
        gsl_spmatrix_uint_set(t, k + j - m + a + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - m + a + 1, NE);
        gsl_spmatrix_uint_set(t, k + j - m + a + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m + a + 1, NW);
        gsl_spmatrix_uint_set(t, k + j - m + a + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m + a + 2, NE);
      } else {
        gsl_spmatrix_uint_set(t, k - m - 5 + 2 * m / 3 + i, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k - m - 5 + 2 * m / 3 + i, NW);
        gsl_spmatrix_uint_set(t, k - m - 4 + 2 * m / 3 + i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - m - 4 + 2 * m / 3 + i, NE);
        gsl_spmatrix_uint_set(t, k - m - 4 + 2 * m / 3 + i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m - 4 + 2 * m / 3 + i, NW);
        gsl_spmatrix_uint_set(t, k - m - 3 + 2 * m / 3 + i, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m - 3 + 2 * m / 3 + i, NE);
      }
    }

    k += m / 3 - i;
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    int a = m / 3 + 4;
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - a, k, SE);
      gsl_spmatrix_uint_set(t, k, k - a, NW);
      gsl_spmatrix_uint_set(t, k - a + 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - a + 1, NE);
      gsl_spmatrix_uint_set(t, k - a + 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - a + 1, NW);
    } else {
      gsl_spmatrix_uint_set(t, k - a + i, k, SE);
      gsl_spmatrix_uint_set(t, k, k - a + i, NW);
      gsl_spmatrix_uint_set(t, k - a + i + 1, k, SW);
      gsl_spmatrix_uint_set(t, k, k - a + i + 1, NE);
      gsl_spmatrix_uint_set(t, k - a + i + 1, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - a + i + 1, NW);
    }
    k += 2;
  }
  // Noss trous luwl t7tani
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - (2 + i) * 3, NE);
      gsl_spmatrix_uint_set(t, k + j - (2 + i) * 3, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - (2 + i) * 3, NW);
      gsl_spmatrix_uint_set(t, k + j - (2 + i) * 3, k + j + 1, SE);
    }

    k += 3 + i;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 7 - 3 * i, NE);
      gsl_spmatrix_uint_set(t, k + j - 7 - 3 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 7 - 3 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 7 - 3 * i, k + j + 1, SE);
    }

    k += 3 + i;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 8 - 3 * i, NE); //- 8 - 2i
      gsl_spmatrix_uint_set(t, k + j - 8 - 3 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 8 - 3 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 8 - 3 * i, k + j + 1, SE);
    }
    k += 3 + i;
  }
  // Ligne li taht trous luwlani
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1); i++) {
    gsl_spmatrix_uint_set(t, k + i, k + i + 1, E);
    gsl_spmatrix_uint_set(t, k + i + 1, k + i, W);
  }

  for (unsigned int i = 0; i < m / 3; i++) {
    gsl_spmatrix_uint_set(t, k + i, k - m + i, NE);
    gsl_spmatrix_uint_set(t, k - m + i, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - m + i, NW);
    gsl_spmatrix_uint_set(t, k - m + i, k + i + 1, SE);
    int a = 2 * m / 3 - 1;
    gsl_spmatrix_uint_set(t, k + a + i, k - 2 * m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 + i, k + a + i, SW);
    gsl_spmatrix_uint_set(t, k + a + i + 1, k - 2 * m / 3 + i, NW);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 + i, k + a + i + 1, SE);
    int b = 4 * m / 3 - 2;
    gsl_spmatrix_uint_set(t, k + b + i, k - m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - m / 3 + i, k + b + i, SW);
    gsl_spmatrix_uint_set(t, k + b + i + 1, k - m / 3 + i, NW);
    gsl_spmatrix_uint_set(t, k - m / 3 + i, k + b + i + 1, SE);
  }

  k += m + 2 * (m / 3 - 1) + 1;
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1) + 1; i++) {
    int a = m + 2 * m / 3 - 1;
    gsl_spmatrix_uint_set(t, k + i, k + i + 1, E);
    gsl_spmatrix_uint_set(t, k + i + 1, k + i, W);
    gsl_spmatrix_uint_set(t, k + i, k - a + i, NE);
    gsl_spmatrix_uint_set(t, k - a + i, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - a + i, NW);
    gsl_spmatrix_uint_set(t, k - a + i, k + i + 1, SE);
  }

  k += m + 2 * (m / 3 - 1) + 2;
  // Hna f rass dyal les 2èmes trous
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 2 * m / 3, NE);
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 * m / 3, NW);
      gsl_spmatrix_uint_set(t, k - m - 2 * m / 3 + 1, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 * m / 3 + 1, NE);
    } else {
      gsl_spmatrix_uint_set(t, k - m - 3 + 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k, k - m - 3 + 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - m - 3 + 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - m - 2 + 2 * i, k + 1, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - m - 2 + 2 * i, NE);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j - 2 - m - m / 3, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 2 - m - m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 1 - m - m / 3, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 1 - m - m / 3, NE);
        gsl_spmatrix_uint_set(t, k + j - 1 - m - m / 3, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 1 - m - m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - m - m / 3, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - m - m / 3, NE);
      } else {
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 3 - 2 * m / 3, NE);
        gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 3 - 2 * m / 3, NW);
        gsl_spmatrix_uint_set(t, k + j - 2 - 2 * m / 3, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k + j - 2 - 2 * m / 3, NE);
      }
    }

    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      gsl_spmatrix_uint_set(t, k + j - 5 - 2 * m / 3 + 2 * i, k + j, SE);
      gsl_spmatrix_uint_set(t, k + j, k + j - 5 - 2 * m / 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 + 2 * i, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 + 2 * i, NE);
      gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 + 2 * i, k + j + 1, SE);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 4 - 2 * m / 3 + 2 * i, NW);
      gsl_spmatrix_uint_set(t, k + j - 3 - 2 * m / 3 + 2 * i, k + j + 1, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 3 - 2 * m / 3 + 2 * i, NE);
    }

    k += m / 3 - i;
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 4 + 2 * i, k, SE);
    gsl_spmatrix_uint_set(t, k, k - 2 * m / 3 - 4 + 2 * i, NW);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 3 + 2 * i, k, SW);
    gsl_spmatrix_uint_set(t, k, k - 2 * m / 3 - 3 + 2 * i, NE);
    gsl_spmatrix_uint_set(t, k - 2 * m / 3 - 3 + 2 * i, k + 1, SE);
    gsl_spmatrix_uint_set(t, k + 1, k - 2 * m / 3 - 3 + 2 * i, NW);
    k += 2;
  }
  // Hna exactement milieu dyal graphe k=46
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 8, NW);
      gsl_spmatrix_uint_set(t, k - 8, k, SE);
      gsl_spmatrix_uint_set(t, k - 7, k, SW);
      gsl_spmatrix_uint_set(t, k, k - 7, NE);
      gsl_spmatrix_uint_set(t, k - 7, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 7, NW);
    } else {
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k, SE);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3 - 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 3 - 2 * m / 3 - 2 * i, NW);
    }
    k += 2;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j, k + j - 8, NW);
        gsl_spmatrix_uint_set(t, k + j - 8, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j - 8, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 8, NE);
      } else {
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NE);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NW);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, k + j, k + j + 1, E);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k + j, k + j - 9, NW);
        gsl_spmatrix_uint_set(t, k + j - 9, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k + j - 9, NE);
        gsl_spmatrix_uint_set(t, k + j - 9, k + j + 1, SW);
      } else {
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NE);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j - 4 - 2 * m / 3 - 2 * i, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j, k + j - 4 - 2 * m / 3 - 2 * i, NW);
      }
    }
    k += m / 3 - i;

    gsl_spmatrix_uint_set(t, k, k + 1, E);
    gsl_spmatrix_uint_set(t, k + 1, k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 10, NW);
      gsl_spmatrix_uint_set(t, k - 10, k, SW);
      gsl_spmatrix_uint_set(t, k - 10, k + 1, SW);
      gsl_spmatrix_uint_set(t, k, k - 10, NE);
      gsl_spmatrix_uint_set(t, k - 9, k + 1, SE);
      gsl_spmatrix_uint_set(t, k, k - 9, NW);
    } else {
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NE);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k, SW);
      gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3 - 2 * i, k + 1, SE);
      gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3 - 2 * i, NW);
      gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3 - 2 * i, k + 1, SW);
      gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3 - 2 * i, NE);
    }
    k += 2;
  }
  // Ta7t trous tani
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1) + 1; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }

  gsl_spmatrix_uint_set(t, k, k - 4 - 2 * m / 3, NW);
  gsl_spmatrix_uint_set(t, k - 4 - 2 * m / 3, k, SE);
  gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3, k, SW);
  gsl_spmatrix_uint_set(t, k, k - 3 - 2 * m / 3, NE);
  gsl_spmatrix_uint_set(t, k - 3 - 2 * m / 3, k + 1, SE);
  gsl_spmatrix_uint_set(t, k + 1, k - 3 - 2 * m / 3, NW);

  for (unsigned int i = 0; i < m / 3; i++) {
    int j = m / 3;
    gsl_spmatrix_uint_set(t, k + i + j, k - 2 - 2 * m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 - 2 * m / 3 + i, k + j + i, SW);
    gsl_spmatrix_uint_set(t, k - 2 - 2 * m / 3 + i, k + j + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + j + i + 1, k - 2 - 2 * m / 3 + i, NW);
  }

  for (unsigned int i = 0; i < m / 3; i++) {
    int j = m - 1;
    gsl_spmatrix_uint_set(t, k + i + j, k - 2 - m / 3 + i, NE);
    gsl_spmatrix_uint_set(t, k - 2 - m / 3 + i, k + j + i, SW);
    gsl_spmatrix_uint_set(t, k - 2 - m / 3 + i, k + j + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + j + i, k - 2 - m / 3 + i, NW);
  }

  int j = m + 2 * m / 3 - 2;
  gsl_spmatrix_uint_set(t, k + j, k - 2, NE);
  gsl_spmatrix_uint_set(t, k - 2, k + j, SW);
  gsl_spmatrix_uint_set(t, k - 2, k + j + 1, SE);
  gsl_spmatrix_uint_set(t, k + j + 1, k - 2, NW);
  gsl_spmatrix_uint_set(t, k - 1, k + j + 1, SW);
  gsl_spmatrix_uint_set(t, k + j + 1, k - 1, NE);

  k += m + 2 * (m / 3 - 1) + 2;
  for (unsigned int i = 0; i < m + 2 * (m / 3 - 1); i++) {
    int j = m + 2 * m / 3;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    gsl_spmatrix_uint_set(t, k + i, k - j + i, NW);
    gsl_spmatrix_uint_set(t, k - j + i, k + i, SE);
    gsl_spmatrix_uint_set(t, k + i, k - j + i + 1, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 1, NW);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 2, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 2, k + i + 1, SW);
  }

  k += m + 2 * (m / 3 - 1) + 1;
  // Hna f rass dyal les 3èmes trous
  for (unsigned int i = 0; i < m / 3 - 1; i++) {
    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        int a = m + 2 * (m / 3 - 1) + 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      } else {
        int a = m - i + 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        int a = m + m / 3;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      } else {
        int a = m - i;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;

    for (unsigned int j = 0; j < m / 3 - 1 - i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      if (i == 0) {
        gsl_spmatrix_uint_set(t, k - m + j - 1, k + j, SE);
        gsl_spmatrix_uint_set(t, k + j, k - m + j - 1, NW);
        gsl_spmatrix_uint_set(t, k - m + j, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - m + j, NE);
        gsl_spmatrix_uint_set(t, k - m + j, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m + j, NW);
        gsl_spmatrix_uint_set(t, k - m + j + 1, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - m + j + 1, NE);
      } else {
        int a = m - i - 1;
        gsl_spmatrix_uint_set(t, k + j, k - a + j, NW);
        gsl_spmatrix_uint_set(t, k - a + j, k + j, SE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j, SW);
        gsl_spmatrix_uint_set(t, k + j, k - a + j + 1, NE);
        gsl_spmatrix_uint_set(t, k - a + j + 1, k + j + 1, SE);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 1, NW);
        gsl_spmatrix_uint_set(t, k - a + j + 2, k + j + 1, SW);
        gsl_spmatrix_uint_set(t, k + j + 1, k - a + j + 2, NE);
      }
    }
    k += m / 3 - i;
  }
  // milieu dyal 3éme trous
  for (unsigned int i = 0; i < m / 3 - 2; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 6, NW);
      gsl_spmatrix_uint_set(t, k - 6, k, SE);
      gsl_spmatrix_uint_set(t, k, k - 5, NE);
      gsl_spmatrix_uint_set(t, k - 5, k, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - 5, NW);
      gsl_spmatrix_uint_set(t, k - 5, k + 1, SE);
    }
    k += 2;
    for (unsigned int j = 0; j < 2 + i; j++) {
      gsl_spmatrix_uint_set(t, j + k, j + k + 1, E);
      gsl_spmatrix_uint_set(t, j + k + 1, j + k, W);
      gsl_spmatrix_uint_set(t, k + j, k + j - 6, NE);
      gsl_spmatrix_uint_set(t, k + j - 6, k + j, SW);
      gsl_spmatrix_uint_set(t, k + j + 1, k + j - 6, NW);
      gsl_spmatrix_uint_set(t, k + j - 6, k + j + 1, SE);
    }
    k += 3 + i;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    if (i == 0) {
      gsl_spmatrix_uint_set(t, k, k - 7, NE);
      gsl_spmatrix_uint_set(t, k - 7, k, SW);
      gsl_spmatrix_uint_set(t, k + 1, k - 7, NW);
      gsl_spmatrix_uint_set(t, k - 7, k + 1, SE);
      gsl_spmatrix_uint_set(t, k + 1, k - 6, NE);
      gsl_spmatrix_uint_set(t, k - 6, k + 1, SW);
    }
    k += 2;
  }

  int a = 4 + m / 3;
  gsl_spmatrix_uint_set(t, k, k - a, NW);
  gsl_spmatrix_uint_set(t, k - a, k, SE);
  gsl_spmatrix_uint_set(t, k, k - a + 1, NE);
  gsl_spmatrix_uint_set(t, k - a + 1, k, SW);
  gsl_spmatrix_uint_set(t, k + 1, k - a + 1, NW);
  gsl_spmatrix_uint_set(t, k - a + 1, k + 1, SE);

  int b = m / 3;
  a -= 2;

  for (unsigned int i = 0; i < m / 3; i++) {
    gsl_spmatrix_uint_set(t, k + b + i, k - a + i, NE);
    gsl_spmatrix_uint_set(t, k - a + i, k + b + i, SW);
    gsl_spmatrix_uint_set(t, k + b + i + 1, k - a + i, NW);
    gsl_spmatrix_uint_set(t, k - a + i, k + b + i + 1, SE);
  }

  a = m - 1;
  gsl_spmatrix_uint_set(t, k + a, k - 2, NE);
  gsl_spmatrix_uint_set(t, k - 2, k + a, SW);
  gsl_spmatrix_uint_set(t, k + a + 1, k - 1, NE);
  gsl_spmatrix_uint_set(t, k - 1, k + a + 1, SW);
  gsl_spmatrix_uint_set(t, k + 1 + a, k - 2, NW);
  gsl_spmatrix_uint_set(t, k - 2, k + a + 1, SE);

  for (unsigned int i = 0; i < m; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }
  k += m + 1;
  for (unsigned int i = 0; i < m - 1; i++) {
    int j = m + 1;
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
    gsl_spmatrix_uint_set(t, k + i, k - j + i, NW);
    gsl_spmatrix_uint_set(t, k - j + i, k + i, SE);
    gsl_spmatrix_uint_set(t, k + i, k - j + i + 1, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i, SW);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 1, NW);
    gsl_spmatrix_uint_set(t, k - j + i + 1, k + i + 1, SE);
    gsl_spmatrix_uint_set(t, k + i + 1, k - j + i + 2, NE);
    gsl_spmatrix_uint_set(t, k - j + i + 2, k + i + 1, SW);
  }
  k += m;
}

// Builds a cyclic graph (likely a hexagonal lattice) by setting directional
// edges in matrix t.
void cyclic_graph(gsl_spmatrix_uint *t, unsigned int m) {
  int k = 0;
  for (unsigned int i = 0; i < m - 1; i++) {
    gsl_spmatrix_uint_set(t, i + k, i + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + 1, i + k, W);
  }

  k += m - 1;
  for (unsigned int j = 0; j < m - 1; j++) {
    gsl_spmatrix_uint_set(t, j + k, j + k + 1, SE);
    gsl_spmatrix_uint_set(t, j + k + 1, j + k, NW);
  }

  k += m - 1;
  for (unsigned int n = 0; n < m - 1; n++) {
    gsl_spmatrix_uint_set(t, n + k, n + k + 1, SW);
    gsl_spmatrix_uint_set(t, n + k + 1, n + k, NE);
  }

  k += m - 1;
  for (unsigned int o = 0; o < m - 1; o++) {
    gsl_spmatrix_uint_set(t, o + k, o + k + 1, W);
    gsl_spmatrix_uint_set(t, o + k + 1, o + k, E);
  }

  k += m - 1;
  for (unsigned int p = 0; p < m - 1; p++) {
    gsl_spmatrix_uint_set(t, p + k, p + k + 1, NW);
    gsl_spmatrix_uint_set(t, p + k + 1, p + k, SE);
  }

  k += m - 1;
  for (unsigned int q = 0; q < m - 2; q++) {
    gsl_spmatrix_uint_set(t, q + k, q + k + 1, NE);
    gsl_spmatrix_uint_set(t, q + k + 1, q + k, SW);
  }

  k += m - 1; // k=18 pour m=4
  gsl_spmatrix_uint_set(t, k - 1, 0, NE);
  gsl_spmatrix_uint_set(t, 0, k - 1, SW);

  gsl_spmatrix_uint_set(t, k - 1, k, E);
  gsl_spmatrix_uint_set(t, k, k - 1, W);

  // unsigned int n = 6*(m-2);
  int l = 0;
  for (unsigned int i = 0; i < m - 2; i++) {
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k + 1, E);
    gsl_spmatrix_uint_set(t, i + k + l + 1, i + k + l, W);
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k - 6 * (m - 1), NW);
    gsl_spmatrix_uint_set(t, i + l + k - 6 * (m - 1), i + l + k, SE);
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k - 6 * (m - 1) + 1, NE);
    gsl_spmatrix_uint_set(t, i + l + k - 6 * (m - 1) + 1, i + l + k, SW);
  }

  l += m - 2;
  for (unsigned int j = 0; j < m - 2; j++) {
    gsl_spmatrix_uint_set(t, j + l + k, j + l + k + 1, SE);
    gsl_spmatrix_uint_set(t, j + l + k + 1, j + l + k, NW);
    gsl_spmatrix_uint_set(t, j + l + k, j + l + k - 6 * (m - 1) + 1, NE);
    gsl_spmatrix_uint_set(t, j + l + k - 6 * (m - 1) + 1, j + l + k, SW);
    gsl_spmatrix_uint_set(t, j + l + k, j + l + k - 6 * (m - 1) + 2, E);
    gsl_spmatrix_uint_set(t, j + l + k - 6 * (m - 1) + 2, j + l + k, W);
  }

  l += m - 2;
  for (unsigned int i = 0; i < m - 2; i++) {
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k + 1, SW);
    gsl_spmatrix_uint_set(t, i + l + k + 1, i + l + k, NE);
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k - 6 * (m - 1) + 2, E);
    gsl_spmatrix_uint_set(t, i + l + k - 6 * (m - 1) + 2, i + l + k, W);
    gsl_spmatrix_uint_set(t, i + l + k, i + l + k - 6 * (m - 1) + 3, SE);
    gsl_spmatrix_uint_set(t, i + l + k - 6 * (m - 1) + 3, i + l + k, NW);
  }

  l += m - 2;
  for (unsigned int o = 0; o < m - 2; o++) {
    gsl_spmatrix_uint_set(t, o + l + k, o + l + k + 1, W);
    gsl_spmatrix_uint_set(t, o + l + k + 1, o + l + k, E);
    gsl_spmatrix_uint_set(t, o + l + k, o + l + k - 6 * (m - 1) + 3, SE);
    gsl_spmatrix_uint_set(t, o + l + k - 6 * (m - 1) + 3, o + l + k, NW);
    gsl_spmatrix_uint_set(t, o + l + k, o + l + k - 6 * (m - 1) + 4, SW);
    gsl_spmatrix_uint_set(t, o + l + k - 6 * (m - 1) + 4, o + l + k, NE);
  }

  l += m - 2;
  for (unsigned int p = 0; p < m - 2; p++) {
    gsl_spmatrix_uint_set(t, p + l + k, p + l + k + 1, NW);
    gsl_spmatrix_uint_set(t, p + l + k + 1, p + l + k, SE);
    gsl_spmatrix_uint_set(t, p + l + k, p + l + k - 6 * (m - 1) + 4, NE);
    gsl_spmatrix_uint_set(t, p + l + k - 6 * (m - 1) + 4, p + l + k, SW);
    gsl_spmatrix_uint_set(t, p + l + k, p + l + k - 6 * (m - 1) + 5, W);
    gsl_spmatrix_uint_set(t, p + l + k - 6 * (m - 1) + 5, p + l + k, E);
  }

  l += m - 2;
  for (unsigned int q = 0; q < m - 3; q++) {
    gsl_spmatrix_uint_set(t, q + l + k, q + l + k + 1, NE);
    gsl_spmatrix_uint_set(t, q + l + k + 1, q + l + k, SW);
    gsl_spmatrix_uint_set(t, q + l + k, q + l + k - 6 * (m - 1) + 5, W);
    gsl_spmatrix_uint_set(t, q + l + k - 6 * (m - 1) + 5, q + l + k, E);
    gsl_spmatrix_uint_set(t, q + l + k, q + l + k - 6 * (m - 1) + 6, NW);
    gsl_spmatrix_uint_set(t, q + l + k - 6 * (m - 1) + 6, q + l + k, SE);
  }
  gsl_spmatrix_uint_set(t, 12 * m - 19, k, NE);
  gsl_spmatrix_uint_set(t, k, 12 * m - 19, SW);

  gsl_spmatrix_uint_set(t, 12 * m - 19, k, NE);
  gsl_spmatrix_uint_set(t, k, 12 * m - 19, SW);

  gsl_spmatrix_uint_set(t, 12 * m - 19, 12 * m - 19 - 6 * (m - 1) + 5, W);
  gsl_spmatrix_uint_set(t, 12 * m - 19 - 6 * (m - 1) + 5, 12 * m - 19, E);
  gsl_spmatrix_uint_set(t, 12 * m - 19, 12 * m - 19 - 6 * (m - 1) + 6, NE);
  gsl_spmatrix_uint_set(t, 12 * m - 19 - 6 * (m - 1) + 6, 12 * m - 19, SW);

  gsl_spmatrix_uint_set(t, k + m - 2, k + m - 2 - 6 * (m - 1), NW);
  gsl_spmatrix_uint_set(t, k + m - 2 - 6 * (m - 1), k + m - 2, SE);

  gsl_spmatrix_uint_set(t, k + 2 * (m - 2), k + 2 * (m - 2) - 6 * (m - 1) + 1,
                        NE);
  gsl_spmatrix_uint_set(t, k + 2 * (m - 2) - 6 * (m - 1) + 1, k + 2 * (m - 2),
                        SW);

  gsl_spmatrix_uint_set(t, k + 3 * (m - 2), k + 3 * (m - 2) - 6 * (m - 1) + 2,
                        E);
  gsl_spmatrix_uint_set(t, k + 3 * (m - 2) - 6 * (m - 1) + 2, k + 3 * (m - 2),
                        W);
  gsl_spmatrix_uint_set(t, k + 3 * (m - 2), k + 3 * (m - 2) - 6 * (m - 1) + 3,
                        SE);
  gsl_spmatrix_uint_set(t, k + 3 * (m - 2) - 6 * (m - 1) + 3, k + 3 * (m - 2),
                        NW);

  gsl_spmatrix_uint_set(t, k + 4 * (m - 2), k + 4 * (m - 2) - 6 * (m - 1) + 3,
                        SE);
  gsl_spmatrix_uint_set(t, k + 4 * (m - 2) - 6 * (m - 1) + 3, k + 4 * (m - 2),
                        NW);

  gsl_spmatrix_uint_set(t, k + 5 * (m - 2), k + 5 * (m - 2) - 6 * (m - 1) + 4,
                        SW);
  gsl_spmatrix_uint_set(t, k + 5 * (m - 2) - 6 * (m - 1) + 4, k + 5 * (m - 2),
                        NE);

  gsl_spmatrix_uint_set(t, k, 12 * m - 19, SW);
}

// Returns an array of vertex_t representing the objective nodes in the graph
// based on m.
vertex_t *objectivesT(int m) {
  if (m == 2) {
    vertex_t *objectives = malloc(2 * sizeof(vertex_t));
    objectives[0] = 0;                                  // first vertex
    objectives[1] = posToIndex((pos){0, 2 * m - 2}, m); // last vertex
    return objectives;
  } else {
    vertex_t *obj = NULL;
    if (m == 6) {
      vertex_t *obj = malloc(8 * sizeof(vertex_t));
      obj[0] = 53;
      obj[1] = 37;
      obj[2] = 33;
      obj[3] = 24;
      obj[4] = 57;
      obj[5] = 66;
      obj[6] = 18;
      obj[7] = 72;
      return obj;
    } else {
      // this part calculates the coordinates of the objectives
      int offset = m / 2;
      pos objectives[4] = {
          {1, 0}, {m - 2, 0}, {-m + 2, 2 * m - 2}, {-1, 2 * m - 2}};
      objectives[0].q -= offset;
      objectives[0].r += offset;
      objectives[1].r += offset;
      objectives[2].r -= offset;
      objectives[3].q += offset;
      objectives[3].r -= offset;
      // this part converts the coordinates to vertex_t
      vertex_t *obj = malloc(4 * sizeof(vertex_t));
      for (int i = 0; i < 4; i++)
        obj[i] = posToIndex(objectives[i], m);
      return obj;
    }
    return obj;
  }
}

// Creates a graph of the specified type and size parameter m
struct graph_t *graph_create(enum graph_type_t type, unsigned int m) {
  if ((type == HOLEY && (m < 6 || m % 3 != 0)) || (type == CYCLIC && m < 3) ||
      (type == TRIANGULAR && m < 2)) {
    return NULL;
  }

  struct graph_t *graph = malloc(sizeof(struct graph_t));
  if (!graph)
    return NULL;

  graph->type = type;

  switch (type) {
  case TRIANGULAR:
    graph->num_vertices = 3 * pow(m, 2) - 3 * m + 1;
    graph->num_edges = 9 * pow(m, 2) - 15 * m + 6;
    break;

  case CYCLIC:
    graph->num_vertices = 12 * m - 18;
    graph->num_edges = 24 * m - 36;
    break;

  case HOLEY:
    graph->num_vertices = 2 * m * m / 3 + 18 * m - 48;
    graph->num_edges = 2 * m * m + 34 * m - 78;
    break;

  default:
    graph->num_vertices = 4;
    graph->num_edges = 4;
  }

  graph->t = gsl_spmatrix_uint_alloc(graph->num_vertices, graph->num_vertices);
  if (!graph->t) {
    free(graph);
    return NULL;
  }

  switch (type) {
  case TRIANGULAR:
    graph->start[0] = posToIndex((pos){-m + 1, m - 1}, m);
    graph->start[1] = posToIndex((pos){m - 1, m - 1}, m);
    graph->num_objectives = (m == 2) ? 2 : (m == 6) ? 8 : 4;
    pos current = {0, 0};
    graph->objectives = objectivesT(m);
    for (vertex_t i = 0; i < graph->num_vertices; i++) {
      pos *n = sommetVoisins(current);
      int j = 0;
      // printf("i:%u pos: (%d , %d) -------------\n", i,current.q, current.r);
      while (j < 6) {
        if (isValid(n[j], m)) {
          vertex_t neighbor = posToIndex(n[j], m);
          // printf(" (%d , %d) ---> %u |", n[j].q, n[j].r, neighbor);
          gsl_spmatrix_uint_set(graph->t, i, neighbor, j + 1);
        }
        j++;
      }
      // printf("\n");
      free(n);
      current = nextPos(current, m);
    }
    break;

  case CYCLIC:
    cyclic_graph(graph->t, m);
    graph->objectives = NULL;
    break;

  case HOLEY:
    holey_graph(graph->t, m);
    graph->objectives = NULL;
    break;

  default:
    graph->start[0] = 0;
    graph->start[1] = 3;
    graph->num_objectives = 2;
    graph->objectives = (vertex_t *)malloc(2 * sizeof(vertex_t));
    graph->objectives[0] = 1;
    graph->objectives[1] = 2;
    gsl_spmatrix_uint_set(graph->t, 0, 1, 3); // t[0][1] = 3
    gsl_spmatrix_uint_set(graph->t, 0, 2, 4); // t[0][2] = 4
    gsl_spmatrix_uint_set(graph->t, 1, 0, 6); // t[1][0] = 6
    gsl_spmatrix_uint_set(graph->t, 1, 3, 4); // t[1][3] = 4
    gsl_spmatrix_uint_set(graph->t, 2, 0, 1); // t[2][0] = 1
    gsl_spmatrix_uint_set(graph->t, 2, 3, 3); // t[2][3] = 3
    gsl_spmatrix_uint_set(graph->t, 3, 1, 1); // t[3][1] = 1
    gsl_spmatrix_uint_set(graph->t, 3, 2, 6); // t[3][2] = 6
  }
  gsl_spmatrix_uint *c = gsl_spmatrix_uint_compress(graph->t, GSL_SPMATRIX_CSR);
  gsl_spmatrix_uint_free(graph->t);
  graph->t = c;
  return graph;
}

// Frees all memory associated with the graph
void free_graph(struct graph_t *graph) {
  if (graph) {
    if (graph->t) {
      gsl_spmatrix_uint_free(graph->t);
      graph->t = NULL;
    }
    if (graph->objectives) {
      free(graph->objectives);
    }
    free(graph);
  }
}

// Checks if a vertex is one of the objectives
int isObjectuve(vertex_t v, vertex_t *objectives, unsigned int num_objectives) {
  for (unsigned int i = 0; i < num_objectives; i++) {
    if (v == objectives[i])
      return 1;
  }
  return 0;
}

// Visualizes the graph and highlights players and objectives
void visualize_graph(struct graph_t *g, unsigned int obj[2],
                     vertex_t *players) {
  int m;
  if (g->type == TRIANGULAR)
    m = -1 * (g->num_edges - 3 * g->num_vertices - 3) / 6;
  else
    m = -1;

  printf("\nplayer %s%c%s \nremaining objectives: %u, start %u, position %u\n",
         COLOR(0), LETTER(0), RESET_COLOR, obj[0], g->start[0], players[0]);
  printf("player %s%c%s \nremaining objectives: %u, start %u, position %u\n",
         COLOR(1), LETTER(1), RESET_COLOR, obj[1], g->start[1], players[1]);

  if (m == -1) {
    printf("This graph type visualizer not implemented yet\n");
    return;
  }

  gsl_spmatrix_uint *normal_t = csrToNormal(g->t);

  int max_width = 1;
  for (unsigned int i = 0; i < g->num_vertices; i++) {
    int width = 1;
    unsigned int temp = i;
    while (temp >= 10) {
      temp /= 10;
      width++;
    }
    if (width > max_width) {
      max_width = width;
    }
  }

  char format[20];
  sprintf(format, "%%%dd", max_width);

  pos current = {0, 0};
  int prev_row = -1;

  int cell_width = max_width + 4;

  for (unsigned int i = 0; i < g->num_vertices; i++) {
    if (current.r != prev_row) {
      if (prev_row != -1) {
        printf("\n\n");
      }

      int space;
      if (current.r <= m - 1) {
        space = (m - 1 - current.r) * (cell_width / 2);
      } else {
        space = (current.r - m + 1) * (cell_width / 2);
      }

      for (int s = 0; s < space; s++) {
        printf(" ");
      }

      prev_row = current.r;
    }

    if (i == players[0]) {
      printf(" %s%c%s", COLOR(0), LETTER(0), RESET_COLOR);
      for (int s = 0; s < max_width - 1; s++) {
        printf(" ");
      }
    } else if (i == players[1]) {
      printf(" %s%c%s", COLOR(1), LETTER(1), RESET_COLOR);
      for (int s = 0; s < max_width - 1; s++) {
        printf(" ");
      }
    } else if (isObjectuve(i, g->objectives, g->num_objectives)) {
      printf(" %sO%s ", COLOR(2), RESET_COLOR);
      for (int s = 0; s < max_width - 1; s++) {
        printf(" ");
      }
    } else {
      printf(" ");
      printf(format, i);
      printf(" ");
    }

    pos next = nextPos(current, m);
    if (next.r == current.r) {
      vertex_t next_vertex = posToIndex(next, m);
      if (i < g->num_vertices - 1 &&
          gsl_spmatrix_uint_get(normal_t, i, next_vertex) == WALL_DIR) {
        printf(" %s|%s ", COLOR(3), RESET_COLOR);
      } else if (i < g->num_vertices - 1 &&
                 gsl_spmatrix_uint_get(normal_t, i, next_vertex) != NO_EDGE) {
        printf(" -- ");
      } else {
        printf("    ");
      }
    } else {
      printf("    ");
    }

    current = next;
  }

  printf("\n");
  gsl_spmatrix_uint_free(normal_t);
}
