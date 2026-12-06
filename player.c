// ============================================================================
// player.c - THE PLAYER: born, walk, get hurt, heal
// the big idea in this file: POINTERS (the * thing)
// baby: a pointer is not the house, it is a post-it note with the house's
// ADDRESS. handing the address lets a function repaint YOUR actual house.
// ============================================================================

#include "player.h"   // my own menu
#include "gen.h"      // i need isWall() to know where walls are

// ---------------------------------------------------------------------------
// playerInit: fill in a fresh id card
// baby: "p->x" means: follow the post-it note p, open the box, write in x
// REFS: book: K&R 6.2 p.129-130 (the -> operator) | slides: Lecture 4 Functions (all setup in one place)
// ---------------------------------------------------------------------------
void playerInit(Player *p, int x, int y, int health) {
    p->x = x;            // write the start column into the REAL player
    p->y = y;            // write the start row
    p->health = health;  // starting hit points (the caller decides)
    p->torch = 0;        // born without a torch
    p->symbol = '@';     // the player's face on the map
}
// WHY p->x and not p.x: p is a POINTER (an address), not the box itself.
// "-> " is shorthand for "follow the address, then open that field".
// writing p.x = 5 would be a compile error; writing (*p).x = 5 is the same
// as p->x = 5 but uglier. ref: K&R 6.2 "Structures and Functions" p.129-130

// ---------------------------------------------------------------------------
// playerMove: try to take one step
// baby: peek at the new square FIRST. wall there? stay put. floor? step.
// REFS: book: K&R 3.3 p.55 (! logical not) | slides: Lecture 3 Control Flow (check first, then act)
// ---------------------------------------------------------------------------
void playerMove(Player *p, int dx, int dy) {
    int nx = p->x + dx;    // nx = the column i WOULD land on
    int ny = p->y + dy;    // ny = the row i WOULD land on
    if (!isWall(nx, ny)) { // ask the paint machine: is that square a wall?
        p->x = nx;         // not a wall: actually move the column
        p->y = ny;         // ...and the row
    }
    // no else: if it IS a wall, we simply do nothing = bump into the wall
}
// WHY peek first: this is a GUARD - decide only after checking. the "!" flips
// the answer: isWall gives 1 for wall, so !isWall means "safe to enter".
// dx/dy are tiny directions: (0,-1)=up, (0,1)=down, (-1,0)=left, (1,0)=right.
// ref: K&R 3.3 page 55 (!, logical not); Lecture 3 Control Flow

// ---------------------------------------------------------------------------
// damageHealth: subtract hit points, but never below zero
// baby: the health number lives somewhere; the * post-it note lets me reach
// into its home and change the REAL number
// REFS: book: K&R 5.2 p.95-96 (the swap trick: pass the ADDRESS, write through *) | slides: Lecture 4 Functions
// ---------------------------------------------------------------------------
void damageHealth(int *health, int amount) {
    *health = *health - amount;     // take the old number, subtract, put back
    if (*health < 0) *health = 0;   // clamp: negative health is nonsense
}
// WHY the clamp: the game checks "health == 0 means dead". without the floor,
// a big hit gives -13 and "am i dead?" becomes a weird question. clamping
// keeps the question simple: 0 means dead, period.
// WHY *health and not health: C hands functions COPIES. a copy would be
// repainted and thrown away; the real number would never change. the * says
// "change the original". this is the pass-by-reference trick the whole
// course builds on. ref: K&R 5.2 "Pointers and Function Arguments" p.95-96

// ---------------------------------------------------------------------------
// healHealth: add hit points, but never above one hundred
// REFS: book: K&R 5.2 p.95-96 (same pointer trick) | slides: Lecture 4 Functions; both clamps are pinned by Lecture 8 Testing
// ---------------------------------------------------------------------------
void healHealth(int *health, int amount) {
    *health = *health + amount;        // add the healing
    if (*health > 100) *health = 100;  // clamp: 100 is the ceiling
}
// the MATH: damage and heal are the SAME idea in mirror image - one clamps
// at the floor (0), the other at the ceiling (100). together they keep
// health inside the closed interval [0, 100], so every other function can
// trust the number without re-checking it. ref: K&R 5.2 page 95-96
