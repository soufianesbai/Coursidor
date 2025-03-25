#include "graph.h"
#include "player.h"
#include <string.h> 
#define PLAYER_COLOR   "\033[0;31m"  
#define ADVERSARY_COLOR "\033[0;32m" 
#define RESET_COLOR     "\033[0m" 
struct player_t{
    enum player_color_t color;
    vertex_t position;
    unsigned int remaining_walls;
    unsigned int remaining_objectives; 
    vertex_t* objectives;
};

// Variables globales que je pense serons necesaires (on pourra ajouter 't' et 'adversary' dans le struct player apres, ca revient au meme)

// global variable holding the player created by 'initialize'
struct player_t* p;
//global variable holding the adjacency matrix of the board
gsl_spmatrix_uint* t;
// global variable holding the position of the adversary
vertex_t adversary;
// global variable holding the start position for the player
vertex_t start;
//These variables will be modified later by 'play'
//----------------------------------------------------------------

    
/* Access to player informations
 * RETURNS:
 * - the player name as an [a-zA-Z0-9 -_]* string
 */ 
char const* get_player_name(){
    return "Random";
}



/* Player initialization. Is called once before the start of the game.
 * PARAM:
 * - player_id:    the id of the player, between 0 and NUM_PLAYERS-1
 * - graph:        the graph on which the game is played
 * PRECOND:
 * - `id` is either 0 or 1
 * - `graph` contains an adjacency matrix for the graph of the board,
 *   and this matrix is the responsibility of the player, and in
 *   particular must be freed in `finalize`
 */

void initialize(unsigned int player_id, struct graph_t* graph){
    struct player_t* player = malloc(sizeof(*player));
    player->color = (player_id == 0)? BLACK:WHITE;
    player->position = graph->start[player_id];
    adversary = (player->color == WHITE)? BLACK:WHITE;
    start = graph->start[player_id];

    player->remaining_walls = 0;// constante à chaque début de jeux àcompleter;

    player->remaining_objectives = graph->num_objectives;
    player->objectives = malloc(graph->num_objectives * sizeof(vertex_t));
    memcpy(player->objectives, graph->objectives, graph->num_objectives * sizeof(vertex_t));

    p = player;

    t=gsl_spmatrix_uint_alloc(graph->num_vertices, graph->num_vertices);
    gsl_spmatrix_uint_memcpy(t, graph->t);
}

enum move_type_t optimalChoice(const struct move_t previous_move){
    // version simple : choisit 'MOVE' toujours
    return MOVE;
}
void update(const struct move_t previous_move){
    switch(previous_move.t){
        case WALL:
            gsl_spmatrix_uint_set(t,previous_move.e[0].fr,previous_move.e[0].to,NO_EDGE);
            gsl_spmatrix_uint_set(t,previous_move.e[0].to,previous_move.e[0].fr,NO_EDGE);
            gsl_spmatrix_uint_set(t,previous_move.e[1].fr,previous_move.e[1].to,NO_EDGE);
            gsl_spmatrix_uint_set(t,previous_move.e[1].to,previous_move.e[1].fr,NO_EDGE);
            break;
        case MOVE:
            if(previous_move.t != p->color)
                adversary = previous_move.m;
            break;
        default:
            break;
    }
}

vertex_t optimalVertex(const struct move_t previous_move){
    // version simple : renvoie un sommet accessible & vide
    vertex_t possibilities[t->size1];
    size_t count = 0;
    for(size_t i=0; i<(t->size1); i++){
        if(gsl_spmatrix_uint_get(t, p->position,i)!= NO_EDGE && i!= adversary){
            possibilities[count++]=(vertex_t)i;
        }
    }
    if(count){
        int i = rand() % count;
        return possibilities[i];
    }
    printf("\nno new position was found !\n");
    return p->position;
}
// fonction non utilisée dans la version simple
struct edge_t *optimalEdge(const struct move_t previous_move){
    return NULL;
};

// fonction that checks if the player achieved the goal and return 1. else it checks if he's on one of the objectives and deletes 
// it and then returns 0;
int checkObjective(){
    if(p->remaining_objectives==0 && p->position==start)
        return 1;

    for(size_t i=0; i<p->remaining_objectives; i++){
        if(p->objectives[i] == p->position){
            printf("\nPlayer %sB%s has reached objective %u\n",PLAYER_COLOR,RESET_COLOR, p->objectives[i]);
            for(size_t j = i; j<(p->remaining_objectives)-1;j++){
                p->objectives[j] = p->objectives[j+1];
            }
            p->remaining_objectives--;
            break;
        }
    }
    return 0;
}
/* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
*/
void visualize_graph();
struct move_t play(const struct move_t previous_move){
    update(previous_move);

    if(previous_move.t == NO_TYPE){
        printf("Initial graph : \n\n");
        visualize_graph();
        printf("\n");
    }
    struct move_t next_move;
    next_move.c = p->color;
    enum move_type_t op_choice = optimalChoice(previous_move);
    
    if (op_choice == MOVE){
        vertex_t op_vertex = optimalVertex(previous_move);
        next_move.t = MOVE;
        next_move.m = op_vertex;
        p->position = op_vertex;
        if(checkObjective())
            next_move.t = NO_TYPE;
    }
    else if (op_choice == WALL){
        struct edge_t *e = optimalEdge(previous_move); 
        next_move.t = WALL;
        next_move.e[0]=e[0];
        next_move.e[1]=e[1];
        p->remaining_walls--;
        update(next_move);
    }
    else{
        next_move.t = NO_TYPE;
    }
    visualize_graph();
    return next_move;
}


 /* Clean up the resources the player has been using. Is called once at
   the end of the game.
 * POSTCOND:
 * - every allocation done during the calls to `initialize` and `play`
 *   functions must have been freed
 */
void finalize()
{  
    free(p->objectives);
    gsl_spmatrix_uint_free(t);
    free(p);
}

#define PLAYER_COLOR   "\033[0;31m"  
#define ADVERSARY_COLOR "\033[0;32m" 
#define RESET_COLOR     "\033[0m"    

void visualize_graph() {
    printf("player %sB%s \nremaining objectives: %u, start %u, position %u\n",PLAYER_COLOR,RESET_COLOR,p->remaining_objectives,start,p->position);

    // Loop through all vertices
    for (size_t i = 0; i < t->size1; i++) {
        // Print the vertex number
        if (i == p->position) {
            // Print player vertex in green
            printf("%sB%ld%s", PLAYER_COLOR, i, RESET_COLOR);
        } else if (i == adversary) {
            // Print adversary vertex in red
            printf("%sA%ld%s", ADVERSARY_COLOR, i, RESET_COLOR);
        } else {
            // Print other vertices normally
            printf("V%ld", i);
        }

        // Print the edges for this vertex
        for (size_t j = 0; j < t->size2; j++) {
            if (gsl_spmatrix_uint_get(t, i, j) != 0) {
                printf(" -- ");
                if (j == p->position) {
                    // Print player vertex in green
                    printf("%sB%ld%s", PLAYER_COLOR, j, RESET_COLOR);
                } else if (j == adversary) {
                    // Print adversary vertex in red
                    printf("%sA%ld%s", ADVERSARY_COLOR, j, RESET_COLOR);
                } else {
                    printf("V%ld", j);
                }
            }
        }
        printf("\n");
    }
}