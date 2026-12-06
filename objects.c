// ============================================================================
// objects.c - THE OBJECT DICTIONARY: the catalogue, the stamper, the finder
// ============================================================================

#include <string.h>    // the C string toolbox: gives us strcpy
#include "objects.h"   // my own menu
#include "action.h"    // action codes for the expanded action molds

// ---------------------------------------------------------------------------
// initDictionary: fill the catalogue with world toys + action molds
// baby: i = which shelf slot we're writing on; after each toy, i++
// REFS: book: K&R 6.3 p.132 (arrays of structures), 5.5 p.104 (strcpy) | slides: IMAPCaster lab (name+coordinates table pattern), Lecture 10 Strings
// ---------------------------------------------------------------------------
void initDictionary(Dictionary3D dict[], int *count) {
    int i = 0;    // start writing at slot 0

    strcpy(dict[i].word, "chest");                          // slot 0: the chest
    dict[i].stamp[0] = "##"; dict[i].stamp[1] = "##"; dict[i].stamp[2] = "";
    // its picture: two rows of "##" = a 2x2 block; row 2 is empty (unused)
    dict[i].width = 2; dict[i].height = 2;                  // 2 wide, 2 tall
    dict[i].layer = 0; dict[i].x = 6; dict[i].y = 3;        // ground, at (6,3)
    strcpy(dict[i].relation, "heal");                       // touching it heals
    dict[i].effect = 20; dict[i].alive = 1; i++;            // +20 hp; next slot

    strcpy(dict[i].word, "goblin");                         // slot 1: goblin A
    dict[i].stamp[0] = "gg"; dict[i].stamp[1] = "gg"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2;
    dict[i].layer = 0; dict[i].x = 20; dict[i].y = 6;       // ground, at (20,6)
    strcpy(dict[i].relation, "bite");                       // touching it hurts
    dict[i].effect = 10; dict[i].alive = 1; i++;            // -10 hp; next slot

    strcpy(dict[i].word, "torch");                          // slot 2: the torch
    dict[i].stamp[0] = "t"; dict[i].stamp[1] = ""; dict[i].stamp[2] = "";
    dict[i].width = 1; dict[i].height = 1;                  // one tiny square
    dict[i].layer = 0; dict[i].x = 30; dict[i].y = 8;       // ground, at (30,8)
    strcpy(dict[i].relation, "torch");                      // touching = pick up
    dict[i].effect = 0; dict[i].alive = 1; i++;             // no hp change

    strcpy(dict[i].word, "goblin");                         // slot 3: goblin B
    dict[i].stamp[0] = "gg"; dict[i].stamp[1] = "gg"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2;
    dict[i].layer = 1; dict[i].x = 12; dict[i].y = 9;       // LAYER 1: the lower
    strcpy(dict[i].relation, "bite");                       // shelf - the
    dict[i].effect = 10; dict[i].alive = 1; i++;            // pseudo-3D part

    // ---- the action molds: 8 tiny template objects on the pseudo-3D shelf ---
    // touching one replays its three-frame action animation once. relation is
    // "action" and effect is the ACTION_* code, so the table stays data-driven.

    strcpy(dict[i].word, "slash-mold");
    dict[i].stamp[0] = "/>"; dict[i].stamp[1] = "//"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 3; dict[i].y = 8; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_SLASH; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "stab-mold");
    dict[i].stamp[0] = "->"; dict[i].stamp[1] = "--"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 34; dict[i].y = 9; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_STAB; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "sting-mold");
    dict[i].stamp[0] = "~*"; dict[i].stamp[1] = "*~"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 24; dict[i].y = 3; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_STING; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "bite-mold");
    dict[i].stamp[0] = "vv"; dict[i].stamp[1] = "vv"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 14; dict[i].y = 4; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_BITE; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "heal-mold");
    dict[i].stamp[0] = "++"; dict[i].stamp[1] = "++"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 34; dict[i].y = 4; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_HEAL; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "guard-mold");
    dict[i].stamp[0] = "[]"; dict[i].stamp[1] = "[]"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 9; dict[i].y = 8; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_GUARD; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "flee-mold");
    dict[i].stamp[0] = "<-"; dict[i].stamp[1] = "<-"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 27; dict[i].y = 9; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_FLEE; dict[i].alive = 1; i++;

    strcpy(dict[i].word, "torch-mold");
    dict[i].stamp[0] = "t*"; dict[i].stamp[1] = "**"; dict[i].stamp[2] = "";
    dict[i].width = 2; dict[i].height = 2; dict[i].layer = 1;
    dict[i].x = 15; dict[i].y = 3; strcpy(dict[i].relation, "action");
    dict[i].effect = ACTION_TORCH; dict[i].alive = 1; i++;

    *count = i;   // write "12" into the caller's count box (via the post-it)
}
// WHY strcpy and not "=" : in C, arrays (like word[32]) can never be
// assigned with =. you must COPY the letters in, one by one - strcpy does it.
// ref: K&R 5.5 page 104, and B1 "strcpy" in appendix B
// WHY *count: same post-it-note trick as damageHealth - the caller owns the
// count, we just reach in and update it. ref: K&R 5.2 page 95-96

// ---------------------------------------------------------------------------
// stampObject: draw one toy's picture onto the map
// baby: if the toy is gone, stop. else walk its picture rows and stamp each
// square - skipping spaces so pictures can have holes
// REFS: book: K&R 3.5 p.60 (nested loops) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
void stampObject(char grid[ROWS][COLS], const Dictionary3D *obj) {
    int r, c;                                   // walkers over the picture
    if (!obj->alive) return;                    // used-up toys don't draw
    for (r = 0; r < obj->height; r++)           // for each picture row...
        for (c = 0; c < obj->width; c++)        // ...for each picture column...
            if (obj->stamp[r][c] != ' ')        // ...if this pixel isn't blank...
                stampChar(grid, obj->y + r, obj->x + c, obj->stamp[r][c]);
                // stamp it at (toy's spot + offset). stampChar's fence means
                // a picture hanging off the map edge is simply clipped, safe
}
// the MATH: map position = anchor + offset, i.e. (x+c, y+r). this is the
// classic "draw a sprite at an origin" pattern from every tile game.
// const in the promise = we promise to READ the toy, never repaint it.
// ref: K&R 3.5 page 60 (nested loops); Lecture 3 Control Flow

// ---------------------------------------------------------------------------
// lookupObject: which toy is standing at (x,y)?
// baby: walk the catalogue; first ALIVE toy whose anchor matches wins;
// nobody there? hand back NULL (the empty address)
// REFS: book: K&R 6.6 p.143 (loop-and-compare table lookup, return a pointer to the match) | slides: Lecture 3 Control Flow (search loop)
// ---------------------------------------------------------------------------
Dictionary3D *lookupObject(Dictionary3D dict[], int count, int x, int y) {
    int i;
    for (i = 0; i < count; i++)                                  // every slot
        if (dict[i].alive && dict[i].x == x && dict[i].y == y)   // alive + match
            return &dict[i];    // hand back the ADDRESS of that catalogue slot
    return NULL;                // nothing found: the empty address
}
// WHY return a POINTER: the caller wants to READ and CHANGE the real toy
// (e.g. set alive=0 when a chest is opened). handing back a copy would be
// like photocopying the catalogue - edits would vanish. &dict[i] is the
// post-it note for shelf slot i.
// WHY NULL: C's official "nothing" address. the caller checks
// "if (found != NULL)" before touching it. ref: K&R 5.4 page 102,
// K&R 6.5 page 141; Lecture 3 Control Flow (search loop)
