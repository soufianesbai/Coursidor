
#ifndef STATE_H
#define STATE_H

#include "common.h"
#include "graph.h"

struct data_t;
struct state_t;

struct state_t *initState(struct graph_t *g);

// fonction qui permettent d'évoluer un état en utilisant une move
struct data_t *newState(struct move_t move, struct state_t *old);

void revertState(struct state_t *s, struct data_t *oldData);

// fonctions qui donnent les information sur l'état de jeux , pou le joueur 'id'
gsl_spmatrix_uint *stateMatrix(struct state_t *s);

vertex_t statePos(unsigned int id, struct state_t *s);

vertex_t *stateObj(unsigned int id, struct state_t *s);

vertex_t stateStart(unsigned int id, struct state_t *s);

unsigned int stateNumObj(unsigned int id, struct state_t *s);

unsigned int stateNumWalls(unsigned int id, struct state_t *s);

enum dir_t stateDir(unsigned int id, struct state_t *s);

// fonctions qui s'occupent de libérer les structures
void freeState(struct state_t *s);

void freeData(struct data_t *d);

#endif