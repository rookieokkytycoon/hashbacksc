// ============================================================================
// gen.c - THE PAINT MACHINE: numbers become walls and floors
// this is where the DISCRETE MATH lives: hashing, primes, modular arithmetic
// ============================================================================

#include "gen.h"       // my paint menu
#include "canvas.h"    // i need intensityToChar (the shading machine)

// ---------------------------------------------------------------------------
// hashWord: grind a word into a number
// baby: stir the pot letter by letter: new_total = letter + 31 x old_total
// CHERRY-PICKED from the book's table-lookup chapter - the exact same loop
// REFS: book: K&R 6.6 p.143 (the hash loop itself), 5.5 p.104 (string walking); Rosen 4.5 p.303-305 (hashing functions) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
unsigned hashWord(const char *word) {
    unsigned h;                                  // the running total
    for (h = 0; *word != '\0'; word++)           // walk until the string's end
        h = (unsigned char)*word + 31 * h;       // the stir: letter + 31*total
    return h;                                    // hand back the final number
}
// LINE BY LINE:
//   "unsigned h"        - only positive numbers; overflow WRAPS safely (mod 2^32)
//   "h = 0"             - start the pot empty
//   "*word != '\0'"     - C strings end with an invisible zero byte; keep
//                         walking while we haven't hit it. ref: K&R 5.5 p.104
//   "word++"            - move the POINTER itself to the next letter
//                         (pointer walking, the book's style) ref: K&R 5.3 p.97
// the MATH (polynomial rolling hash):
//   h = c0*31^(n-1) + c1*31^(n-2) + ... + cn-1
//   31 is PRIME, so different letter orders land on different numbers and the
//   results spread out evenly instead of clumping. overflow is not a bug -
//   wrapping mod 2^32 is part of the design.
//   Rosen calls this family "hashing functions" and multiply-mod schemes the
//   heart of pseudorandom generation.
// WHY deterministic matters: same word -> same number FOREVER, so my chatbot
// replies, my sprite shapes and my random seed are all reproducible in the
// demo and checkable in tests.
// ref: K&R 6.6 "Table Lookup" page 143 (the hash loop itself);
//      Rosen 4.5 "Hashing Functions" page 303-305

// ---------------------------------------------------------------------------
// isWall: is this square a wall?
// baby: the fence around the map is always wall. inside, pillars grow
// wherever x times y divides evenly by 13 - BUT every 5th row is a doorway,
// so the pillar columns never become prison walls.
// REFS: book: K&R 3.3 p.55 (the || chain); Rosen 4.1.4 p.254 (modular arithmetic) | slides: Lecture 3 Control Flow (boolean conditions)
// ---------------------------------------------------------------------------
int isWall(int x, int y) {
    if (x == 0 || y == 0 || x == COLS - 1 || y == ROWS - 1)   // any edge?
        return 1;                                             // edge = wall
    return (x * y) % 13 == 0 && (y % 5) != 0;  // pillar, but doorways every 5
}
// LINE BY LINE:
//   the || chain means "if ANY of these is true" (logical OR) - x==0 is the
//   left edge, y==0 the top, COLS-1 the right, ROWS-1 the bottom.
//   ref: K&R 3.3 page 55
// the MATH (modular arithmetic): a % b is the REMAINDER after division.
//   (x*y) % 13 == 0  means  "13 divides x*y with nothing left over".
//   13 is PRIME - and that has a trap: when x is a multiple of 13 (x=13, 26),
//   13 divides x*y for EVERY y. the old rule (without the && part) therefore
//   painted two SOLID wall columns from top to bottom, splitting the map
//   into three prison corridors the player could never cross.
//   the FIX: && (y % 5) != 0 carves a doorway every 5th row (y=5, y=10).
//   the prime rhythm stays; the map becomes fully connected again.
//   ref: Rosen 4.1.4 "Modular Arithmetic" page 254; Lecture 3 Control Flow
//   (this bug was found by play-testing: the player got stuck behind '#')

// ---------------------------------------------------------------------------
// floorChar: pick the floor's symbol for one square
// baby: square the coordinates, add the turn number, take remainder 10 -
// a floor that shimmers every turn but is never random.
// REFS: book: Rosen 4.1.4 p.254 (mod); K&R 1.9 p.28 (palette indexing) | slides: Lecture 3 Control Flow + Lecture 4 Functions
// ---------------------------------------------------------------------------
char floorChar(int x, int y, int frame) {
    int v = (x * x + y * y + frame * 37) % 10;   // bucket 0..9
    return intensityToChar(180 + v * 7);         // map into the LIGHT shades
}
// the MATH:
//   x*x + y*y  - grows like RINGS around the corner (distance squared from
//                (0,0); same x^2+y^2 shape as a circle equation)
//   frame*37   - each turn adds 37, shifting every bucket by 7 (37 % 10),
//                so the pattern slides = shimmer animation. 37 is prime to
//                10, so the shift cycles through all buckets evenly.
//   % 10       - keeps v in 0..9 no matter how big the squares get
//   180 + v*7  - lands in 180..243, the LIGHT end of the palette (v*7 steps
//                of 7 keep neighbours visibly different)
// WHY light floor: the player '@' and walls '#' are HEAVY symbols. a dark
// floor hides them - i hit this bug for real and fixed it by moving the
// floor to the light end. contrast = readability.
// ref: Rosen 4.1.4 page 254 (mod); K&R 1.9 page 28 (palette indexing)
