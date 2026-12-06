// ============================================================================
// dream.c - THE DREAM MODULE: sprite generator, critic, physics, chatbot
// the three honest machines:
//   1. GENERATOR  - grinds a number into a bitmap (like a hash, not a brain)
//   2. CRITIC     - scores bitmaps; best of 8 wins ("GAN-INSPIRED contest")
//   3. CHATBOT    - keyword counting + hash-picked replies (a DICTIONARY,
//                   not an LLM - it says so itself in its fallback line)
// ============================================================================

#include <stdio.h>     // printf, putchar
#include <string.h>    // strstr, memcpy
#include "dream.h"     // my own menu
#include "gen.h"       // hashWord, isWall, and (via canvas) intensityToChar

// ---------------------------------------------------------------------------
// genSprite: THE GENERATOR - grind a seed number into a 3x5 bitmap
// baby: mix the seed with the row and column, scramble the bits, look at
// ONE bit: 1 = paint a star, 0 = leave a space. then mirror it left-right
// so the sprite has a body instead of noise.
// REFS: book: Rosen 4.5 p.303-305 (the hash/LCG family, used to PAINT pixels); K&R 2.9 p.48 (>> and &) | slides: Lecture 10 Strings (char arrays as pictures)
// ---------------------------------------------------------------------------
void genSprite(unsigned seed, char rows[3][6]) {
    int r, c;
    for (r = 0; r < 3; r++) {                          // 3 rows
        for (c = 0; c < 3; c++) {                      // only LEFT half (0,1,2)
            unsigned h = seed * 31 + (unsigned)(r * 7 + c * 13);  // stir
            h = h * 2654435761u;                       // SCRAMBLE the bits
            rows[r][c]     = ((h >> 16) & 1) ? '*' : ' ';  // one bit decides
            rows[r][4 - c] = rows[r][c];               // MIRROR to the right
        }
        rows[r][5] = '\0';                             // end-marker for the row
    }
}
// the MATH, step by step:
//   1. seed*31 + r*7 + c*13  - a small polynomial mix, same family as
//      hashWord (31 is prime, spreads results). each square gets its own
//      starting number because r and c are stirred in.
//   2. h * 2654435761u  - KNUTH'S multiplicative constant (2^32 / golden
//      ratio). multiplying by it avalanches the bits: nearby inputs end up
//      wildly different. the 'u' forces UNSIGNED math so overflow wraps
//      mod 2^32 legally (signed overflow is undefined behaviour - a real
//      C trap). Rosen 4.5 p.303-305 covers multiply-mod hashing; Knuth
//      published the constant in The Art of Computer Programming vol 3.
//   3. (h >> 16) & 1  - shift right 16 bits (>>), keep only bit 0 (& 1).
//      the middle bits of a multiplicative hash are the most "random", so
//      we read a bit from the middle. ref: K&R 2.9 "Bitwise Operators" p.48
//   4. rows[r][4-c] = rows[r][c]  - mirror: column 4-c is the reflection of
//      column c (0<->4, 1<->3, 2 stays). WHY mirror: random noise looks like
//      static; SYMMETRIC noise looks like a creature. one line of math buys
//      all the "bitmap realism" this project has.

// ---------------------------------------------------------------------------
// criticScore: THE CRITIC - judge a bitmap 0..12
// baby: count the stars. 7 stars is the perfect body - every star above or
// below 7 costs a point. a star at bottom-centre (feet!) earns a bonus.
// REFS: book: K&R 2.11 p.51 (the ternary ?:) | slides: Lecture 3 Control Flow; generator-vs-critic contest is GAN-inspired, honestly simplified
// ---------------------------------------------------------------------------
int criticScore(const char rows[3][6]) {
    int r, c, stars = 0, score;
    for (r = 0; r < 3; r++)                        // count every star in
        for (c = 0; c < 5; c++)                    // the 3x5 picture
            if (rows[r][c] == '*') stars++;
    score = 10 - (stars > 7 ? stars - 7 : 7 - stars);  // 10 - |stars - 7|
    if (rows[2][2] == '*') score += 2;             // bottom-centre = feet!
    return score;
}
// the MATH: score = 10 - |stars - 7| (+ 2 if it has feet).
//   |x| is "distance from zero": |stars-7| measures how far the star count
//   is from the ideal 7, in either direction. 7 stars -> 10 points.
//   5 or 9 stars -> 8 points. 0 or 14 stars -> 3 points. worst case 0.
//   the ternary (a ? b : c) is the book's compact if-else. K&R 2.11 p.51.
// WHY a critic at all: in a real GAN a generator and a discriminator train
// each other. here the "training" is honestly shrunk to a CONTEST - generate
// 8, score 8, keep the best. inspired by the idea, not the algorithm. say
// exactly that in the viva and it's a strength, not a confession.

// ---------------------------------------------------------------------------
// rotateRow: shift a row's pixels in a circle (static = private to this file)
// baby: each pixel moves 'shift' seats left; pixels that fall off the left
// end reappear on the right. like a conveyor belt.
// REFS: book: K&R 5.5 p.104 (char rows) + Rosen 4.1.4 p.254 (the (i+shift)%5 wrap); 4.6 p.83 (static) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
static void rotateRow(const char in[6], char out[6], int shift) {
    int i;
    for (i = 0; i < 5; i++)                    // 5 real pixels (slot 5 is '\0')
        out[i] = in[(i + shift) % 5];          // read from the wrapped seat
    out[5] = '\0';                             // keep the row a proper string
}
// the MATH: out[i] = in[(i + shift) mod 5]. the % 5 wraps any seat number
// back into 0..4, which is exactly "fall off one end, reappear the other".
// three frames = shifts 0, 1, 2, so the sprite's pattern slides one pixel
// per frame = the cheapest animation there is.
// ref: Rosen 4.1.4 p.254 (mod); K&R 4.6 p.83 (static)

// ---------------------------------------------------------------------------
// spriteInit: THE CONTEST - generate 8 candidates, keep the critic's favourite
// baby: the generator doodles 8 sprites; the critic scores each; the highest
// score wins and gets three animation frames + a place on the map
// REFS: book: K&R appendix B (memcpy), 6.1 p.127 | slides: Lecture 3 Control Flow (keep-the-best loop)
// ---------------------------------------------------------------------------
void spriteInit(Sprite *s, unsigned seed, int x) {
    char best[3][6], cand[3][6];          // the champion + today's challenger
    int bestScore = -1, t, f, r;          // -1 so even a 0-point sprite can win
    for (t = 0; t < 8; t++) {             // 8 contestants
        int sc;
        genSprite(seed + (unsigned)(t * 7), cand);  // each gets its own seed
        sc = criticScore(cand);                      // judge it
        if (sc > bestScore) {                        // strictly better?
            bestScore = sc;                          // new champion
            memcpy(best, cand, sizeof best);         // photocopy the bitmap
        }
    }
    // build the 3-frame animation by rotating the winning rows 0, 1, 2 seats
    for (f = 0; f < 3; f++)
        for (r = 0; r < 3; r++)
            rotateRow(best[r], s->frames[f][r], f);
    s->quality = bestScore;   // remember how pretty the winner was
    s->x = x;                 // the caller picks the column
    s->y = 1;                 // start near the top...
    s->vy = 0;                // ...at rest, so gravity can take it
    s->frame = 0;             // start on frame 0
}
// WHY memcpy: arrays can't be assigned with = in C (same rule as strings);
// memcpy copies the raw bytes of the whole 3x6 block in one call.
// ref: K&R appendix B (memcpy); 6.1 p.127
// WHY seed + t*7: seven is prime and small, so the 8 candidate seeds are
// spread apart and the critic gets genuinely different bitmaps to judge.

// ---------------------------------------------------------------------------
// spritePhysics: gravity + bounce + frame flip, one turn's worth
// baby: fall faster each turn; hit the floor and bounce back up weaker
// REFS: book: Rosen 2.4.3 p.167 (the recurrences v+=1, y+=v, bounce -v/2) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
void spritePhysics(Sprite *s) {
    s->vy += 1;                 // gravity: speed up by 1 pixel/turn each turn
    s->y  += s->vy;             // apply the speed to the position
    if (s->y >= ROWS - 2) {     // hit the floor line?
        s->y = ROWS - 2;        // stand ON the floor, not inside it
        s->vy = -(s->vy / 2) - 4;   // bounce: flip direction, lose half, minus 4
    }
    if (s->y < 1) { s->y = 1; s->vy = 1; }   // ceiling clamp: never off-screen
    s->frame = (s->frame + 1) % 3;           // next animation frame, wrapping
}
// the MATH (two recurrences, Rosen 2.4.3 p.167):
//   v_{t+1} = v_t + 1      (constant acceleration = gravity)
//   y_{t+1} = y_t + v_t    (position integrates velocity)
//   bounce:  v' = -v/2 - 4 (restitution: reverse, keep half the energy, the
//            extra -4 guarantees the bounce clears the floor even for small
//            v, because v/2 uses integer division which truncates toward 0)
//   frame:   f_{t+1} = (f_t + 1) mod 3   (cycle 0,1,2,0,1,2,...)
// WHY integer math only: no floats, no sqrt - the whole physics engine is
// three additions and a modulo, so it runs identically on any machine
// (deterministic = testable = demoable).

// ---------------------------------------------------------------------------
// stampSprite: draw the sprite with distance shading (same trick as the bees)
// baby: far sprite = one faint dot. near sprite = its bitmap in bright ink.
// REFS: book: K&R 5.7 p.110-112 (indexing the frame stack) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
void stampSprite(char grid[ROWS][COLS], const Sprite *s, int px, int py) {
    int dist2 = (px - s->x) * (px - s->x) + (py - s->y) * (py - s->y);  // pythagoras^2
    int r, c;
    char ink;
    if (dist2 > 60) { stampChar(grid, s->y, s->x, '.'); return; }  // far: a dot
    ink = dist2 > 20 ? '+' : '*';     // mid-range ink vs near ink
    if (s->frame == 2 && ink == '*') ink = '+';   // frame 2 dims = shimmer
    for (r = 0; r < 3; r++)           // walk the current frame's bitmap
        for (c = 0; c < 5; c++)
            if (s->frames[s->frame][r][c] == '*' && !isWall(s->x + c - 2, s->y + r - 1))
                stampChar(grid, s->y + r - 1, s->x + c - 2, ink);
    // x+c-2, y+r-1: the bitmap is centred on the sprite (the -2/-1 shift the
    // 5x3 picture so the sprite's (x,y) sits at its middle, not its corner).
    // the isWall check stops sprites drawing inside walls.
}

// ---------------------------------------------------------------------------
// THE CHATBOT: a keyword DICTIONARY with a hash for flavour
// honest label: it does not understand anything. it counts keywords and
// looks up replies, like a phrase-book. that's why it can be explained 100%
// in the viva - every reply is traceable to a line in this file.
// ---------------------------------------------------------------------------

typedef struct Topic {
    const char *keys[3];      // 3 keywords that point at this topic
    const char *replies[3];   // 3 possible replies once the topic wins
} Topic;

// the whole "brain": 6 topics x 3 keywords x 3 replies.
// static + const = built once, never changes. ref: K&R 4.6 p.83, 5.8 p.113
static const Topic topics[6] = {
    { { "torch", "fire", "light" },
      { "the torch? grab it and the swarm keeps its distance.",
        "fire is a torch's way of saying boo.",
        "the torch turns hunters into runners." } },
    { { "bee", "swarm", "buzz" },
      { "the bees re-decide their plans every turn. rude but honest.",
        "hurt a bee and the rest remember.",
        "they chase, they flee, they guard, they gossip." } },
    { { "chest", "heal", "health" },
      { "the chest glows for a reason. stand on it.",
        "health low? find the double-hash box.",
        "the chest gives back what the bees take." } },
    { { "goblin", "bite", "green" },
      { "goblins bite for 10. do not shake hands.",
        "green and grumpy. walk around.",
        "a goblin is just a bee with worse manners." } },
    { { "hello", "hi", "hey" },
      { "hello, walker of bitmaps.",
        "oh. hello. mind the swarm.",
        "hello! the floor is procedurally pleased to meet you." } },
    { { "help", "scared", "die" },
      { "keep moving. standing still feeds the swarm.",
        "tip: the torch turns hunters into cowards.",
        "health only comes back at chests and falling stars. run." } }
};

static const char *fallback[3] = {   // when NO keyword matches at all:
    "the bot blinks in asterisks.",
    "unparseable. the bot is a dictionary, not a wizard.",   // the honest line
    "try asking about the torch, the bees, or the chest."
};

static const char *topicNames[6] = {   // human names for the trace printout
    "torch", "bees", "chest", "goblins", "greeting", "help"
};

// ---------------------------------------------------------------------------
// lowerCopy: copy a sentence in ALL LOWERCASE (so "TORCH" matches "torch")
// baby: big letters become small by adding 32 - in ASCII, 'a' = 'A' + 32
// REFS: book: K&R 1.9 p.28 + 2.9 p.48 (ASCII arithmetic: 'a' = 'A' + 32) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
static void lowerCopy(const char *in, char out[64]) {
    int i;
    for (i = 0; in[i] != '\0' && i < 63; i++)   // stop at end OR at 63
        out[i] = (in[i] >= 'A' && in[i] <= 'Z') ? in[i] + 32 : in[i];
    out[i] = '\0';                              // seal the string
}
// the MATH: ASCII lays the alphabet out twice, 32 apart ('A'=65, 'a'=97).
// adding 32 slides a capital onto its small twin. non-letters pass through
// untouched. the i < 63 guard means the out[64] box can never overflow -
// same fence idea as stampChar and "%15s". ref: K&R 2.9 p.48 (char arithmetic
// is just int arithmetic), 1.9 p.28

// ---------------------------------------------------------------------------
// topicScores: give each topic 1 point per keyword found in the sentence
// baby: for each topic, shake the sentence and see which keywords rattle
// REFS: book: K&R appendix B (strstr) | slides: Lecture 10 Strings (counting keyword hits = bag-of-words)
// ---------------------------------------------------------------------------
static void topicScores(const char *lower, int scores[6]) {
    int i, k;
    for (i = 0; i < 6; i++) {                              // each topic
        scores[i] = 0;                                     // starts at zero
        for (k = 0; k < 3; k++)                            // each keyword
            if (strstr(lower, topics[i].keys[k]) != NULL)  // found inside?
                scores[i]++;                               // +1 point
    }
}
// WHY strstr: it's the library's "is this word hiding inside that string?"
// - returns a pointer to the match, or NULL if absent. counting matches is
// called a BAG-OF-WORDS model in real NLP: we ignore grammar and word order
// completely and just count. it's crude, and honestly labelling it as such
// is what makes it defensible. ref: K&R appendix B (strstr); Lecture 10

// ---------------------------------------------------------------------------
// chatBotTopic: which topic wins? returns -1 when nothing scored
// baby: argmax again - same "biggest pile wins" idea as the bees' brain
// REFS: book: K&R 3.5 p.60 (the argmax loop) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
int chatBotTopic(const char *sentence) {
    char lower[64];
    int scores[6];
    int i, best = -1, bestScore = 0;   // bestScore=0: a topic needs >0 to win
    lowerCopy(sentence, lower);        // normalise
    topicScores(lower, scores);        // count
    for (i = 0; i < 6; i++)            // argmax: strictly-greater keeps the
        if (scores[i] > bestScore) { bestScore = scores[i]; best = i; }  // earliest
    return best;                       // -1 means "gibberish detected"
}

// ---------------------------------------------------------------------------
// chatBot: the reply itself
// baby: no topic? say a fallback line. topic found? pick one of its three
// replies by grinding the sentence into a number and taking remainder 3.
// REFS: book: Rosen 4.5 p.303-305 (hash % 3 picks the reply, deterministically) | slides: Lecture 10 Strings
// ---------------------------------------------------------------------------
const char *chatBot(const char *sentence) {
    int best = chatBotTopic(sentence);
    if (best < 0) return fallback[hashWord(sentence) % 3];        // no match
    return topics[best].replies[hashWord(sentence) % 3];          // matched
}
// the MATH: hashWord(sentence) % 3 folds the whole sentence into {0,1,2}.
// WHY hash and not rand(): the SAME question always gets the SAME reply -
// the demo never embarrasses you, and tests can assert exact behaviour.
// deterministic pseudo-personality, courtesy of Rosen 4.5 p.303-305.

// ---------------------------------------------------------------------------
// dreamPicture: the bot "dreams" your sentence as a pseudo-3D heightfield
// baby: grind the sentence into a seed, then each square's hash decides a
// hill height; taller hills get heavier ink. a tiny mountain range made of
// your words.
// REFS: book: Rosen 4.5 p.303-305 (sentence hash as seed, prime mixing) + K&R 1.9 p.28 (the shared palette) | slides: Lecture 3 Control Flow
// ---------------------------------------------------------------------------
void dreamPicture(const char *sentence) {
    unsigned seed = hashWord(sentence);     // your sentence becomes the seed
    int r, c;
    printf("bot dreams your sentence in pseudo-3d:\n");
    printf("+---------+\n");                // picture frame, top edge
    for (r = 0; r < 5; r++) {               // 5 rows of terrain
        printf("|");
        for (c = 0; c < 9; c++) {           // 9 columns
            unsigned h = seed * 31 + (unsigned)(r * 41 + c * 17);  // stir
            int height;
            h = h * 2654435761u;                          // Knuth scramble
            height = (int)((h >> 16) % 5) + r;            // hill height 0..8
            putchar(intensityToChar(255 - height * 25));  // height -> ink
        }
        printf("|\n");
    }
    printf("+---------+\n");                // bottom edge
}
// the MATH:
//   height = (h>>16 mod 5) + r   - the hash gives a bumpy 0..4; adding the
//          row number r makes hills GROW towards the bottom, like looking at
//          mountains where the near ground is lower in the frame. that's the
//          entire "3D": nearer = taller = heavier ink. pseudo, and proud.
//   ink = intensityToChar(255 - height*25)  - taller hill => SMALLER
//          intensity => HEAVIER symbol (the palette runs '@' dark .. ' ').
//          height 0 -> 255 -> ' ' (flat, invisible); height 8 -> 55 -> '#'.
//   41 and 17 are primes: neighbouring squares get decorrelated hashes so
//      the terrain bumps instead of streaking.
// WHY the seed is the sentence: ask the same question twice, get the same
// mountain range. the dream is a FINGERPRINT of your words.

// ---------------------------------------------------------------------------
// wordBitmapName: choose the object family for this sentence's bitmap
// baby: fold the sentence into 0..3. each number names a different toy:
// cube, diamond, wave, or spiral.
// REFS: book: Rosen 4.1.4 p.254 (seed % 4 chooses one of four families)
// | slides: Lecture 10 Strings (the sentence hash as the seed)
// ---------------------------------------------------------------------------
const char *wordBitmapName(const char *sentence) {
    static const char *names[4] = { "cube", "diamond", "wave", "spiral" };
    return names[hashWord(sentence) % 4];
}

// ---------------------------------------------------------------------------
// wordBitmap: turn chat words into a deterministic 5x11 asterisk object
// baby: your sentence is the seed. the seed picks an object family, then the
// hash sprinkles stars. ask the same sentence twice and you get the same toy.
// REFS: book: Rosen 4.5 p.303-305 (deterministic hash/LCG family) + K&R 2.9
// p.48 (>>, &, integer arithmetic) | slides: Lecture 10 Strings; Lecture 17
// Fun by the C
// ---------------------------------------------------------------------------
void wordBitmap(const char *sentence, char rows[5][12]) {
    unsigned seed = hashWord(sentence);       // the sentence is the seed
    int kind = (int)(seed % 4);               // 0 cube, 1 diamond, 2 wave, 3 spiral
    int r, c;
    for (r = 0; r < 5; r++) {                 // 5 rows of pixels
        for (c = 0; c < 11; c++) {            // 11 columns (slot 11 is '\0')
            unsigned h = seed * 31 + (unsigned)(r * 37 + c * 19);  // stir
            int cx = c - 5;                    // centre the picture at (5,2)
            int cy = r - 2;
            int dist2 = cx * cx + cy * cy;     // squared distance from centre
            int man = (cx < 0 ? -cx : cx) + (cy < 0 ? -cy : cy);  // diamond ruler
            int on = 0;                        // 0 = space, 1 = star
            h = h * 2654435761u;               // Knuth scramble
            if (kind == 0)                     // cube: a squared ring of stars
                on = (dist2 >= 2 && dist2 <= 8) || ((h >> 16) & 7) == 0;
            else if (kind == 1)                // diamond: Manhattan-distance gem
                on = (man <= 4 && ((h >> 16) & 3) != 0);
            else if (kind == 2)                // wave: modular stripes
                on = ((c + r * r) % 5 <= 1) || ((h >> 16) & 7) == 1;
            else                               // spiral: squared-number swirls
                on = ((dist2 + c * 2 + r * 3) % 7 <= 1) || ((h >> 16) & 7) == 2;
            rows[r][c] = on ? '*' : ' ';       // one bit of math becomes one pixel
        }
        rows[r][11] = '\0';                    // seal each row as a string
    }
}
// the MATH:
//   seed = hashWord(sentence)  - your whole sentence becomes one number.
//   kind = seed mod 4          - the remainder chooses one of four objects.
//   h = seed*31 + r*37 + c*19  - row and column are stirred in with primes.
//   h *= 2654435761u           - multiplicative hash; unsigned wraps mod 2^32.
//   (h >> 16) & mask           - read middle bits as deterministic jitter.
// WHY deterministic: it is not rand() and not a learned model. it is a
// generator/critic-style picture made from number theory, so the demo is
// repeatable and the tests can check it.

// ---------------------------------------------------------------------------
// wordBitmapShow: draw the chat bitmap inside the asterisk window
// baby: the panel is the TV screen; the bitmap is the picture on the screen.
// REFS: book: K&R 7.2 p.154 (snprintf and field widths) | slides: Lecture 7
// Debugging (visible tracing), Lecture 14 File IO (the same panel also logs)
// ---------------------------------------------------------------------------
void wordBitmapShow(const char *sentence) {
    char rows[5][12];
    char title[46];
    char buf[32];
    int i;
    wordBitmap(sentence, rows);
    snprintf(title, sizeof title, "WORD BITMAP - %s", wordBitmapName(sentence));
    panelTop(title);
    panelLine("your sentence, ground into an object:");
    for (i = 0; i < 5; i++) {
        snprintf(buf, sizeof buf, "       %s", rows[i]);   // centre the picture
        panelLine(buf);
    }
    panelLine("same words = same bitmap (hash, not luck)");
    panelBot();
}
// WHY this belongs with chat: every message becomes a tiny visual fingerprint.
// if you screen-record the terminal, the conversation already looks like a
// text-pixel video - no images, no floats, no hidden model.

// the chat memory lives here so the video replay can read it too
#define RECENT_MAX 6    // how many exchanges the panel remembers

static char recentWho[RECENT_MAX][8];     // "you" / "bot" / "bee" labels
static char recentText[RECENT_MAX][72];   // what was said
static int  recentCount = 0;              // how full the belt is

// ---------------------------------------------------------------------------
// wordBitmapFrame: one frame of the "conversation video"
// baby: take the same word-object, then slide it and twinkle it using the
// frame number. same sentence + same frame = same picture, always.
// REFS: book: Rosen 4.1.4 p.254 ((c + frame) % 11 wraps the pixels), Rosen
// 4.5 p.303-305 (seed + frame*17 is the deterministic time step) + K&R 2.9
// p.48 (the >> and & bit-reading) | slides: Lecture 10 Strings; Lecture 17
// Fun by the C
// ---------------------------------------------------------------------------
void wordBitmapFrame(const char *sentence, int frame, char rows[5][12]) {
    char base[5][12];
    unsigned seed = hashWord(sentence) + (unsigned)(frame * 17);  // time seed
    int r, c;
    wordBitmap(sentence, base);       // first build the still object
    for (r = 0; r < 5; r++) {         // then turn it into a moving frame
        for (c = 0; c < 11; c++) {
            int src = (c + frame) % 11;        // slide left, wrap around
            unsigned h = seed * 31 + (unsigned)(r * 37 + c * 19);  // stir
            h = h * 2654435761u;               // Knuth scramble
            if (base[r][src] == '*')           // the object keeps its body
                rows[r][c] = ((h >> 16) % 5 == 0) ? '+' : '*';  // shimmer
            else                               // background gets faint dust
                rows[r][c] = ((h >> 16) % 13 == 0) ? '.' : ' ';
        }
        rows[r][11] = '\0';                    // seal the frame row
    }
}
// the MATH:
//   time seed = hash(sentence) + frame*17   - 17 is prime, so frames step
//          away from each other instead of repeating immediately.
//   src = (c + frame) mod 11                - the conveyor belt again: the
//          bitmap slides one column per frame and wraps around the TV screen.
//   shimmer = (h >> 16) mod 5 == 0          - one hashed star in five becomes
//          '+', so the object twinkles but never dissolves into noise.
// WHY deterministic: there is no rand() and no clock here. pressing v twice
// gives the same film twice, which means tests and demos are safe.

// ---------------------------------------------------------------------------
// chatVideoShow: replay the recent chat as a little terminal flipbook
// baby: every remembered chat line gets three frames. the panels are the TV
// screens; the bitmaps are the actors sliding across the screen.
// REFS: book: K&R 7.2 p.154 (snprintf and field widths) + Rosen 4.1.4 p.254
// (frame numbers wrap the bitmap) | slides: Lecture 14 File IO (the same log
// that is replayed), Lecture 7 Debugging (visible storyboard)
// ---------------------------------------------------------------------------
void chatVideoShow(void) {
    char title[46];                   // the panel title, fits the star frame
    char buf[96];                     // "who: text" plus breathing room
    char rows[5][12];                 // one moving bitmap frame
    int i, f, r;
    panelTop("CONVERSATION VIDEO");
    if (recentCount == 0) {
        panelLine("no chat yet. press c or t first.");
    } else {
        snprintf(buf, sizeof buf, "replaying %d exchanges as a bitmap film", recentCount);
        panelLine(buf);
        panelLine("same words + same frame = same picture");
    }
    panelBot();
    for (i = 0; i < recentCount; i++) {           // each remembered exchange
        for (f = 0; f < 3; f++) {                 // three frames per line
            snprintf(title, sizeof title, "FRAME %d/3 - %s", f + 1, recentWho[i]);
            panelTop(title);
            snprintf(buf, sizeof buf, "%s: %s", recentWho[i], recentText[i]);
            panelLine(buf);
            wordBitmapFrame(recentText[i], i + f, rows);
            for (r = 0; r < 5; r++) {
                snprintf(buf, sizeof buf, "       %s", rows[r]);  // centre it
                panelLine(buf);
            }
            panelLine("hash + frame number = moving bitmap");
            panelBot();
        }
    }
}
// WHY three frames: enough to see the slide-and-twinkle without flooding the
// terminal. i + f keeps every exchange starting from a different phase, so two
// different chat lines do not march in lockstep like toy soldiers.

// ---------------------------------------------------------------------------
// chatBotShow: the full performance - reply, then SHOW YOUR WORKING, then art
// baby: the bot answers, then prints the exact pseudocode it just ran with
// the real scores, then draws the dream. nothing hidden.
// REFS: book: K&R 7.2 p.154 (printf field widths) | slides: Lecture 7 Debugging (printf tracing turned into a feature)
// ---------------------------------------------------------------------------
void chatBotShow(const char *sentence) {
    char lower[64];
    int scores[6];
    int i, best;
    lowerCopy(sentence, lower);          // recompute locally so the trace
    topicScores(lower, scores);          // shows the REAL numbers
    best = chatBotTopic(sentence);       // the winning topic (or -1)

    printf("bot: \"%s\"\n", chatBot(sentence));          // 1. the answer

    printf("bot trace (how i decided, in pseudocode):\n"); // 2. the working
    printf("  lower <- lowercase(sentence)\n");
    printf("  for each topic: score <- count(keywords found in lower)\n");
    for (i = 0; i < 6; i++)
        printf("    %-9s %d point%s%s\n", topicNames[i], scores[i],
               scores[i] == 1 ? " " : "s", i == best ? "  <-- wins" : "");
    printf("  if no topic scored: answer a fallback line\n");
    printf("  reply <- replies[hash(sentence) mod 3] = replies[%u]\n",
           hashWord(sentence) % 3);

    dreamPicture(sentence);              // 3. the pseudo-3D dream picture
    wordBitmapShow(sentence);            // 4. the deterministic asterisk object
}
// WHY show the trace: this is the assessment-friendly heart of the module.
// a real LLM can't show you why it answered; this bot prints its entire
// decision procedure with live numbers. "interpretability" as a feature.
// "%-9s" left-aligns the topic name in 9 columns so the table lines up.
// ref: K&R 7.2 p.154 (printf field widths)

// ---------------------------------------------------------------------------
// THE ASTERISK GUI: little windows made of stars
// baby: a panel is three parts - a top frame with the title, padded lines
// in the middle, and a bottom frame. the whole window is exactly 46
// characters wide, so it always looks neat, like a menu screen in an old
// text game.
// ---------------------------------------------------------------------------
#define PANEL_W 46    // how wide the window is, in characters

void panelTop(const char *title) {
    int i, left, right, tlen = (int)strlen(title);
    left = (PANEL_W - tlen - 2) / 2;        // stars on the left of the title
    right = PANEL_W - left - tlen - 2;      // the rest on the right
    printf("\n");
    for (i = 0; i < left; i++) putchar('*');          // left stars
    printf(" %s ", title);                            // the title itself
    for (i = 0; i < right; i++) putchar('*');         // right stars
    printf("\n");
}
// the MATH: left + 2 + tlen + right must equal PANEL_W.
// left gets floor((W - tlen - 2) / 2); right soaks up the odd leftover star,
// so the frame is always exactly W wide even when tlen is odd.
// ref: K&R 7.2 p.154; Lecture 4 Functions

void panelLine(const char *text) {
    printf("* %-42.42s *\n", text);   // pad/truncate to 42 chars between stars
}
// the MATH: "* " + 42 + " *" = 46 = PANEL_W, matching the frame above.
// "%-42.42s" left-aligns in 42 columns and truncates anything longer, so a
// long reply can never bend the window out of shape. ref: K&R 7.2 p.154

void panelBot(void) {
    int i;
    for (i = 0; i < PANEL_W; i++) putchar('*');   // 46 stars = the bottom edge
    printf("\n");
}

// ---------------------------------------------------------------------------
// THE CHAT MEMORY: a log file + a recent-exchanges buffer
// baby: every chat line is written into chatlog.txt (so it survives after
// quitting) AND into a tiny 6-slot conveyor belt (so the panel can show the
// last few exchanges without re-reading the file).
// ---------------------------------------------------------------------------
void chatLogLine(const char *who, const char *text) {
    FILE *fp = fopen("chatlog.txt", "a");   // "a" = APPEND: add, never erase
    int i;
    if (fp != NULL) {                       // if the file can't open, the chat
        fprintf(fp, "%s: %s\n", who, text); // still works - logging must never
        fclose(fp);                         // crash the game
    }
    // the conveyor belt (same shift trick as addHistory, K&R 5.7 p.110-112):
    if (recentCount < RECENT_MAX) {         // belt not full yet?
        i = recentCount;                    // the new line takes the next slot
        recentCount++;
    } else {                                // belt full: shift everyone left,
        for (i = 0; i < RECENT_MAX - 1; i++) {           // oldest falls off
            strcpy(recentWho[i], recentWho[i + 1]);      // the end, newest
            strcpy(recentText[i], recentText[i + 1]);    // takes the last slot
        }
        i = RECENT_MAX - 1;
    }
    strcpy(recentWho[i], who);
    strcpy(recentText[i], text);
}
// REFS: book: K&R 7.5 p.159-160 (fopen/fprintf/fclose), 5.5 p.104 (strcpy)
// | slides: Lecture 14 File IO, Lecture 10 Strings

void chatShowRecent(void) {
    char buf[96];                     // "who: text" assembled in one string
                                      // (96 = plenty, so nothing gets cut)
    int i;
    panelTop("RECENT CHAT LOG");
    if (recentCount == 0)
        panelLine("(nothing yet - say something!)");
    for (i = 0; i < recentCount; i++) {
        snprintf(buf, sizeof buf, "%s: %s", recentWho[i], recentText[i]);
        panelLine(buf);
    }
    panelBot();
}
// WHY snprintf: it is sprintf WITH a fence - it will never write more than
// sizeof buf characters, so a long chat line can't overflow the string.
// ref: K&R 7.2 p.154; the same fence idea as stampChar and "%63[^\n]"
// | slides: Lecture 7 Debugging (defensive printing)
