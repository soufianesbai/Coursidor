#include "graph.h"
#include "player.h"
#include <string.h> 

struct player_t{
    enum player_color_t color;
    vertex_t position;
    unsigned int remaining_walls;
    unsigned int checked_objectives; //une fois on check un objective on le supprime dans vertex_t* dans la struct graphe pour pas le compter deux fois
};

struct player_t* players[NUM_PLAYERS];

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


    struct player_t* player = malloc(sizeof(player));
    player->color = (player_id == 0)? BLACK:WHITE;
    player->remaining_walls = // constante à chaque début de jeux àcompleter;
    player->checked_objectives = 0;
    player->position = graph->start[player_id];
    players[player_id] = player;
}



    /* Computes next move
 * PARAM:
 * - previous_move: the move from the previous player. If this is the
 *                  first move of the game, the move type is equal to NO_TYPE
 * RETURNS:
 * - the next move for the player.
 */

struct move_t optimal_choice();
vertex_t optimal_vertex();

struct move_t play(const struct move_t previous_move){

    struct move_t next_move;
    next_move.c = (previous_move.c == WHITE)? BLACK:WHITE;
    struct move_t op_choice = optimal_choice();


    // TODO: Implement the logic to compute the optimal move based on the previous move, the graph, and the player's information.
    if (op_choice.t == MOVE){
        vertex_t op_vertex = optimal_vertex();
        next_move.t = MOVE;
        next_move.m = op_vertex;
    }
    else{
        struct edge_t *e = optimal_edge(); 
        next_move.t = WALL;
        next_move.e[0]=e[0];
        next_move.e[1]=e[1];
    }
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
    for(int i=0; i<NUM_PLAYERS; i++){
        if(players[i]){
            free(players[i]);
        }
    }
}
