// ============================================================================
// canvas.c - THE PAPER: wipe it, print it, stamp it, shade it
// the .c file is the KITCHEN - the actual cooking for the menu in canvas.h
// ============================================================================

#include <stdio.h>     // the C library menu: gives us putchar (print 1 char)
#include "canvas.h"    // MY menu - quotes mean "my file", <> means "system file"
                       // ref: K&R 4.5 page 81-82 (angle brackets vs quotes)

// ---------------------------------------------------------------------------
// wipeCanvas: paint every square blank
// baby: visit every square of the paper and paint a space on it
// WHY: C arrays start full of JUNK (whatever bytes were in memory before).
// if we skip wiping, random garbage symbols show through the map.
// REFS: book: K&R 1.3 p.13 + 3.5 p.60 (nested for loops) | slides: Lecture 3 Control Flow (loops), Lecture 4 Functions
// ---------------------------------------------------------------------------
void wipeCanvas(char grid[ROWS][COLS]) {
    int r, c;                          // r = which row, c = which column
    for (r = 0; r < ROWS; r++)         // outer loop: walk down the rows 0..11
        for (c = 0; c < COLS; c++)     // inner loop: walk across cols 0..39
            grid[r][c] = ' ';          // paint THIS square blank
}
// the MATH: two counting loops visit ROWS x COLS = 12 x 40 = 480 squares.
// for every 1 step of r, c does a full lap of 40. like reading a book:
// finish the whole line, then move to the next line.
// ref: K&R 1.3 page 13 (the for loop), 3.5 page 60 (loops inside loops)

// ---------------------------------------------------------------------------
// printCanvas: read the paper out loud, one character at a time
// REFS: book: K&R 1.5 p.15 (putchar one char at a time) | slides: Lecture 1 Unix (printing), Lecture 4 Functions
// ---------------------------------------------------------------------------
void printCanvas(const char grid[ROWS][COLS]) {
    int r, c;                          // same two walkers as before
    for (r = 0; r < ROWS; r++) {       // for each row...
        for (c = 0; c < COLS; c++)     // ...for each column in that row...
            putchar(grid[r][c]);       // ...say that ONE character out loud
        putchar('\n');                 // end of row = press ENTER
    }
}
// WHY putchar: it is the book's very first output tool - chapter 1 prints
// characters one at a time exactly like this. ref: K&R 1.5 page 15
// WHY the '\n': without it, all 480 squares print as one long ribbon.
// the newline is what turns the ribbon back into rows.

// ---------------------------------------------------------------------------
// stampChar: put a symbol down SAFELY
// baby: the fence. before stamping, check the spot is real. off the map?
// do nothing at all.
// REFS: book: K&R 3.3 p.55 (the && chain) | slides: Lecture 3 Control Flow (if conditions), Lecture 7 Debugging (guard clauses)
// ---------------------------------------------------------------------------
void stampChar(char grid[ROWS][COLS], int row, int col, char symbol) {
    if (row >= 0 && row < ROWS && col >= 0 && col < COLS)   // all 4 must pass
        grid[row][col] = symbol;                            // only then: stamp
}
// the MATH: a square exists only if 0 <= row < 12 AND 0 <= col < 40.
// the && chains mean ALL four checks must be true (logical AND).
// WHY: C happily writes OUTSIDE an array - it corrupts random memory and the
// crash shows up later, far away, looking like someone else's fault.
// refusing politely here = the bug can never exist.
// my tests poke it with (-1,-1) and (12,40) to prove the fence holds.
// ref: K&R 3.3 page 55 (&& operator); Lecture 7 Debugging (guard conditions)

// ---------------------------------------------------------------------------
// intensityToChar: a NUMBER becomes a SYMBOL (the shading machine)
// baby: dark number = heavy symbol (@), bright number = light symbol ( )
// this one machine shades the floor, the bees, the stars AND the bot's dreams
// REFS: book: K&R 1.9 p.28 (index a char array by number) | slides: Lecture 8 Testing (the clamps get boundary + invalid tests)
// ---------------------------------------------------------------------------
char intensityToChar(int intensity) {
    const char gradient[] = "@%#*+=-:. ";   // the palette: heavy -> light
    int levels = (int)sizeof(gradient) - 1; // how many symbols: 10
    if (intensity < 0) intensity = 0;       // clamp: too dark? snap to 0
    if (intensity > 255) intensity = 255;   // clamp: too bright? snap to 255
    return gradient[intensity * (levels - 1) / 255];   // pick the symbol
}
// the MATH (linear mapping): we must squeeze 0..255 into 0..9.
//   index = intensity * 9 / 255
//   intensity 0   -> 0   -> '@'  (heaviest)
//   intensity 128 -> 4   -> '+'  (middle)
//   intensity 255 -> 9   -> ' '  (lightest)
// integer division throws away the fraction, which is fine - we WANT buckets.
// WHY the clamps: an index outside 0..9 would read outside the array = the
// same memory-corruption monster as stampChar. the tests feed -50 and 999
// on purpose to watch the clamps catch them (invalid-case family).
// ref: K&R 1.9 page 28 (indexing a char array); Lecture 8 Testing
