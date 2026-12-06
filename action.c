// ============================================================================
// action.c - THE ACTION DICTIONARY: fight moves as tiny animation frames
// baby: each action is a flipbook. the player swings, the bee stings, the
// goblin bites, the chest heals. the liquid-inspired picker is a leaky cup:
// it keeps some old water and adds some new water three times.
// HONEST LABEL: this is liquid-INSPIRED integer dynamics, not a liquid
// neural network. every score can be traced by hand.
// REFS: book: K&R 6.3 p.132 (struct dictionary), 4.6 p.83 (static),
// appendix B (strstr); Rosen 2.4.3 p.167 (the recurrence) and 4.5 p.303-305
// (hashing) | slides: Lecture 3 Control Flow, Lecture 10 Strings
// ============================================================================

#include <stdio.h>     // snprintf
#include <string.h>    // strstr
#include "action.h"    // my own menu
#include "gen.h"       // hashWord: words become seeds
#include "dream.h"     // panelTop, panelLine, panelBot: the asterisk window

// ---------------------------------------------------------------------------
// THE ACTION DICTIONARY
// baby: a shelf of move templates. static + const = built once, read-only,
// and shared by every caller.
// ---------------------------------------------------------------------------
static const Action3D actions[ACTION_COUNT] = {
    { ACTION_SLASH, "slash",
      { { "@  b",  "@\\ b", "@  b" },
        { "@- b",  "@--b", "@- b" },
        { "@--b", "@--*", "@--b" } },
      { "the blade paints a wide arc.",
        "slash: close, bright, and final.",
        "one swing becomes three frames." },
      4, 3 },

    { ACTION_STAB, "stab",
      { { "@   b", "@   b", "@   b" },
        { "@-  b", "@-  b", "@-  b" },
        { "@--*", "@--b", "@--b" } },
      { "a straight line finds the gap.",
        "stab: the shortest path between two points.",
        "thrust, freeze, return." },
      4, 3 },

    { ACTION_STING, "sting",
      { { "b  @", " b @", "b  @" },
        { "b- @", "b- @", "b  @" },
        { "b--*", "b--@", "b  @" } },
      { "the bee arrives like punctuation.",
        "sting: a tiny dash with a sharp end.",
        "the swarm writes its exclamation mark." },
      4, 3 },

    { ACTION_BITE, "bite",
      { { "g  @", "gv @", "g  @" },
        { "gv @", "gvv@", "g  @" },
        { "gvv*", "gv @", "g  @" } },
      { "the goblin opens a green door.",
        "bite: two teeth, one bad idea.",
        "the v becomes a wound." },
      4, 3 },

    { ACTION_HEAL, "heal",
      { { "#  @", "#+ @", "#  @" },
        { "#+ @", "##+@", "#+ @" },
        { "##+*", "#+ @", "#  @" } },
      { "the chest pours light back in.",
        "heal: plus signs behaving like medicine.",
        "health rises like water in a jar." },
      4, 3 },

    { ACTION_GUARD, "guard",
      { { "[]  b", "[]  b", "[]  b" },
        { "[]- b", "[]  b", "[]  b" },
        { "[]--b", "[]  b", "[]  b" } },
      { "the shield learns the shape of the room.",
        "guard: stand still and mean it.",
        "the wall borrows your patience." },
      4, 3 },

    { ACTION_FLEE, "flee",
      { { "b  @", "b  @", "b  @" },
        { " b @", "b  @", " b @" },
        { "  b@", " b @", "  b@" } },
      { "fear changes direction first.",
        "flee: every frame is one step farther away.",
        "the exit sign learns to buzz." },
      4, 3 },

    { ACTION_TORCH, "torch",
      { { "t  b", "t* b", "t  b" },
        { "t* b", "t**b", "t* b" },
        { "t***", "t**b", "t* b" } },
      { "the flame says the shortest sentence.",
        "torch: one star becomes a warning sign.",
        "light is the wall that moves." },
      4, 3 }
};

// ---------------------------------------------------------------------------
// actionDictionary / actionById: safe access to the catalogue
// baby: one function hands over the whole shelf; the other finds exactly one
// template after checking the number is inside the fence.
// ---------------------------------------------------------------------------
const Action3D *actionDictionary(int *count) {
    if (count != NULL) *count = ACTION_COUNT;   // write the count via pointer
    return actions;                             // hand back the shelf address
}
// WHY count through a pointer: same post-it-note trick as initDictionary.
// ref: K&R 5.2 p.95-96

const Action3D *actionById(int id) {
    if (id < 0 || id >= ACTION_COUNT) return NULL;  // fence first
    return &actions[id];                            // address of the real row
}
// WHY NULL on bad input: the caller checks before drawing, so a bad id is a
// safe empty answer instead of reading outside the array. ref: K&R 5.4 p.102

// ---------------------------------------------------------------------------
// actionLiquidScore: the liquid-inspired leaky integrator
// baby: start with a cup of seed-water. three times, keep 7/10 of the old
// water and add 3/10 of the action's input water. the final height + a tiny
// turn nudge becomes the score.
// REFS: book: Rosen 2.4.3 p.167 (recurrences), 4.5 p.303-305 (hash seed)
// | slides: Lecture 3 Control Flow (accumulator), Lecture 8 Testing
// ---------------------------------------------------------------------------
int actionLiquidScore(const Action3D *a, unsigned seed, int turn) {
    int state = (int)(seed % 997);                 // cup starts 0..996
    int input = (int)((seed >> (a->id * 3)) & 1023); // this action's water
    int step;
    for (step = 0; step < 3; step++)               // three time steps
        state = (state * 7 + input * 3) / 10;      // keep 0.7, add 0.3
    return state + ((turn + a->id * 7) % 17);      // tiny deterministic nudge
}
// the MATH:
//   state_0 = seed mod 997
//   state_{t+1} = floor(0.7 * state_t + 0.3 * input)
// This is a leaky integrator: the 0.7 is the leak that keeps some past, and
// the 0.3 is how much new input enters. integer division keeps it stable.
// It borrows the SHAPE of liquid dynamics, not the learning algorithm.

// ---------------------------------------------------------------------------
// actionChoose: the argmax picker over the liquid scores
// baby: score every action, remember the highest one. same words + same turn
// = same winner, every time.
// ---------------------------------------------------------------------------
int actionChoose(const char *seedText, int turn) {
    unsigned seed = hashWord(seedText) + (unsigned)(turn * 17);
    int bestId = ACTION_SLASH, bestScore = -1, i, sc;
    for (i = 0; i < ACTION_COUNT; i++) {
        sc = actionLiquidScore(&actions[i], seed, turn);
        if (sc > bestScore) { bestScore = sc; bestId = i; }
    }
    return bestId;
}
// WHY turn * 17: 17 is prime, so time shifts the seed without repeating the
// word pattern too soon. same seed + turn is still deterministic.

// combat is narrower on purpose: the player's j key should only choose the
// two fighting moves, never heal/flee/torch. this keeps the game readable.
int actionChooseCombat(const char *seedText, int turn) {
    unsigned seed = hashWord(seedText) + (unsigned)(turn * 17);
    int bestId = ACTION_SLASH, bestScore = -1, i, sc;
    for (i = ACTION_SLASH; i <= ACTION_STAB; i++) {
        sc = actionLiquidScore(&actions[i], seed, turn);
        if (sc > bestScore) { bestScore = sc; bestId = i; }
    }
    return bestId;
}

// ---------------------------------------------------------------------------
// actionForSentence: turn chat words into an action, or -1 for "no action"
// baby: lowercase the sentence, then look for tiny action words. "fight" and
// "attack" go through the combat picker; named actions go straight to their
// template. no match means the conversation stays non-violent.
// ---------------------------------------------------------------------------
int actionForSentence(const char *sentence, int turn) {
    char lower[64];
    int i;
    for (i = 0; sentence[i] != '\0' && i < 63; i++)
        lower[i] = (sentence[i] >= 'A' && sentence[i] <= 'Z')
                 ? sentence[i] + 32 : sentence[i];
    lower[i] = '\0';
    // ASCII capital + 32 = its small twin. ref: K&R 2.9 p.48

    if (strstr(lower, "slash") != NULL) return ACTION_SLASH;
    if (strstr(lower, "stab") != NULL || strstr(lower, "thrust") != NULL)
        return ACTION_STAB;
    if (strstr(lower, "sting") != NULL || strstr(lower, "bee") != NULL)
        return ACTION_STING;
    if (strstr(lower, "bite") != NULL || strstr(lower, "goblin") != NULL)
        return ACTION_BITE;
    if (strstr(lower, "heal") != NULL || strstr(lower, "chest") != NULL)
        return ACTION_HEAL;
    if (strstr(lower, "guard") != NULL || strstr(lower, "block") != NULL)
        return ACTION_GUARD;
    if (strstr(lower, "flee") != NULL || strstr(lower, "run") != NULL)
        return ACTION_FLEE;
    if (strstr(lower, "torch") != NULL || strstr(lower, "fire") != NULL)
        return ACTION_TORCH;
    if (strstr(lower, "attack") != NULL || strstr(lower, "fight") != NULL)
        return actionChooseCombat(sentence, turn);
    return -1;                                      // honest "no action here"
}

// ---------------------------------------------------------------------------
// actionReply: one of the action's three voice lines
// baby: fold the turn number into 0..2, then read the matching phrase-book
// slot. same action + same turn = same line.
// ---------------------------------------------------------------------------
const char *actionReply(int id, int turn) {
    const Action3D *a = actionById(id);
    int pick;
    if (a == NULL) return "the action dictionary is empty.";
    pick = (turn + a->id * 5) % 3;
    if (pick < 0) pick = -pick;                     // C's % can go negative
    return a->replies[pick];
}
// REFS: K&R 5.8 p.113 (arrays of strings); Rosen 4.1.4 p.254 (% 3 picker)

// ---------------------------------------------------------------------------
// actionShow: print the three-frame fight animation
// baby: each frame gets its own little asterisk cinema screen. the reply is
// the caption; the rows are the moving picture.
// REFS: K&R 7.2 p.154 (snprintf formatting); Lecture 10 Strings
// ---------------------------------------------------------------------------
void actionShow(int id, int turn) {
    const Action3D *a = actionById(id);
    char title[46], buf[96];
    int f, r;
    if (a == NULL) {                                // fence: no template, no crash
        panelTop("ACTION ANIMATION");
        panelLine("no such action template.");
        panelBot();
        return;
    }
    snprintf(title, sizeof title, "ACTION ANIMATION - %s", a->name);
    panelTop(title);
    panelLine(actionReply(id, turn));
    panelLine("deterministic liquid-inspired template");
    panelBot();
    for (f = 0; f < 3; f++) {                       // three frames = time
        snprintf(title, sizeof title, "FRAME %d/3 - %s", f + 1, a->name);
        panelTop(title);
        for (r = 0; r < a->height; r++) {
            snprintf(buf, sizeof buf, "       %s", a->frames[f][r]);
            panelLine(buf);
        }
        panelLine("frame = time step; pixels = action");
        panelBot();
    }
}
// WHY all frames print instead of sleeping: terminals scroll, and tests stay
// deterministic. the animation is a flipbook you can inspect one frame at a
// time - no clock, no clearing tricks, no race conditions.
