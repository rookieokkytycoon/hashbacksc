// ============================================================================
// action.h - THE ACTION DICTIONARY MENU
// baby: a catalogue of tiny fight moves. every move has three ASCII frames,
// three reply lines, and a number-theory picker. the "liquid" part is a
// LEAKY INTEGRATOR, not a real liquid neural network.
// REFS: book: K&R 6.3 p.132 (arrays of structures), 5.8 p.113 (string tables)
// | slides: Lecture 3 Control Flow, Lecture 10 Strings
// ============================================================================

#ifndef ACTION_H    // include-guard lock
#define ACTION_H    // ref: K&R 4.11.1 page 88

// action codes: names instead of magic numbers. ref: K&R 1.4 p.14
#define ACTION_SLASH 0   // a wide sword swing
#define ACTION_STAB  1   // a straight thrust
#define ACTION_STING 2   // bee attack
#define ACTION_BITE  3   // goblin attack
#define ACTION_HEAL  4   // chest magic
#define ACTION_GUARD 5   // hold the ground
#define ACTION_FLEE  6   // run away
#define ACTION_TORCH 7   // scare the swarm
#define ACTION_COUNT 8   // how many templates exist

typedef struct Action3D {
    int id;                     // which action this is (one of the codes above)
    const char *name;           // its short name, e.g. "slash"
    const char *frames[3][3];   // 3 animation frames x 3 rows each
    const char *replies[3];     // 3 short voice lines for the action
    int width, height;          // how big one frame is, in characters
} Action3D;
// WHY frames[3][3]: the first 3 = time (frame 0,1,2), the second 3 = picture
// rows. a stack of pictures in an array is the same pattern as the Sprite
// frame dictionary. ref: K&R 5.7 p.110-112

const Action3D *actionDictionary(int *count); // the whole action catalogue
const Action3D *actionById(int id);           // find one action safely
int  actionLiquidScore(const Action3D *a, unsigned seed, int turn);
                                                // leaky-integrator score
int  actionChoose(const char *seedText, int turn);
                                                // pick ANY action deterministically
int  actionChooseCombat(const char *seedText, int turn);
                                                // pick only SLASH or STAB
int  actionForSentence(const char *sentence, int turn);
                                                // words -> action, or -1
const char *actionReply(int id, int turn);      // one action voice line
void actionShow(int id, int turn);              // draw all 3 animation frames

#endif
