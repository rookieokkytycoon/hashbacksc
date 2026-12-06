// ============================================================================
// swarm.h - THE BEE SWARM MENU (the "agentic AI" part)
// baby: each bee is a tiny robot with a PERSONALITY (mood, fixed forever)
// and a PLAN (goal, re-decided every turn). mood is WHO they are, goal is
// WHAT they're doing right now.
// REFS: book: K&R 6.1 p.127-128 (structs), 1.4 p.14 (#define names) | slides: Lecture 3 Control Flow (goals as states)
// ============================================================================

#ifndef SWARM_H    // include-guard lock
#define SWARM_H    // ref: K&R 4.11.1 page 88

// the four possible PLANS a bee can choose. names instead of magic numbers
// so "GOAL_FLEE" reads like english instead of a bare 1. ref: K&R 1.4 p.14
#define GOAL_CHASE  0   // hunt the player
#define GOAL_FLEE   1   // run away (torch or wounds)
#define GOAL_GUARD  2   // stand still, hold this spot
#define GOAL_WANDER 3   // drift about aimlessly

typedef struct Npc {
    int   x, y;     // where the bee is
    int   dx, dy;   // which way it WANTS to step this turn (-1, 0 or 1)
    int   health;   // 30 hp; at 0 the bee dies
    int   mood;     // personality, fixed at birth: 0=angry 1=coward 2=lazy
    int   goal;     // the plan it chose THIS turn (one of the GOAL_ codes)
    int   frame;    // 0 or 1 - which animation leg-frame it's showing
    int   alive;    // 1 = buzzing, 0 = squashed
    float state;    // the "urge meter" - fills up until the bee may step
    float target;   // how much urge per turn (the bee's speed)
} Npc;
// WHY a struct: same parcel idea as Player - one bee = one box of facts.
// ref: K&R 6.1 page 127-128

void npcInit(Npc *n, int x, int y, int mood);   // build one bee
int  npcChooseGoal(const Npc *n, int playerX, int playerY, int playerHasTorch);
                                                // THE BRAIN: pick a plan
void npcThink(Npc *n, int playerX, int playerY, int playerHasTorch);
                                                // turn the plan into a step
void npcMove(Npc *n);                           // actually take the step
int  npcCountAdjacent(const Npc swarm[], int count, int x, int y);
                                                // how many bees touch (x,y)?
char npcSymbol(const Npc *n, int playerX, int playerY);
                                                // how the bee looks by range
const char *npcGoalName(int goal);              // GOAL_FLEE -> the word "flee"
const char *npcMoodName(int mood);              // 0 -> "angry", 1 -> "coward", 2 -> "lazy"
const char *npcTalk(const Npc *n, int turn);    // one line of bee chatter
const char *npcReply(const Npc *n, const char *sentence, int turn);
                                                // conversational reply: reacts to
                                                // keywords (torch/fire) or answers
                                                // from its goal phrase-book

#endif
