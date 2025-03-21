#include "graph.h"
#include "player.h"
#include <string.h> 

struct player_t{
    char const* name;
    enum player_color_t color;
    vertex_t position;
    unsigned int remaining_walls;
    unsigned int checked_objectives; //une fois on check un objective on le supprime dans vertex_t* dans la struct graphe pour pas le compter deux fois
}

struct player_t* players[NUM_PLAYERS];

char const* get_player_name(){
    /* Access to player informations
 * RETURNS:
 * - the player name as an [a-zA-Z0-9 -_]* string
 */
}




void initialize(unsigned int player_id, struct graph_t* graph){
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

    struct player_t* player = malloc(sizeof(player));
    player->name = get_player_name();
    player->color = (player_id == 0)? BLACK:WHITE;
    player->remaining_walls = graph.;
    player->checked_objectives = 0;
    player->position = graph->start[player_id];
    // players[player_id] = player;
}


// struct move_t play(const struct move_t previous_move);
// {
//     if (previous_move.t == 2)
//     {
//         struct move_t optimal = optimal_position(previous_move , pt2) (pt1 est le point quotidien , pt2 est le point d'arrivée)
//         return optimal;
//         to implement
//     }
//     modifier la matrice d'adjacence en plaçant un arret (edge_t)
// }

void finalize()
{
    free(players[0]);
    free(players[1]);
}
