// ============================================================================
// canvas.h - THE MENU for the paper
// a .h file only makes PROMISES (names of functions), no cooking inside
// book: K&R 4.5 "Header Files" page 81-82 - declarations go in headers
// REFS: book: K&R 4.5 p.81-82 + 4.11.1 p.88 (headers & include guards), 5.7 p.110-112 (2D array in the promises) | slides: Lecture 4 Functions (declarations vs definitions)
// ============================================================================

#ifndef CANVAS_H   // line: "if CANVAS_H is not defined yet..." - the LOCK
#define CANVAS_H   // line: "...then define it now" - first visit sets the lock
// WHY the lock: #include literally copy-pastes this file. if two files include
// it, everything would be declared twice and the compiler errors out.
// first visit: lock missing -> set lock -> read the body.
// second visit: lock exists -> skip to #endif. the body is seen only ONCE.
// ref: K&R 4.11.1 page 88 calls this the include-guard pattern

#define ROWS 12    // the map is 12 rows tall. one name, one place to change
#define COLS 40    // the map is 40 columns wide
// WHY: "magic numbers" (bare 12 and 40 everywhere) are a trap - change them in
// ten places and you WILL miss one. #define swaps the NAME for the number
// before compiling, so the whole program updates from this one spot.
// ref: K&R 1.4 "Symbolic Constants" page 14-15

// fill every square of the grid with spaces (a fresh blank paper)
void wipeCanvas(char grid[ROWS][COLS]);

// print the grid on the screen. const = "i promise not to change your grid"
void printCanvas(const char grid[ROWS][COLS]);

// put one symbol at (row,col) - but ONLY if that spot really exists
void stampChar(char grid[ROWS][COLS], int row, int col, char symbol);

// turn a brightness number (0-255) into a symbol like @ or .
char intensityToChar(int intensity);

// WHY [ROWS][COLS] in the promises: C needs to know the row LENGTH to compute
// where grid[r][c] lives in memory (address = base + r*COLS + c). the column
// count must be written in the type. ref: K&R 5.7 page 110-112
// WHY const: the printer only READS the paper, never repaints it. saying const
// lets the compiler slap my hand if i accidentally write. ref: K&R 6.5 p.141

#endif   // end of the "if not defined" lock from the top
