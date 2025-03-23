#include <stdio.h>
#include <math.h>
#include "graph.h"

struct graph_t* graph_create(enum graph_type_t type, unsigned int m) {
    if ((type == HOLEY && (m < 6 || m % 3 != 0)) ||
        (type == CYCLIC && m < 3) ||
        (type == TRIANGULAR && m < 2)) {
        return NULL;
    }

    struct graph_t* graph = malloc(sizeof(struct graph_t));
    if (!graph) return NULL;

    graph->type = type;

    switch (type) {
        case TRIANGULAR:
            graph->num_vertices = 3 * pow(m, 2) - 3 * m + 1;
            graph->num_edges = 9 * pow(m, 2) - 15 * m + 6;
            break;

        case CYCLIC:
            graph->num_vertices = 12 * m - 8;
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
            for (size_t i = 0; i < m; i++) {
                size_t d = m * i + i - 1;
                d = (d > 0) ? d : 0;
                for (size_t j = 0; j < m + i - 1; j++) {
                    gsl_spmatrix_uint_set(graph->t, d + j, d + j + 1, E);
                    gsl_spmatrix_uint_set(graph->t, d + j + 1, d + j, opposite_dir(E));
                }
            }

            for (size_t i = m - 2; (int)i >= 0; i--) {
                size_t d = m * i + i - 1;
                d = (d > 0) ? d : 0;
                for (size_t j = 0; j < m + i - 1; j++) {
                    gsl_spmatrix_uint_set(graph->t, d + j, d + j + 1, E);
                    gsl_spmatrix_uint_set(graph->t, d + j + 1, d + j, opposite_dir(E));
                }
            }

            size_t d = 0, next_d = 0;
            for (size_t i = 0; i < m; i++) {
                d = i;
                for (size_t j = 0; j < m + i - 1; j++) {
                    next_d = d + m + j;
                    gsl_spmatrix_uint_set(graph->t, d, next_d, SW);
                    gsl_spmatrix_uint_set(graph->t, d, next_d, opposite_dir(SW));
                    d = next_d;
                }
            }

            size_t start = 2 * m;
            for (size_t k = 2; k < m; k++) {
                d = start;
                for (size_t j = 0; j < 2 * m - k; j++) {
                    next_d = d + m + 1;
                    gsl_spmatrix_uint_set(graph->t, d, next_d, SW);
                    gsl_spmatrix_uint_set(graph->t, d, next_d, opposite_dir(SW));
                    d = next_d;
                }
                start += m + k;
            }

            for (size_t i = m - 1; (int)i >= 0; i--) {
                d = i;
                for (size_t j = 0; j < m - 1 + (m - 1 - i); j++) {
                    next_d = d + m + 1 + j;
                    gsl_spmatrix_uint_set(graph->t, d, next_d, SE);
                    gsl_spmatrix_uint_set(graph->t, d, next_d, opposite_dir(SE));
                    d = next_d;
                }
            }

            start = m;
            for (size_t k = 2; k < m; k++) {
                d = start;
                for (size_t j = 0; j < 2 * m - k; j++) { // j < 2 * m - 2 - (k - 2) 7it ya lhmar lwstanya fiha 2 * m - 1 donc li moraha 2 * m - 2 whda okola iteration kan9sso bwahd
                    next_d = d + m + k + j;
                    gsl_spmatrix_uint_set(graph->t, d, next_d, SW);
                    gsl_spmatrix_uint_set(graph->t, d, next_d, opposite_dir(SW));
                    d = next_d;
                }
                start += m + (k - 1);
            }

            break;

        case CYCLIC:
            break;

        case HOLEY:
            break;

        default:
            graph->start[0] = 0;
            graph->start[1] = 3;
            graph->num_objectives = 2;
            graph->objectives = (vertex_t *)malloc(2*sizeof(vertex_t));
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

    return graph;
}

void free_graph(struct graph_t* graph) {
    if (graph) {
        if (graph->t) {
            gsl_spmatrix_uint_free(graph->t);
        }
        if(graph->objectives){
            free(graph->objectives);
        }
        free(graph);
    }
}
