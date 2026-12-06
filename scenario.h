// ============================================================================
// scenario.h - THE AGENTIC SCENARIO VIDEO MENU
// baby: every chat reply becomes a little asterisk movie. the engine reads
// the words, picks a SITUATION (battle, healing, talking...), GENERATES a
// pseudo-3D bitmap scene from pure number theory, lets a critic pick the
// best candidate (GAN-inspired contest), and MORPHS the frames with a
// liquid-inspired blend so the picture flows instead of jumping.
//
// HONEST LABELS (the opposite of a deepfake - we say what it really is):
//   - "adaptive AI"     = a keyword dictionary + a hash fallback. not an LLM.
//   - "GAN-inspired"    = a generator/critic contest. no training, no learning.
//   - "liquid-inspired" = an integer leaky-integrator blend. no calculus.
//   - "pseudo-3D"       = near/far layers + distance ink. no real 3D maths.
//   - "video"           = printed terminal frames. not an MP4.
//
// REFS: book: K&R 6.3 p.132 (struct dictionary), 5.8 p.113 (string tables),
// 5.7 p.110-112 (2D arrays), 6.6 p.143 (hash), 2.9 p.48 (bit shifts),
// 4.11.1 p.88 (include guard) | Rosen 2.4.3 p.167 (the recurrence),
// 4.1 p.254 (modular arithmetic), 4.5 p.303-305 (hashing)
// | slides: Lecture 3 Control Flow, Lecture 8 Testing, Lecture 10 Strings,
// IMAPCaster lab (the dictionary table pattern)
// ============================================================================

#ifndef SCENARIO_H    // include-guard lock
#define SCENARIO_H    // ref: K&R 4.11.1 page 88

#define SCEN_ROWS 12   // scene height in characters (same as the map)
#define SCEN_COLS 40   // scene width: fits inside the 42-char chat panel
#define SCEN_COUNT 8   // how many situation templates exist

// situation codes: names instead of magic numbers. ref: K&R 1.4 p.14
#define SCEN_BATTLE   0   // swords, hits, attacks
#define SCEN_HEAL     1   // chests, potions, rest
#define SCEN_TALK     2   // hello, chat, words
#define SCEN_ESCAPE   3   // run, flee, go
#define SCEN_DANGER   4   // bees, stings, goblins
#define SCEN_MYSTERY  5   // dreams, magic, secrets
#define SCEN_EXPLORE  6   // map, walk, look
#define SCEN_VICTORY  7   // gold, treasure, winning

typedef struct Scenario3D {
    int id;                 // which situation this is (one of the codes above)
    const char *name;       // its short name, e.g. "battle"
    const char *keys[4];    // trigger words the ADAPTIVE picker listens for
    const char *voice;      // one flavour line it says about the scene
    int density;            // how many ink blobs the GENERATOR stamps
    int drift;              // conveyor speed per frame (the animation motion)
} Scenario3D;
// WHY a struct dictionary: the whole situation catalogue is one static const
// table - data, not code - so new situations are new ROWS, never new logic.
// same pattern as Action3D and the IMAPCaster lab table. ref: K&R 6.3 p.132

const Scenario3D *scenarioDictionary(int *count); // the whole catalogue
const Scenario3D *scenarioById(int id);           // find one safely (fence first)
const Scenario3D *scenarioForSentence(const char *sentence, unsigned seed);
                                                  // words -> situation, ALWAYS
void scenarioGenerate(const Scenario3D *sc, unsigned seed, int frame,
                      char img[SCEN_ROWS][SCEN_COLS]);   // GENERATOR: one frame
int  scenarioCritic(const char img[SCEN_ROWS][SCEN_COLS]); // CRITIC: score it
void scenarioGenerateBest(const Scenario3D *sc, unsigned seed, int frame,
                          char img[SCEN_ROWS][SCEN_COLS]); // GAN-inspired contest
void scenarioMorph(const char prev[SCEN_ROWS][SCEN_COLS],
                   const char next[SCEN_ROWS][SCEN_COLS],
                   int step, int steps,
                   char out[SCEN_ROWS][SCEN_COLS]);  // liquid-inspired blend
void scenarioVideoShow(const char *sentence, int turn);  // the agentic video

#endif
