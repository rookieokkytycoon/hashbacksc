// ============================================================================
// player.h - THE PLAYER'S ID CARD
// a struct = one labelled box that holds several facts about ONE thing
// REFS: book: K&R 6.1 p.127-128 (structs), 6.7 p.146 (typedef) | slides: Lecture 4 Functions
// ============================================================================

#ifndef PLAYER_H   // include-guard lock (same pattern as every .h)
#define PLAYER_H   // ref: K&R 4.11.1 page 88

typedef struct Player {
    int  x, y;      // WHERE the player stands (column, row)
    int  health;    // hit points: 100 = full, 0 = dead
    int  torch;     // 0 = no torch, 1 = carrying the torch (the bees fear it)
    char symbol;    // what the player looks like on the map: '@'
} Player;
// WHY a struct: instead of 5 loose variables that can get separated, the
// whole person travels as ONE parcel. this is C's way of doing "objects".
// WHY typedef: so i can write "Player p" instead of "struct Player p".
// ref: K&R 6.1 "Structures" page 127-128, 6.7 "Typedef" page 146

// the promises (bodies live in player.c).
// NOTE the * : these take the ADDRESS of the player, not a copy.
void playerInit(Player *p, int x, int y, int health);   // fill the id card
void playerMove(Player *p, int dx, int dy);             // try to step (dx,dy)
void damageHealth(int *health, int amount);             // subtract, floor at 0
void healHealth(int *health, int amount);               // add, ceiling at 100

#endif
