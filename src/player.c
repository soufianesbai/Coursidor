#include "player.h"
#include <string.h> 

struct player_t{
    char const* name;
    enum player_color_t color;
    unsigned int remaining_walls;
    unsigned int checked_objectives; //une fois on check un objective on le supprime dans vertex_t* dans la struct graphe pour pas le compter deux fois
}
