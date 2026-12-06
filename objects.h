// ============================================================================
// objects.h - THE OBJECT DICTIONARY
// baby: a toy catalogue. each entry = one toy: its name, its picture rows,
// its size, its shelf (layer), its spot, what it does, and if it's still
// in the game
// REFS: book: K&R 6.3 p.132 (arrays of structures) | slides: IMAPCaster lab (the table pattern)
// ============================================================================

#ifndef OBJECTS_H    // include-guard lock
#define OBJECTS_H    // ref: K&R 4.11.1 page 88
#include "canvas.h" // the promises below mention ROWS/COLS, so we need this

#define DICT_MAX 12   // the shelf has room for 4 world toys + 8 action molds

typedef struct Dictionary3D {
    char        word[32];     // the toy's name, e.g. "chest" (max 31 letters + '\0')
    const char *stamp[3];     // up to 3 picture rows, e.g. "##","##","" = a 2x2 block
    int         width, height;// how big the picture is, in characters
    int         layer;        // which "shelf": 0 = ground level, 1 = lower level
    int         x, y;         // where the picture's top-left corner sits
    char        relation[32]; // what touching it DOES: "heal", "bite", "torch"
    int         effect;       // how strong: heal 20, bite 10, torch 0
    int         alive;        // 1 = still in the game, 0 = used up / gone
} Dictionary3D;
// WHY "Dictionary3D": the fantasy brief asked for "dictionary objects with
// pseudo-3D". the honest version: entries have a LAYER field and multi-row
// pictures, so they fake depth (near/far shelves) without any real 3D maths.
// honest label, like everything else in this project.
// WHY word[32] but stamp uses const char *: the name must be a writable box
// (we fill it later), the picture rows are string literals that never change,
// so a pointer to read-only memory is enough. ref: K&R 5.5 p.104, 6.1 p.127

void initDictionary(Dictionary3D dict[], int *count);  // fill the catalogue
void stampObject(char grid[ROWS][COLS], const Dictionary3D *obj); // draw one toy
Dictionary3D *lookupObject(Dictionary3D dict[], int count, int x, int y); // find

#endif
