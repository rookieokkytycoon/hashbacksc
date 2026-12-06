// ============================================================================
// saveio.c - SAVE, LOAD, HISTORY: the filing cabinet
// baby: saving = writing the important numbers onto a paper form in a fixed
// order. loading = reading the same form back in the SAME order.
// ============================================================================

#include <stdio.h>     // FILE, fopen, fprintf, fscanf, fclose, printf
#include <string.h>    // strcpy, strcmp
#include "saveio.h"    // my own menu

// ---------------------------------------------------------------------------
// saveGame: write the world onto the form
// baby: open a file for WRITING, print the player line, then one line per
// bee, then one line per object, close the folder
// REFS: book: K&R 7.5 p.159-160 (fopen, check NULL, fprintf, fclose) | slides: Lecture 14 File IO
// ---------------------------------------------------------------------------
int saveGame(const Player *p, const Npc swarm[], int n,
             const Dictionary3D dict[], int dcount) {
    FILE *fp = fopen("save.txt", "w");   // "w" = open for writing (overwrite)
    int i;
    if (fp == NULL) return 0;            // couldn't open? say so, give up
    // line 1 of the form: the player's four numbers
    fprintf(fp, "player %d %d %d %d\n", p->x, p->y, p->health, p->torch);
    // one line per bee: position, hp, mood, alive
    for (i = 0; i < n; i++)
        fprintf(fp, "npc %d %d %d %d %d\n",
                swarm[i].x, swarm[i].y, swarm[i].health, swarm[i].mood, swarm[i].alive);
    // one line per object: position, alive
    for (i = 0; i < dcount; i++)
        fprintf(fp, "obj %d %d %d\n", dict[i].x, dict[i].y, dict[i].alive);
    fclose(fp);   // close the folder - data is only safe after this
    return 1;
}
// WHY fprintf: it is printf that writes to a FILE instead of the screen.
// WHY check NULL: fopen fails (disk full, no permission) and returns NULL;
// writing to NULL crashes. the book's own examples always check.
// WHY words like "player"/"npc" in the file: the TAG makes the file
// human-readable and lets the loader check it's reading the right line.
// NOTE: goals are NOT saved - bees re-decide their plan every turn (that's
// the agentic bit), so saving them would store stale decisions.
// ref: K&R 7.5 "File Access" page 159-160; Lecture 14 File IO

// ---------------------------------------------------------------------------
// loadGame: read the form back
// baby: open for READING, read each line's tag word, then read that many
// numbers into the matching boxes. any mismatch = stop safely, not crash
// REFS: book: K&R 7.4 p.157 (fscanf and & addresses), 5.5 p.104 (strcmp) | slides: Lecture 14 File IO + Lecture 10 Strings
// ---------------------------------------------------------------------------
int loadGame(Player *p, Npc swarm[], int n,
             Dictionary3D dict[], int dcount) {
    FILE *fp = fopen("save.txt", "r");   // "r" = open for reading
    char tag[16];                        // holds the line's first word
    int i;
    if (fp == NULL) return 0;            // no save file? say so, give up
    if (fscanf(fp, "%15s", tag) != 1) { fclose(fp); return 0; }  // empty file?
    if (strcmp(tag, "player") == 0)      // strcmp==0 means the words MATCH
        if (fscanf(fp, "%d %d %d %d", &p->x, &p->y, &p->health, &p->torch) != 4) { fclose(fp); return 0; }
    // read up to n bee lines
    for (i = 0; i < n; i++) {
        if (fscanf(fp, "%15s", tag) != 1) break;      // ran out of lines: stop
        if (strcmp(tag, "npc") == 0)
            if (fscanf(fp, "%d %d %d %d %d", &swarm[i].x, &swarm[i].y,
                       &swarm[i].health, &swarm[i].mood, &swarm[i].alive) != 5) break;
    }
    // read up to dcount object lines
    for (i = 0; i < dcount; i++) {
        if (fscanf(fp, "%15s", tag) != 1) break;
        if (strcmp(tag, "obj") == 0)
            if (fscanf(fp, "%d %d %d", &dict[i].x, &dict[i].y, &dict[i].alive) != 3) break;
    }
    fclose(fp);
    return 1;
}
// WHY &p->x in fscanf: fscanf needs the ADDRESS of each box so it can write
// the number INTO it - the same post-it-note trick as damageHealth, just
// done by the library this time. ref: K&R 7.4 page 157, 5.2 page 95-96
// WHY "%15s": the width limit 15 says "read at most 15 letters" so a corrupt
// file can never overflow the tag[16] box (15 letters + '\0' = 16 exactly).
// WHY strcmp: strings can't be compared with == (that compares addresses);
// strcmp compares the LETTERS and returns 0 when they match. ref: K&R 5.5
// page 104-106; Lecture 10 Strings; Lecture 14 File IO

// ---------------------------------------------------------------------------
// addHistory: the conveyor-belt tape of your last 10 moves
// baby: shift every entry one slot left (the oldest falls off the end),
// then write the new move in the last slot
// REFS: book: K&R 5.7 p.110-112 (arrays of strings), 5.5 p.104 (strcpy) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
void addHistory(char hist[10][32], const char *move) {
    int i;
    for (i = 0; i < 9; i++)            // slots 0..8 each copy the NEXT slot
        strcpy(hist[i], hist[i + 1]);  // slot0 <- slot1, slot1 <- slot2, ...
    strcpy(hist[9], move);             // newest move goes in slot 9
}
// the MATH: this is a fixed-size QUEUE. 10 slots, shift-and-append, so the
// tape always holds exactly the 10 most recent moves. (the same shift trick
// powers the sprite frame rotation in dream.c)
// ref: K&R 5.7 page 110-112 (arrays of strings); Lecture 10 Strings

// ---------------------------------------------------------------------------
// printHistory: read the tape out loud
// REFS: book: K&R 1.9 p.28 (the '\0' end-marker test) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
void printHistory(char hist[10][32]) {
    int i;
    printf("--- last 10 moves ---\n");
    for (i = 0; i < 10; i++)            // every slot...
        if (hist[i][0] != '\0')         // ...that isn't empty...
            printf("%2d: %s\n", i + 1, hist[i]);  // ...print with its number
}
// WHY hist[i][0] != '\0': a fresh tape slot is an empty string, whose first
// letter IS the invisible end-marker. checking it skips unused slots.
// "%2d" prints the number right-aligned in 2 columns so the list lines up.
// ref: K&R 1.9 page 28 ('\0' end-marker); Lecture 10 Strings
