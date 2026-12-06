// ============================================================================
// saveio.h - THE SAVE/LOAD + HISTORY MENU
// REFS: book: K&R 4.11.1 p.88 (guard) | slides: Lecture 14 File IO
// ============================================================================

#ifndef SAVEIO_H    // include-guard lock
#define SAVEIO_H    // ref: K&R 4.11.1 page 88
#include "player.h"   // saving needs to know what a Player is
#include "swarm.h"    // ...and an Npc...
#include "objects.h"  // ...and a Dictionary3D

// save the world to save.txt. returns 1 = it worked, 0 = it failed
int  saveGame(const Player *p, const Npc swarm[], int n,
              const Dictionary3D dict[], int dcount);

// load the world back from save.txt. returns 1 = it worked, 0 = no/bad file
int  loadGame(Player *p, Npc swarm[], int n,
              Dictionary3D dict[], int dcount);

// push a new move onto the 10-slot history tape (oldest falls off the end)
void addHistory(char hist[10][32], const char *move);

// print the history tape
void printHistory(char hist[10][32]);

#endif
