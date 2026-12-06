// ============================================================================
// scenario.c - THE AGENTIC SCENARIO VIDEO ENGINE
// baby: words go in, an asterisk movie comes out. four little machines:
//   1. the ADAPTER  reads the sentence and picks a situation (dictionary +
//      hash fallback, so ANY words work - "any type of situation")
//   2. the GENERATOR  paints a pseudo-3D scene from pure number theory
//      (hash -> Knuth mixer -> mod arithmetic -> distance-squared ink)
//   3. the CRITIC  scores candidate scenes; the best one wins
//      (GAN-inspired contest, honestly labelled)
//   4. the MORPHER  blends the old scene into the new one with a leaky
//      integrator, so frames FLOW (liquid-inspired, honestly labelled)
// everything is deterministic: same sentence + same turn = same movie.
// REFS: book: K&R 6.3 p.132 (struct dictionary), 5.8 p.113 (string tables),
// 5.7 p.110-112 (2D arrays), 6.6 p.143 (hash), 2.9 p.48 (bit shifts),
// 3.5 p.60 (loops), 4.6 p.83 (static), 7.2 p.154 (snprintf),
// appendix B (strstr, memcpy, memset) | Rosen 2.4.3 p.167 (the recurrence),
// 4.1 p.254 (modular arithmetic), 4.5 p.303-305 (hashing)
// | slides: Lecture 3 Control Flow, Lecture 8 Testing, Lecture 10 Strings,
// IMAPCaster lab (the dictionary table pattern)
// ============================================================================

#include <stdio.h>     // snprintf
#include <string.h>    // strstr, memcpy, memset
#include "scenario.h"  // my own menu
#include "gen.h"       // hashWord: words become seeds
#include "dream.h"     // panelTop, panelLine, panelBot: the asterisk window

// ---------------------------------------------------------------------------
// THE SITUATION DICTIONARY
// baby: a shelf of 8 situation cards. static + const = built once, read-only,
// shared by every caller. each card carries its own trigger words, so the
// adapter is pure DATA lookup - no if-ladder. ref: K&R 6.3 p.132, 4.6 p.83
// ---------------------------------------------------------------------------
static const Scenario3D scenarios[SCEN_COUNT] = {
    { SCEN_BATTLE,  "battle",
      { "fight", "attack", "sword", "hit" },
      "steel answers first.", 14, 3 },
    { SCEN_HEAL,    "healing",
      { "heal", "chest", "potion", "rest" },
      "the light pours back in.", 8, 1 },
    { SCEN_TALK,    "conversation",
      { "hello", "hi", "talk", "chat" },
      "words become weather.", 10, 2 },
    { SCEN_ESCAPE,  "escape",
      { "run", "flee", "escape", "go" },
      "the exit learns your name.", 9, 5 },
    { SCEN_DANGER,  "danger",
      { "bee", "sting", "goblin", "bite" },
      "small wings, sharp math.", 12, 4 },
    { SCEN_MYSTERY, "mystery",
      { "dream", "magic", "secret", "why" },
      "the map dreams back.", 11, 2 },
    { SCEN_EXPLORE, "explore",
      { "map", "walk", "north", "look" },
      "every step redraws the world.", 10, 2 },
    { SCEN_VICTORY, "victory",
      { "win", "gold", "treasure", "done" },
      "the chest opens like a sunrise.", 13, 1 },
};

// ---------------------------------------------------------------------------
// scenarioDictionary / scenarioById: safe access to the catalogue
// baby: one function hands over the whole shelf; the other finds exactly one
// card after checking the number is inside the fence.
// ---------------------------------------------------------------------------
const Scenario3D *scenarioDictionary(int *count) {
    if (count != NULL) *count = SCEN_COUNT;   // write the count via pointer
    return scenarios;                          // hand back the shelf address
}
// WHY count through a pointer: same post-it-note trick as initDictionary and
// actionDictionary. ref: K&R 5.2 p.95-96

const Scenario3D *scenarioById(int id) {
    if (id < 0 || id >= SCEN_COUNT) return NULL;   // fence first
    return &scenarios[id];                          // address of the real row
}
// WHY NULL on bad input: the caller checks before drawing, so a bad id is a
// safe empty answer instead of reading outside the array. ref: K&R 5.4 p.102

// ---------------------------------------------------------------------------
// THE ADAPTER: words -> situation. ANY words.
// baby: listen for each card's trigger words. if nothing matches, the hash
// picks a card anyway - so even nonsense words get a scene. that is the whole
// "adaptive any type of situation" promise: the dictionary tries first, the
// number theory catches everything else.
// REFS: book: K&R appendix B (strstr) | slides: Lecture 10 Strings p.19-24
// ---------------------------------------------------------------------------
const Scenario3D *scenarioForSentence(const char *sentence, unsigned seed) {
    int i, k;
    for (i = 0; i < SCEN_COUNT; i++)               // walk the shelf
        for (k = 0; k < 4; k++)                    // try each trigger word
            if (strstr(sentence, scenarios[i].keys[k]) != NULL)
                return &scenarios[i];              // first matching card wins
    return &scenarios[seed % SCEN_COUNT];          // hash fallback: always one
}
// the MATH: seed % 8 lands in 0..7, always a valid card. same clock
// arithmetic as the phrase tables. ref: Rosen 4.1 p.254

// ---------------------------------------------------------------------------
// THE INK SCALE: one shared brightness alphabet
// baby: ten symbols from empty to solid. a picture is just a grid of
// brightness numbers wearing symbol costumes.
// ---------------------------------------------------------------------------
static const char INK[] = " .:-=+*#%@";   // weight 0..9 -> symbol
// WHY one shared scale: the morpher must turn symbols BACK into numbers to
// blend them, so generator and morpher must agree on the alphabet.
// ref: same palette idea as canvas.c intensityToChar (K&R 1.5 p.15)

static int weightOf(char c) {              // symbol -> number
    int i;
    for (i = 0; i < 10; i++)
        if (INK[i] == c) return i;
    return 0;                              // unknown ink counts as empty
}

static char charOf(int w) {                // number -> symbol (clamped)
    if (w < 0) w = 0;
    if (w > 9) w = 9;
    return INK[w];
}

// ---------------------------------------------------------------------------
// THE GENERATOR: one pseudo-3D frame from pure number theory
// baby: grind the seed with Knuth's magic multiplier, then slice the bits
// into blob positions. each blob is a soft ball of ink: brightest in the
// middle (distance-squared falloff), and NEAR blobs press harder than FAR
// ones - that near/far split is the whole "3D". the conveyor drift makes the
// frame number move every blob sideways, which is the animation.
// REFS: book: K&R 6.6 p.143 (hash), 2.9 p.48 (bit shifts) | Rosen 4.1 p.254
// (mod), 4.5 p.303-305 (hashing) | slides: Lecture 3 Control Flow p.11-16
// ---------------------------------------------------------------------------
static unsigned mixN(unsigned h) { return h * 2654435761u; }  // Knuth mixer

void scenarioGenerate(const Scenario3D *sc, unsigned seed, int frame,
                      char img[SCEN_ROWS][SCEN_COLS]) {
    int i, r, c, dy, dx;
    for (r = 0; r < SCEN_ROWS; r++)                 // fresh blank paper
        for (c = 0; c < SCEN_COLS; c++)
            img[r][c] = ' ';

    for (i = 0; i < sc->density; i++) {             // stamp blob after blob
        unsigned h = mixN(seed + (unsigned)(i * 97));   // each blob: own seed
        int cx  = 2 + (int)(h % (SCEN_COLS - 4));        // column 2..37
        int cy  = 1 + (int)((h >> 8) % (SCEN_ROWS - 2)); // row 1..10
        int rad = 1 + (int)((h >> 16) % 3);              // radius 1..3
        int near = (int)((h >> 24) & 1);                 // 0 far, 1 near
        // the conveyor: the frame number slides the blob sideways, and mod
        // wraps it around like a clock. ref: Rosen 4.1 p.254
        cx = 2 + (cx - 2 + frame * sc->drift) % (SCEN_COLS - 4);

        for (dy = -rad; dy <= rad; dy++)            // walk the blob's box
            for (dx = -rad; dx <= rad; dx++) {
                int d2 = dx * dx + dy * dy;         // distance SQUARED
                int w, rr, cc;
                if (d2 > rad * rad) continue;       // outside the ball
                w = (rad * rad - d2 + 1) * 9 / (rad * rad + 1); // 0..9 ink
                if (near) w += 3;                   // near layer presses harder
                if (w > 9) w = 9;
                rr = cy + dy; cc = cx + dx;
                if (rr < 0 || rr >= SCEN_ROWS || cc < 0 || cc >= SCEN_COLS)
                    continue;                       // the fence, always
                if (w > weightOf(img[rr][cc]))      // brightest ink wins
                    img[rr][cc] = charOf(w);
            }
    }
}
// WHY distance-squared: comparing d2 against rad*rad needs no square root, so
// the whole picture is integers. same trick as the swarm's chase tests.
// WHY "brightest wins": later blobs never dim earlier ones - the picture
// stays stable no matter what order the blobs were stamped in.

// ---------------------------------------------------------------------------
// THE CRITIC: score one candidate scene (the GAN-inspired half)
// baby: a good scene is not empty and not solid soup. the critic counts the
// inked squares, and the closer to the sweet spot (about a quarter of the
// paper), the higher the score. contrast between neighbours adds a bonus.
// HONEST LABEL: this contest is GAN-INSPIRED. a real GAN learns; ours just
// scores three candidates and keeps the winner. no training, no lies.
// ---------------------------------------------------------------------------
int scenarioCritic(const char img[SCEN_ROWS][SCEN_COLS]) {
    int r, c, inked = 0, contrast = 0, score;
    for (r = 0; r < SCEN_ROWS; r++)
        for (c = 0; c < SCEN_COLS; c++) {
            if (img[r][c] != ' ') inked++;
            if (c + 1 < SCEN_COLS && weightOf(img[r][c]) != weightOf(img[r][c + 1]))
                contrast++;                    // an edge: ink changed sideways
        }
    score = 100 - (inked > 120 ? inked - 120 : 120 - inked) / 2;  // sweet spot
    if (score < 0) score = 0;
    return score + contrast / 8;               // a little reward for edges
}
// the MATH: |inked - 120| is the distance from the sweet spot, written
// without abs() so it stays plain integer C. ref: Lecture 3 Control Flow

void scenarioGenerateBest(const Scenario3D *sc, unsigned seed, int frame,
                          char img[SCEN_ROWS][SCEN_COLS]) {
    char cand[SCEN_ROWS][SCEN_COLS];
    int salt, bestScore = -1, bestSalt = 0;
    for (salt = 0; salt < 3; salt++) {         // three candidates enter
        int sc2;
        scenarioGenerate(sc, seed + (unsigned)(salt * 7919), frame, cand);
        sc2 = scenarioCritic(cand);            // the critic judges
        if (sc2 > bestScore) { bestScore = sc2; bestSalt = salt; }
    }
    scenarioGenerate(sc, seed + (unsigned)(bestSalt * 7919), frame, img);
}
// WHY 7919: a prime, so the three candidates are far apart in number space
// and genuinely different pictures. ref: Rosen 4.5 p.303-305

// ---------------------------------------------------------------------------
// THE MORPHER: liquid-inspired frame blending
// baby: two pictures, old and new. step by step, each pixel SLIDES from the
// old brightness to the new one. step 0 = all old, step = steps = all new.
// this is the SAME leaky-integrator shape as actionLiquidScore:
//     state = (old * (steps - step) + new * step) / steps
// only the leak ratio now comes from WHERE we are between the two frames.
// it borrows the SHAPE of liquid dynamics, not the learning algorithm.
// REFS: book: Rosen 2.4.3 p.167 (the recurrence) | slides: Lecture 3 p.8-16
// ---------------------------------------------------------------------------
void scenarioMorph(const char prev[SCEN_ROWS][SCEN_COLS],
                   const char next[SCEN_ROWS][SCEN_COLS],
                   int step, int steps,
                   char out[SCEN_ROWS][SCEN_COLS]) {
    int r, c;
    for (r = 0; r < SCEN_ROWS; r++)
        for (c = 0; c < SCEN_COLS; c++) {
            int wp = weightOf(prev[r][c]);     // old brightness
            int wn = weightOf(next[r][c]);     // new brightness
            int w = (wp * (steps - step) + wn * step) / steps;  // the blend
            out[r][c] = charOf(w);
        }
}
// WHY integer division is fine here: weights are 0..9, so worst case the
// blend is one shade off for one frame - invisible in asterisks, and the
// movie stays perfectly deterministic. ref: K&R 2.9 p.48

// ---------------------------------------------------------------------------
// THE AGENTIC VIDEO: every reply becomes a morphing scene
// baby: read the sentence, pick its situation, grow the best frame, and MORPH
// from the last scene you saw - so the movie is continuous, like an agent
// that remembers what it just showed you. the "static" prev buffer is the
// memory: it survives between calls. ref: K&R 4.6 p.83
// ---------------------------------------------------------------------------
void scenarioVideoShow(const char *sentence, int turn) {
    static char prev[SCEN_ROWS][SCEN_COLS];    // the scene memory
    static int havePrev = 0;                   // 0 = nothing shown yet
    char target[SCEN_ROWS][SCEN_COLS], frame[SCEN_ROWS][SCEN_COLS];
    char row[SCEN_COLS + 1], buf[64], title[48];
    unsigned seed = hashWord(sentence) + (unsigned)(turn * 17);
    const Scenario3D *sc = scenarioForSentence(sentence, seed);
    int f, r, c;

    panelTop("AGENTIC SCENARIO VIDEO");
    snprintf(buf, sizeof buf, "scenario: %s (adaptive pick)", sc->name);
    panelLine(buf);
    snprintf(buf, sizeof buf, "%s", sc->voice);
    panelLine(buf);
    snprintf(buf, sizeof buf, "seed %u, critic picks best of 3", seed % 1000);
    panelLine(buf);

    for (f = 0; f < 3; f++) {                  // three frames = time
        scenarioGenerateBest(sc, seed, f, target);
        if (havePrev)
            scenarioMorph(prev, target, f + 1, 3, frame);  // blend 1/3,2/3,3/3
        else
            memcpy(frame, target, sizeof frame);           // first scene: show

        snprintf(title, sizeof title, "FRAME %d/3 - %s", f + 1, sc->name);
        panelTop(title);
        for (r = 0; r < SCEN_ROWS; r++) {      // copy one row into a string
            for (c = 0; c < SCEN_COLS; c++)
                row[c] = frame[r][c];
            row[SCEN_COLS] = '\0';             // every C string needs its wall
            panelLine(row);
        }
        panelBot();
        memcpy(prev, target, sizeof prev);     // remember for the next reply
    }
    havePrev = 1;
    panelLine("every reply becomes a scene; scenes morph, never jump");
    panelLine("same words + same turn = same movie (hash, not luck)");
    panelBot();
}
// WHY turn * 17: 17 is prime, so time shifts the seed without repeating the
// word pattern too soon. same trick as the action picker. ref: Rosen 4.1 p.254
