#include "player.h"
#include <string.h> 

struct player_t{
    char const* name;
    enum player_color_t color;
    unsigned int remaining_walls;
    unsigned int checked_objectives; //une fois on check un objective on le supprime dans vertex_t* dans la struct graphe pour pas le compter deux fois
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