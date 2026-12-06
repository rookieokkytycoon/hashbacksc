// ============================================================================
// swarm.c - THE BEE SWARM: the agentic AI
// "agentic" here means: every turn, each bee LOOKS at the world, SCORES four
// possible plans, picks the winner, and acts. no plan is stored in the save
// file - it is re-decided fresh every turn, so the bees react to whatever
// you do live. (GOAP-lite: goal-oriented action picking, honestly simple)
// ============================================================================

#include <string.h>   // strstr, for the keyword reactions in npcReply
#include "swarm.h"   // my own menu
#include "gen.h"     // i need isWall() so bees don't walk through walls

// ---------------------------------------------------------------------------
// npcInit: build one bee
// REFS: book: K&R 6.1 p.127-128 (structs) | slides: Lecture 4 Functions
// ---------------------------------------------------------------------------
void npcInit(Npc *n, int x, int y, int mood) {
    n->x = x; n->y = y;              // where it starts on the map
    n->dx = 0; n->dy = 0;            // not trying to step anywhere yet
    n->health = 30;                  // bees have 30 hp (player has 100)
    n->mood = mood;                  // personality: FIXED for life
    n->goal = GOAL_WANDER;           // born drifting; the brain picks next turn
    n->frame = 0;                    // animation starts on leg-frame 0
    n->alive = 1;                    // born buzzing
    n->state = 0.0f;                 // urge meter starts empty
    n->target = 0.0f;                // speed unknown until the first Think
}

// ---------------------------------------------------------------------------
// npcChooseGoal: THE BRAIN - score four plans, pick the biggest
// baby: give each plan points. more danger near = more "run away" points.
// more player near = more "chase" points. biggest pile of points wins.
// REFS: book: K&R 3.3 p.55 (comparisons); Rosen 4.5 p.303-305 (the scoring idea's math family) | slides: Lecture 3 Control Flow (if-chains as decisions)
// ---------------------------------------------------------------------------
int npcChooseGoal(const Npc *n, int playerX, int playerY, int playerHasTorch) {
    // HOW FAR is the player? the MATH: distance SQUARED = dx^2 + dy^2
    // (pythagoras without the square root). we compare SQUARED distances
    // because sqrt() is slow and unnecessary - if a < b then a^2 < b^2,
    // so "dist2 <= 25" really means "distance <= 5 squares".
    // ref: Rosen 2.4 (sequences/sums) idea; classic game-dev trick
    int dist2 = (playerX - n->x) * (playerX - n->x) + (playerY - n->y) * (playerY - n->y);

    // the four point-piles. chase starts at 2 and wander at 1 so a bored
    // bee still slightly prefers hunting over drifting.
    int chase = 2, flee = 0, guard = 0, wander = 1;

    if (dist2 <= 25) chase += 2;                       // player within 5: hunt!
    if (n->mood == 0) chase += 1;                      // angry bees hunt harder
    if (playerHasTorch && dist2 <= 9) flee += 6;       // torch within 3: PANIC
    if (n->health < 15) flee += 6;                     // badly hurt: PANIC
    if (n->mood == 1) flee += 1;                       // cowards scare easy
    if (dist2 > 25 && dist2 <= 100) guard += 3;        // mid-range: hold ground
    if (dist2 > 100) wander += 1;                      // far away: drift
    if (n->mood == 2) wander += 2;                     // lazy bees love drifting

    // pick the biggest pile. the MATH: this is argmax - find the plan whose
    // score beats-or-ties all others. ties go to the EARLIEST plan in the
    // chain because the tests use >=, so behaviour is 100% predictable.
    if (chase >= flee && chase >= guard && chase >= wander) return GOAL_CHASE;
    if (flee >= guard && flee >= wander)                    return GOAL_FLEE;
    if (guard >= wander)                                    return GOAL_GUARD;
    return GOAL_WANDER;
}
// WHY the +6 for panic: the biggest chase can ever score is 2+2+1 = 5.
// flee's panic bonus of 6 ALWAYS beats 5, so fear reliably overrides hunger.
// that inequality (6 > 5) is the whole personality engine in one line.
// ref: Lecture 3 Control Flow (if-chains as decisions); the scoring is a
// hand-rolled utility function - the simplest honest form of "agentic" AI

// ---------------------------------------------------------------------------
// npcThink: turn the chosen plan into a direction and a speed
// baby: first decide the plan, then point the feet, then set the speed
// REFS: book: K&R 3.3 p.55 (if / else if) | slides: Lecture 3 Control Flow (the FSM idea: one state variable switches behaviour)
// ---------------------------------------------------------------------------
void npcThink(Npc *n, int playerX, int playerY, int playerHasTorch) {
    int dx = 0, dy = 0;              // start with "step nowhere"
    if (!n->alive) return;           // dead bees don't think

    n->goal = npcChooseGoal(n, playerX, playerY, playerHasTorch);  // RE-DECIDE

    // point TOWARDS the player: if player is right of me, dx = +1, etc.
    // (a tiny sign function: the direction is just the sign of the gap)
    if (playerX > n->x) dx = 1;
    else if (playerX < n->x) dx = -1;
    if (playerY > n->y) dy = 1;
    else if (playerY < n->y) dy = -1;

    if (n->goal == GOAL_FLEE)   { dx = -dx; dy = -dy; }            // flip it: away
    if (n->goal == GOAL_WANDER) { dx = n->frame ? 1 : -1; dy = 0; }// pace L/R
    if (n->goal == GOAL_GUARD)  { dx = 0; dy = 0; }                // hold still

    n->dx = dx;                    // remember the chosen direction
    n->dy = dy;

    // set the speed = how fast the urge meter fills per turn.
    // the MATH: target 1.0 = step every turn; 0.5 = every 2nd turn;
    // 0.34 = roughly every 3rd turn; 0.0 = never. (see npcMove for the meter)
    if (n->goal == GOAL_CHASE)       n->target = 1.0f;
    else if (n->goal == GOAL_FLEE)   n->target = 0.5f;
    else if (n->goal == GOAL_WANDER) n->target = 0.34f;
    else                             n->target = 0.0f;   // guard = statue
}

// ---------------------------------------------------------------------------
// npcMove: the urge meter - the trick that gives bees different SPEEDS
// baby: every turn, pour a little water (target) into a cup (state).
// when the cup overflows (reaches 1.0), the bee takes ONE step and we pour
// one cupful back out. slow bees have small cups of water per turn.
// REFS: book: Rosen 2.4.3 p.167 (the recurrence state += target); K&R 2.9 p.48 (+=) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
void npcMove(Npc *n) {
    int nx, ny;
    if (!n->alive) return;           // dead bees don't move
    n->state += n->target;           // pour this turn's water in
    if (n->state >= 1.0f) {          // cup full?
        nx = n->x + n->dx;           // where the step would land
        ny = n->y + n->dy;
        if (!isWall(nx, ny)) {       // same wall-fence as the player uses
            n->x = nx;               // actually step
            n->y = ny;
        }
        n->state -= 1.0f;            // pour one cupful back out (keep the rest)
        n->frame = 1 - n->frame;     // flip the leg-frame: 0->1->0 (animation)
    }
}
// the MATH (a recurrence): state_{t+1} = state_t + target.
// with target = 0.5 the cup hits 1.0 on turns 2, 4, 6... = half speed.
// keeping the leftover (state -= 1.0 instead of state = 0) means no water
// is wasted, so 0.34 gives exactly 1 step per ~2.94 turns forever.
// Rosen covers recurrence relations like this in 2.4.3 page 167.
// ref: Rosen 2.4.3 page 167; K&R 3.5 page 60 (the += shorthand, 2.9 p.48)

// ---------------------------------------------------------------------------
// npcCountAdjacent: how many living bees touch square (x,y)?
// baby: a bee "touches" if it's at most 1 square away in BOTH directions -
// the 3x3 ring around the square (chebyshev distance <= 1)
// REFS: book: K&R 3.5 p.60 (loop + tally) | slides: Lecture 3 Control Flow (the accumulator pattern)
// ---------------------------------------------------------------------------
int npcCountAdjacent(const Npc swarm[], int count, int x, int y) {
    int i, n = 0;                                   // n = the running tally
    for (i = 0; i < count; i++) {                   // check every bee
        if (swarm[i].alive) {                       // only the living
            int ddx = swarm[i].x - x;               // horizontal gap
            int ddy = swarm[i].y - y;               // vertical gap
            if (ddx >= -1 && ddx <= 1 && ddy >= -1 && ddy <= 1)  // in the ring?
                n++;                                // count it
        }
    }
    return n;                                       // hand back the tally
}
// the game uses this so THREE bees stinging you hurt 3x as much as one.
// ref: Lecture 3 Control Flow (accumulator loop pattern)

// ---------------------------------------------------------------------------
// npcSymbol: how the bee LOOKS depends on how FAR it is (pseudo-3D shading)
// baby: far bee = faint dot ':', mid bee = '+', near bee = bright '*'
// (and the near one blinks between two leg-frames = animation)
// REFS: book: K&R 1.9 p.28 (ink-by-number palette idea) | slides: Lecture 3 Control Flow (if-chains by range)
// ---------------------------------------------------------------------------
char npcSymbol(const Npc *n, int playerX, int playerY) {
    int dist2 = (playerX - n->x) * (playerX - n->x) + (playerY - n->y) * (playerY - n->y);
    if (dist2 > 100) return ':';                    // further than 10: faint
    if (dist2 > 40)  return '+';                    // further than ~6.3: mid
    return n->frame ? '+' : '*';                    // close: bright, blinking
}
// the MATH: same squared-distance trick as the brain - 100 = 10^2 and
// 40 ~ 6.3^2. ink weight by distance is the oldest pseudo-3D trick in
// text graphics: heavy ink reads as NEAR. ref: same palette idea as
// intensityToChar in canvas.c (K&R 1.9 page 28)

// ---------------------------------------------------------------------------
// npcGoalName: turn a plan number into a word (for the caption line)
// REFS: book: K&R 3.3 p.55 | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
const char *npcGoalName(int goal) {
    if (goal == GOAL_CHASE)  return "chase";
    if (goal == GOAL_FLEE)   return "flee";
    if (goal == GOAL_GUARD)  return "guard";
    return "wander";                                // anything else = wander
}

// ---------------------------------------------------------------------------
// npcMoodName: turn a mood number into a word (for the encounter panel)
// baby: mood is the bee's PERSONALITY - it never changes, unlike the goal
// ---------------------------------------------------------------------------
const char *npcMoodName(int mood) {
    if (mood == 0) return "angry";
    if (mood == 1) return "coward";
    return "lazy";                                  // mood 2, or anything odd
}
// REFS: book: K&R 3.3 p.55 | slides: Lecture 3 Control Flow

// ---------------------------------------------------------------------------
// npcReply: conversational answer for the NPC encounter chat
// baby: first check the sentence for scary words (torch/fire) - a bee
// panics at those no matter its mood. otherwise answer from the same
// goal phrase-book the one-line talk used, so the bee stays in character.
// ---------------------------------------------------------------------------
const char *npcReply(const Npc *n, const char *sentence, int turn) {
    static const char *torchScare[3] = { "eep! keep the fire away!",
                                         "not the torch, not the torch!",
                                         "fire bad! fire bad!" };
    char lower[64];                     // the sentence, all lowercase
    int i;
    for (i = 0; sentence[i] != '\0' && i < 63; i++)   // same lowercase trick
        lower[i] = (sentence[i] >= 'A' && sentence[i] <= 'Z') ? sentence[i] + 32 : sentence[i];
    lower[i] = '\0';                    // seal the string
    // the MATH: ASCII capital + 32 = its small twin. ref: K&R 2.9 p.48
    if (strstr(lower, "torch") != NULL || strstr(lower, "fire") != NULL)
        return torchScare[(turn + n->x) % 3];   // panic line, % 3 keeps index 0..2
    return npcTalk(n, turn);                  // otherwise: the goal-matched line
}
// WHY strstr twice: "is word A inside the sentence?" - the same library
// search the chatbot uses. the % 3 picker is deterministic, so demos and
// tests see the same reply every time.
// REFS: book: K&R appendix B (strstr); Rosen 4.1.4 p.254 (mod)
// | slides: Lecture 10 Strings

// ---------------------------------------------------------------------------
// npcTalk: one line of bee chatter, matched to the bee's CURRENT plan
// baby: four little phrase-books, three lines each. pick a line by stirring
// the turn number and the bee's position, remainder 3 - so the line changes
// every turn, differs per bee, yet is never random (great for demos+tests)
// REFS: book: K&R 5.8 p.113 (arrays of strings, the book's month-name example), 4.6 p.83 (static); Rosen 4.1.4 p.254 (the % 3 picker) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
const char *npcTalk(const Npc *n, int turn) {
    // "static" = these tables are built ONCE and live forever, not rebuilt
    // every call. ref: K&R 4.6 "Static Variables" page 83
    static const char *chaseLines[3]  = { "bzzz! we smell fear!",
                                          "the swarm hungers!",
                                          "get the shiny one!" };
    static const char *fleeLines[3]   = { "the fire! keep it back!",
                                          "retreat! retreat!",
                                          "too bright, too bright!" };
    static const char *guardLines[3]  = { "this patch is ours.",
                                          "nothing gets past us.",
                                          "we watch. we wait." };
    static const char *wanderLines[3] = { "hmm, nice floor today.",
                                          "just drifting...",
                                          "where was i going?" };
    int pick = (turn + n->x + n->y) % 3;   // stir -> remainder 0, 1 or 2
    if (pick < 0) pick = -pick;            // C's % can go negative; fix it

    if (n->goal == GOAL_CHASE)  return chaseLines[pick];
    if (n->goal == GOAL_FLEE)   return fleeLines[pick];
    if (n->goal == GOAL_GUARD)  return guardLines[pick];
    return wanderLines[pick];
}
// the MATH: % 3 folds any integer into {0,1,2} - exactly the valid indexes
// for a 3-line phrase-book, so we can never index out of range.
// WHY turn + x + y: three different ingredients mean two bees side by side
// say different lines, and the same bee says a new line each turn.
// the string TABLES themselves are arrays of pointers - the book's exact
// pattern for "a list of messages". ref: K&R 5.8 page 113
