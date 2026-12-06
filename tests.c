// ============================================================================
// tests.c - THE PROOF: 80 checks that the machine actually works
// baby: before i show anyone the game, a robot pokes every part - normal
// cases, edge cases, and deliberately BROKEN cases - and shouts PASS or FAIL.
// the three families (normal / boundary / invalid) are straight from the
// testing lecture. ref: Lecture 8 Testing
// ============================================================================

#include <stdio.h>     // printf
#include <string.h>    // strcmp, strstr
#include "canvas.h"    // the modules under test:
#include "gen.h"       // paper, paint machine, player, bees,
#include "player.h"    // catalogue, dreams. (saveio is exercised
#include "swarm.h"     // by playing the game - it needs real files)
#include "objects.h"
#include "dream.h"
#include "saveio.h"   // family 9 exercises save/load/history with real files
#include "action.h"   // family 13 proves action templates + liquid picker
#include "scenario.h" // family 14 proves the adaptive scenario video engine

static int failures = 0;   // the scoreboard: how many checks have failed
                           // static = private to this file. K&R 4.6 p.83

// check: the tiny referee - print PASS or FAIL, tally the failures
static void check(const char *name, int ok) {
    printf("%-40s %s\n", name, ok ? "PASS" : "FAIL");   // %-40s lines the
    if (!ok) failures++;                                // columns up neatly
}

int main(void) {
    char grid[ROWS][COLS];

    // ---- family 1: the fence (stampChar) ----------------------------------
    // REFS: book: K&R 3.3 p.55 (the fence's && chain) | slides: Lecture 8 Testing (normal / boundary / invalid families)
    // normal, boundary, invalid - one of each
    wipeCanvas(grid);
    stampChar(grid, ROWS - 1, COLS - 1, '@');
    check("stamp at last square works", grid[ROWS - 1][COLS - 1] == '@');
    // normal: the very last legal square (11,39) must accept a stamp
    stampChar(grid, -1, -1, 'X');
    check("stamp at -1,-1 refused (boundary)", grid[0][0] == ' ');
    // boundary: -1 is JUST outside; the fence must refuse it (and (0,0)
    // must still be blank, proving nothing leaked)
    stampChar(grid, ROWS, COLS, 'X');
    check("stamp at ROWS,COLS refused (invalid)", grid[ROWS - 1][COLS - 1] == '@');
    // invalid: 12,40 is past the end; the earlier '@' must be untouched

    // ---- family 2: the shading machine (intensityToChar) ------------------
    // REFS: book: K&R 1.9 p.28 (palette indexing) | slides: Lecture 8 Testing (clamps = invalid cases)
    check("intensity 0 -> '@'", intensityToChar(0) == '@');       // darkest
    check("intensity 255 -> ' '", intensityToChar(255) == ' ');   // lightest
    check("intensity -50 clamped (invalid)", intensityToChar(-50) == '@');
    check("intensity 999 clamped (invalid)", intensityToChar(999) == ' ');
    // the clamps must catch BOTH directions of nonsense input

    // ---- family 3: health via pointers (player.c) -------------------------
    // REFS: book: K&R 5.2 p.95-96 (pointers) | slides: Lecture 8 Testing
    {
        int hp = 30;
        damageHealth(&hp, 10);
        check("damage via pointer: 30 -> 20", hp == 20);
        // proves the post-it-note trick really changed OUR variable
        damageHealth(&hp, 50);
        check("damage clamps at 0 (boundary)", hp == 0);          // floor
        healHealth(&hp, 200);
        check("heal clamps at 100 (invalid)", hp == 100);         // ceiling
    }

    // ---- family 4: the wall math (isWall) ---------------------------------
    // REFS: book: Rosen 4.1.4 p.254 (mod) | slides: Lecture 8 Testing (hand-checked arithmetic pinned forever)
    check("corner (0,0) is wall", isWall(0, 0) == 1);                 // edge
    check("corner (COLS-1,ROWS-1) is wall", isWall(COLS - 1, ROWS - 1) == 1);
    check("(5,5) is floor", isWall(5, 5) == 0);
    // (5,5): 5*5=25, and 25 % 13 = 12, not 0 -> floor. arithmetic checked
    // by hand, then pinned here forever.
    check("pillar column keeps pillars", isWall(13, 3) == 1);
    // (13,3): 39 % 13 = 0 -> pillar, and 3 % 5 != 0 -> not a doorway.
    check("doorway at (13,5) is floor", isWall(13, 5) == 0);
    // (13,5): 65 % 13 = 0 BUT 5 % 5 = 0 -> doorway carved. this pair pins
    // the prison-corridor fix: columns 13/26 must open every 5th row.
    {
        int x, y, solid = 0;
        for (x = 1; x < COLS - 1; x++) {          // every interior column
            int open = 0;
            for (y = 1; y < ROWS - 1; y++)        // needs >= 1 open square
                if (!isWall(x, y)) open = 1;
            if (!open) solid++;
        }
        check("no solid wall columns (map connected)", solid == 0);
    }

    // ---- family 5: the hash (hashWord) ------------------------------------
    // REFS: book: K&R 6.6 p.143 (the hash) | slides: Lecture 8 Testing (determinism property)
    check("hash deterministic", hashWord("bee") == hashWord("bee"));
    check("hash differs per word", hashWord("bee") != hashWord("ant"));
    // determinism is the whole point: sprites, chatbot and the game seed
    // all stand on this property (K&R 6.6 p.143 hash)

    // ---- family 6: the catalogue (objects.c) ------------------------------
    // REFS: book: K&R 6.6 p.143 (lookup) | slides: Lecture 8 Testing + IMAPCaster lab
    {
        Dictionary3D dict[8];
        int count = 0, i;
        initDictionary(dict, &count);
        check("dictionary has entries", count > 0);
        for (i = 0; i < count; i++) {
            Dictionary3D *hit = lookupObject(dict, count, dict[i].x, dict[i].y);
            if (i == 0) check("lookup finds object at its x,y", hit != NULL);
        }
        check("lookup returns NULL off-object", lookupObject(dict, count, 1, 1) == NULL);
        // empty square -> the empty address, not a crash
    }

    // ---- family 7: the bee brain (swarm.c) --------------------------------
    // REFS: book: Rosen 4.5 p.303-305 | slides: Lecture 8 Testing (each check pins one scoring rule) + Lecture 3 Control Flow
    // each check pins one SCORING RULE from npcChooseGoal, so nobody can
    // "fix" the numbers later and silently change the game's personality
    {
        Npc b;
        npcInit(&b, 10, 10, 0);   // a fresh angry bee at (10,10)

        check("close player -> GOAL_CHASE",
              npcChooseGoal(&b, 12, 10, 0) == GOAL_CHASE);
        // player 2 away: dist2=4 <= 25 -> chase 2+2+1(angry)=5, wins outright

        check("torch nearby -> GOAL_FLEE",
              npcChooseGoal(&b, 12, 10, 1) == GOAL_FLEE);
        // same setup + torch: flee 0+6=6 beats chase 5. the 6>5 inequality,
        // pinned in a test.

        b.health = 10;
        check("hurt bee -> GOAL_FLEE",
              npcChooseGoal(&b, 12, 10, 0) == GOAL_FLEE);
        // health 10 < 15: flee 6 again. wounds override hunger.
        b.health = 30;

        b.mood = 1;   // make it a coward
        check("mid-range player, coward -> GOAL_GUARD",
              npcChooseGoal(&b, 18, 10, 0) == GOAL_GUARD);
        // dist2 = 8^2 = 64: too far for chase (>25), close enough for guard
        // (<= 100 -> +3). chase=2, flee=1(coward), guard=3, wander=1 -> guard

        b.mood = 2;   // make it lazy
        check("far player, wanderer -> GOAL_WANDER",
              npcChooseGoal(&b, 35, 10, 0) == GOAL_WANDER);
        // dist2 = 625 > 100: wander 1+1+2(lazy)=4 beats chase 2.

        npcThink(&b, 35, 10, 0);
        check("talk is deterministic",
              npcTalk(&b, 7) == npcTalk(&b, 7));      // same turn = same line
        check("talk never returns NULL", npcTalk(&b, 0) != NULL);
        check("goal has a name", npcGoalName(GOAL_CHASE) != NULL);
    }

    // ---- family 8: the dream module (dream.c) -----------------------------
    // REFS: book: Rosen 4.5 p.303-305 + 2.4.3 p.167 | slides: Lecture 8 Testing
    {
        Sprite sp;
        char r1[3][6], r2[3][6];
        int sc;

        genSprite(42, r1);
        genSprite(42, r2);
        check("sprite generator deterministic", strcmp(r1[0], r2[0]) == 0 && strcmp(r1[2], r2[2]) == 0);
        check("sprite is mirror symmetric", r1[1][0] == r1[1][4] && r1[0][1] == r1[0][3]);
        // the mirror line (rows[r][4-c] = rows[r][c]) made TESTABLE
        genSprite(7, r2);
        check("different seed = different bitmap", strcmp(r1[0], r2[0]) != 0 || strcmp(r1[1], r2[1]) != 0);

        sc = criticScore(r1);
        check("critic score in range 0..12", sc >= 0 && sc <= 12);
        // 10 - |stars-7| can dip to 10-15 = -5 on paper... but a 3x5 bitmap
        // holds at most 15 stars and the mirror forces column pairs, so the
        // real range stays inside 0..12; this test guards that claim.

        spriteInit(&sp, 99, 10);
        sp.y = ROWS - 3;   // park it just above the floor
        sp.vy = 3;         // falling
        spritePhysics(&sp);
        check("physics: floor bounce flips speed up", sp.vy < 0);
        // vy = -(3+1)/2 - 4 = -6: the bounce math, verified by execution

        check("chat routes 'torch' to torch topic", strstr(chatBot("where is the torch?"), "torch") != NULL);
        check("chat routes 'hello' to greeting", strstr(chatBot("hello there"), "hello") != NULL);
        check("chat routes 'goblin' to goblin topic", strstr(chatBot("is the goblin nice"), "goblin") != NULL);
        check("chat is deterministic", chatBot("tell me about the bees") == chatBot("tell me about the bees"));
        check("chat survives gibberish (fallback)", chatBot("zzzqqq") != NULL);

        check("tracer: torch sentence -> topic 0", chatBotTopic("where is the torch?") == 0);
        check("tracer: goblin sentence -> topic 3", chatBotTopic("is the goblin nice") == 3);
        check("tracer: gibberish -> -1 (honest)", chatBotTopic("zzzqqq") == -1);
        dreamPicture("test the dream picture");   // smoke test: it must not
                                                  // crash, whatever it draws
    }

    // ---- family 9: the filing cabinet + history tape (saveio.c) ------------
    // REFS: book: K&R 7.5 p.159-160 (file access), 5.7 p.110-112 (arrays of strings)
    // | slides: Lecture 14 File IO, Lecture 8 Testing
    // baby: family 9 proves the R3 features work end-to-end: we really write a
    // file, mess up the world, load it back, and check every number came home
    {
        char h[10][32] = {{0}};                      // a fresh history tape
        Player p1, p2;                               // the world before + after
        Npc s1[2], s2[2];
        Dictionary3D d1[DICT_MAX], d2[DICT_MAX];
        int dc1 = 0, dc2 = 0;

        addHistory(h, "north");
        addHistory(h, "attack");
        check("history keeps newest in last slot", strcmp(h[9], "attack") == 0);
        check("history shifts older entries left", strcmp(h[8], "north") == 0);
        // the conveyor belt: "north" was pushed from slot 9 to slot 8

        playerInit(&p1, 3, 4, 77); p1.torch = 1;     // build a world to save
        npcInit(&s1[0], 9, 9, 0); npcInit(&s1[1], 12, 8, 2);
        s1[0].health = 7;                            // a wounded bee
        initDictionary(d1, &dc1);
        check("save file written", saveGame(&p1, s1, 2, d1, dc1) == 1);

        playerInit(&p2, 0, 0, 1);                    // now MESS UP the world
        npcInit(&s2[0], 0, 0, 0); npcInit(&s2[1], 0, 0, 0);
        initDictionary(d2, &dc2);
        d2[0].alive = 0;                             // chest "used up"
        check("load reads the file back", loadGame(&p2, s2, 2, d2, dc2) == 1);
        check("load restores player", p2.x == 3 && p2.y == 4 && p2.health == 77 && p2.torch == 1);
        check("load restores bees", s2[0].x == 9 && s2[0].health == 7 && s2[1].mood == 2);
        check("load restores objects", d2[0].x == d1[0].x && d2[0].alive == d1[0].alive);
        // every number that was saved must come back through the load
    }

    // ---- family 10: the chat gui + npc conversation (dream.c, swarm.c) ------
    // REFS: book: K&R 7.2 p.154 (printf field widths), appendix B (strstr)
    // | slides: Lecture 7 Debugging, Lecture 10 Strings, Lecture 8 Testing
    {
        Npc bee;
        const char *r;
        npcInit(&bee, 5, 5, 0);
        r = npcReply(&bee, "i have a torch", 3);       // torch word = panic
        check("npc panics at torch talk", strstr(r, "torch") != NULL || strstr(r, "fire") != NULL);
        check("npc normal reply never NULL", npcReply(&bee, "nice weather", 3) != NULL);
        check("npc reply deterministic", npcReply(&bee, "hello bee", 4) == npcReply(&bee, "hello bee", 4));
        check("mood has a name", npcMoodName(0) != NULL && npcMoodName(2) != NULL);
        check("angry mood named", strcmp(npcMoodName(0), "angry") == 0);
        panelTop("SMOKE"); panelLine("panel line test"); panelBot();  // smoke: no crash
        chatLogLine("test", "chat log write test");                   // smoke: writes chatlog.txt
        chatShowRecent();                                             // smoke: shows the buffer
    }

    // ---- family 11: word bitmaps (deterministic generative chat art) -------
    // REFS: book: Rosen 4.5 p.303-305 (deterministic hashing), 4.1.4 p.254
    // (mod picks the object family) | slides: Lecture 8 Testing, Lecture 10
    {
        char b1[5][12], b2[5][12], b3[5][12];
        int i, stars = 0;
        wordBitmap("hello bee", b1);
        wordBitmap("hello bee", b2);
        wordBitmap("torch torch", b3);
        check("word bitmap deterministic", memcmp(b1, b2, sizeof b1) == 0);
        check("word bitmap changes per sentence", memcmp(b1, b3, sizeof b1) != 0);
        check("word bitmap rows sealed", strlen(b1[0]) == 11 && strlen(b1[4]) == 11);
        for (i = 0; i < 5; i++) {
            const char *p;
            for (p = b1[i]; *p != '\0'; p++)
                if (*p == '*') stars++;
        }
        check("word bitmap has stars", stars > 0);
        check("bitmap object has a name", wordBitmapName("hello bee") != NULL);
        check("bitmap object name deterministic", wordBitmapName("hello bee") == wordBitmapName("hello bee"));
        wordBitmapShow("hello bee");                               // smoke: draws
    }

    // ---- family 12: conversation video (moving chat bitmaps) ---------------
    // REFS: book: Rosen 4.1.4 p.254 (mod wraps the pixels), 4.5 p.303-305
    // (deterministic time seed) | slides: Lecture 8 Testing, Lecture 17
    {
        char f0a[5][12], f0b[5][12], f1[5][12], other[5][12];
        int i, valid = 1, ink = 0;
        wordBitmapFrame("hello bee", 0, f0a);
        wordBitmapFrame("hello bee", 0, f0b);
        wordBitmapFrame("hello bee", 1, f1);
        wordBitmapFrame("torch torch", 0, other);
        check("video frame deterministic", memcmp(f0a, f0b, sizeof f0a) == 0);
        check("video frame moves over time", memcmp(f0a, f1, sizeof f0a) != 0);
        check("video sentence changes frame", memcmp(f0a, other, sizeof f0a) != 0);
        check("video frame rows sealed", strlen(f0a[0]) == 11 && strlen(f0a[4]) == 11);
        for (i = 0; i < 5; i++) {
            const char *p;
            for (p = f0a[i]; *p != '\0'; p++) {
                if (*p != '*' && *p != '+' && *p != '.' && *p != ' ') valid = 0;
                if (*p != ' ') ink++;
            }
        }
        check("video pixels use text palette", valid == 1);
        check("video frame has visible ink", ink > 0);
        chatVideoShow();                               // smoke: replay must not crash
    }

    // ---- family 13: action dictionary + liquid-inspired animation picker ----
    // REFS: book: K&R 6.3 p.132 (struct dictionary), 5.8 p.113 (string tables)
    // | slides: Lecture 8 Testing, Lecture 3 Control Flow, Lecture 10 Strings
    {
        int count = -1;
        Dictionary3D molds[DICT_MAX];
        int dcount = 0, i, r, c, moldsOk = 1;
        const Action3D *adict = actionDictionary(&count);
        check("action dictionary has 8 templates", count == ACTION_COUNT);
        initDictionary(molds, &dcount);
        for (i = 4; i < dcount && moldsOk; i++)         // slots 4..11 = molds
            for (r = 0; r < molds[i].height && moldsOk; r++)
                for (c = 0; c < molds[i].width && moldsOk; c++)
                    if (isWall(molds[i].x + c, molds[i].y + r)) moldsOk = 0;
        check("action molds stand on floor", moldsOk == 1);
        check("action id fence refuses outside ids",
              actionById(-1) == NULL && actionById(ACTION_COUNT) == NULL);
        check("combat picker deterministic",
              actionChooseCombat("player attack", 0) == actionChooseCombat("player attack", 0));
        check("combat picker stays slash/stab",
              actionChooseCombat("player attack", 0) == ACTION_SLASH ||
              actionChooseCombat("player attack", 0) == ACTION_STAB);
        check("sentence maps to action templates",
              actionForSentence("please slash", 0) == ACTION_SLASH &&
              actionForSentence("bee sting", 0) == ACTION_STING &&
              actionForSentence("nice weather", 0) == -1);
        check("action reply deterministic",
              actionReply(ACTION_STING, 2) == actionReply(ACTION_STING, 2));
        actionShow(ACTION_SLASH, 0);                // smoke: draw the flipbook
        (void)adict;                                 // dictionary pointer was used
    }

    // ---- family 14: the scenario engine (adaptive agentic video) -----------
    // baby: prove the situation dictionary, the number-theory generator and
    // the liquid morph all behave. REFS: Lecture 8 Testing | K&R 6.3 p.132,
    // 5.4 p.102 | Rosen 4.1 p.254, 2.4.3 p.167
    {
        int scount = -1, ok;
        char a[SCEN_ROWS][SCEN_COLS], b[SCEN_ROWS][SCEN_COLS];
        char m[SCEN_ROWS][SCEN_COLS];
        const Scenario3D *sd = scenarioDictionary(&scount);
        check("scenario dictionary has 8 templates", scount == SCEN_COUNT);
        check("scenario id fence refuses outside ids",
              scenarioById(-1) == NULL && scenarioById(SCEN_COUNT) == NULL);
        check("keywords pick the matching scenario",
              scenarioForSentence("i attack the goblin", 1)->id == SCEN_BATTLE &&
              scenarioForSentence("please heal me", 1)->id == SCEN_HEAL);
        check("unknown words still get a scenario (adaptive)",
              scenarioForSentence("xyzzy nothing matches", 1) != NULL);
        scenarioGenerateBest(sd, hashWord("hello there"), 0, a);
        scenarioGenerateBest(sd, hashWord("hello there"), 0, b);
        ok = memcmp(a, b, sizeof a) == 0;
        check("scenario generator deterministic", ok);
        scenarioMorph(a, b, 3, 3, m);   // step == steps: fully the new frame
        ok = memcmp(m, b, sizeof m) == 0;
        check("liquid morph lands exactly on target", ok);
        scenarioVideoShow("the goblin attacks", 1);  // smoke: draw the movie
    }

    printf("%s\n", failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return failures == 0 ? 0 : 1;   // exit code 1 if anything failed, so
}                                   // scripts/marker can detect failure too
