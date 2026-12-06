// ============================================================================
// dream.h - THE DREAM MODULE MENU
// sprites (bitmap toys with frames + physics) and the chatbot (a keyword
// dictionary with a picture printer). everything here is HONESTLY LABELLED:
// pseudo-3D, not 3D. GAN-inspired contest, not a real GAN. a dictionary,
// not an LLM. the honesty is the point - and a great exam answer.
// REFS: book: K&R 5.7 p.110-112 (the 3D frame array) | slides: Lecture 4 Functions
// ============================================================================

#ifndef DREAM_H    // include-guard lock
#define DREAM_H    // ref: K&R 4.11.1 page 88

#include "canvas.h"   // sprites need ROWS/COLS and the stamp/intensity tools

typedef struct Sprite {
    char frames[3][3][6];  // THE FRAME DICTIONARY: 3 animation frames, each a
                           // 3-row picture, each row 5 chars + '\0' = 6.
                           // a 3D array = a stack of pictures. ref: K&R 5.7
    int x, y;              // where the sprite floats on the map
    int vy;                // vertical VELOCITY (pixels per turn) for gravity
    int frame;             // which of the 3 frames is showing right now
    int quality;           // the critic's score for its chosen bitmap
} Sprite;

void spriteInit(Sprite *s, unsigned seed, int x);        // build via contest
void genSprite(unsigned seed, char rows[3][6]);          // GENERATOR: one bitmap
int  criticScore(const char rows[3][6]);                 // CRITIC: score it 0-12
void spritePhysics(Sprite *s);                           // gravity + bounce
void stampSprite(char grid[ROWS][COLS], const Sprite *s, int px, int py);
const char *chatBot(const char *sentence);               // ask the bot
int  chatBotTopic(const char *sentence);                 // which topic won?
void dreamPicture(const char *sentence);                 // draw the "dream"
void chatBotShow(const char *sentence);                  // reply + trace + art

// the word bitmap: every chat sentence becomes a deterministic asterisk
// object. same words = same picture, because the seed is the sentence hash.
void wordBitmap(const char *sentence, char rows[5][12]); // build the bitmap
void wordBitmapFrame(const char *sentence, int frame, char rows[5][12]); // one moving frame
const char *wordBitmapName(const char *sentence);        // cube/diamond/wave/spiral
void wordBitmapShow(const char *sentence);               // draw it inside stars
void chatVideoShow(void);                                // replay chat as a bitmap film

// the asterisk GUI: a little window made of stars, so chat feels like a
// text-based game screen instead of a plain terminal
void panelTop(const char *title);                        // frame top + title
void panelLine(const char *text);                        // one padded line
void panelBot(void);                                     // frame bottom

// the chat memory: a running log file + a small recent-exchanges buffer
void chatLogLine(const char *who, const char *text);     // remember one line
void chatShowRecent(void);                               // show recent exchanges

#endif
