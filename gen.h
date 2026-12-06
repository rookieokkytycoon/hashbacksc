// ============================================================================
// gen.h - THE PAINT MENU: promises for the number-theory paint machine
// REFS: book: K&R 4.11.1 p.88 (include guard) | slides: Lecture 4 Functions
// ============================================================================

#ifndef GEN_H    // the include-guard lock, same pattern as canvas.h
#define GEN_H    // ref: K&R 4.11.1 page 88

// turn a word into a number. PROMISE: same word = same number, every time
// (that determinism is what makes the sprites, chatbot and tests possible)
unsigned hashWord(const char *word);

// answer a yes/no question: is the square at (x,y) a wall? 1 = yes, 0 = no
int isWall(int x, int y);

// pick the floor symbol for square (x,y); 'frame' makes it shimmer per turn
char floorChar(int x, int y, int frame);

#endif   // end of the lock
