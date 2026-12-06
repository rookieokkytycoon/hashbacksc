// ============================================================================
// game.c - THE MAIN LOOP: where all the machines meet
// baby: the game is a wind-up toy. every turn: wipe the paper, paint the
// world, let everything move one step, show it, ask what you want, repeat.
// ref: Lecture 3 Control Flow (the while-loop game loop); K&R 1.5 p.15
// ============================================================================

#include <stdio.h>     // printf, scanf
#include <stdlib.h>    // rand, srand
#include <string.h>    // strcmp
#include "canvas.h"    // the paper
#include "gen.h"       // the paint machine
#include "player.h"    // you
#include "swarm.h"     // the bees
#include "objects.h"   // the toy catalogue
#include "saveio.h"    // the filing cabinet
#include "dream.h"     // sprites + chatbot
#include "action.h"    // action dictionary + fight flipbooks
#include "scenario.h"  // the agentic scenario video: every reply -> a scene
// WHY so many includes: one .h per module = the "menu" pattern from
// K&R 4.5 p.81-82. each file only sees the menus it actually orders from.

#define NPC_COUNT 6     // six bees   (one name, one place to change)
#define STAR_COUNT 3    // three falling stars

int main(void) {
    char grid[ROWS][COLS];              // the paper: 12x40 characters
    Player player;                      // you
    Npc swarm[NPC_COUNT];               // the six bees
    Sprite stars[STAR_COUNT];           // the three falling stars
    Dictionary3D dict[DICT_MAX];      // the expanded toy + action catalogue
    int dcount = 0;                     // how many toys are actually in it
    char hist[10][32] = {{0}};          // the history tape, starts empty
    int frame = 0, running = 1;         // frame = floor shimmer; running = loop
    int turn = 0;                       // which turn we're on
    int i, adj, dmg;                    // scratch: loop counter, bee tally, damage
    char cmd;                           // the key you press

    srand(hashWord("bitscene"));        // seed rand() from MY hash, not the
    // clock. WHY: the demo then plays out IDENTICALLY every run - the
    // examiner sees exactly what i saw, and tests stay possible.
    // (deterministic seeding; the hash itself is K&R 6.6 p.143)

    playerInit(&player, 2, 2, 100);     // you start at (2,2) with 100 hp
    initDictionary(dict, &dcount);      // fill the catalogue (chest, goblins...)
    for (i = 0; i < NPC_COUNT; i++)     // build the six bees in a row:
        npcInit(&swarm[i], 8 + i * 4, 5 + (i % 3), i % 3);
    // the MATH: bee i starts at x = 8+4i (8,12,16,20,24,28 - spaced 4 apart),
    // y = 5 + (i mod 3) (rows 5,6,7,5,6,7 - a little zigzag), mood = i mod 3
    // so the six bees cycle angry, coward, lazy, angry, coward, lazy.
    // mod 3 keeps every value inside the valid mood set {0,1,2}.
    for (i = 0; i < STAR_COUNT; i++)    // build the three stars, each with
        spriteInit(&stars[i], hashWord("star") + (unsigned)(i * 13), 8 + i * 11);
    // its own seed (i*13 spreads them) and its own column (8, 19, 30)

    printf("BitScene adventure. w/a/s/d=move j=attack t=npc-chat c=chat v=video o=save l=load h=history q=quit\n");
    printf("(chats stay open until /quit; attacks and action words play deterministic flipbooks)\n");

    while (running) {                   // THE LOOP: repeat until 'q' or death

        // ----- STEP 1: PAINT THE WORLD -------------------------------------
        // REFS: book: K&R 5.7 p.110-112 (the 2D grid) | slides: Lecture 3 Control Flow (nested loops)
        wipeCanvas(grid);               // fresh blank paper
        {
            int r, c;
            for (r = 0; r < ROWS; r++)              // every square:
                for (c = 0; c < COLS; c++)
                    if (isWall(c, r)) stampChar(grid, r, c, '#');         // wall?
                    else              stampChar(grid, r, c, floorChar(c, r, frame));
                    // NOTE the swap: isWall(x, y) takes (column, row), but the
                    // grid is indexed grid[row][col] - so c goes first in
                    // isWall, r goes first in grid. mixing these up is THE
                    // classic 2D-array bug. ref: K&R 5.7 p.110-112
        }

        // ----- STEP 2: STAMP THE TOYS, CHECK WHAT YOU'RE STANDING ON -------
        // REFS: book: K&R 5.5 p.104 (strcmp), 6.3 p.132 (struct table) | slides: Lecture 10 Strings, IMAPCaster lab
        for (i = 0; i < dcount; i++)
            stampObject(grid, &dict[i]);

        {
            Dictionary3D *hit = lookupObject(dict, dcount, player.x, player.y);
            if (hit != NULL) {                      // standing on a toy?
                if (strcmp(hit->relation, "heal") == 0) {         // strcmp==0
                    actionShow(ACTION_HEAL, turn);                 // chest flipbook
                    healHealth(&player.health, hit->effect);      // means the
                    printf("The chest heals you (+%d).\n", hit->effect); // words
                } else if (strcmp(hit->relation, "bite") == 0) {  // MATCH
                    actionShow(ACTION_BITE, turn);                 // goblin bite
                    damageHealth(&player.health, hit->effect);
                    printf("A goblin bites you (-%d).\n", hit->effect);
                } else if (strcmp(hit->relation, "torch") == 0) {
                    actionShow(ACTION_TORCH, turn);                // torch flare
                    player.torch = 1;
                    printf("You pick up the torch. The swarm fears it!\n");
                } else if (strcmp(hit->relation, "action") == 0) {
                    actionShow(hit->effect, turn);                 // replay mold
                    printf("The %s burns its action into your memory.\n", hit->word);
                }
                hit->alive = 0;    // any toy you touch gets used up
            }
        }
        // WHY the relation is a STRING ("heal"/"bite"/"torch"): the catalogue
        // stays data-driven - adding a new toy never touches this if-chain,
        // you just add a new word. ref: Lecture 10 Strings (strcmp)

        // ----- STEP 3: THE BEES THINK AND MOVE -----------------------------
        // REFS: book: Rosen 2.4.3 p.167 (the urge recurrence) | slides: Lecture 3 Control Flow (FSM re-decided every turn)
        for (i = 0; i < NPC_COUNT; i++) {
            npcThink(&swarm[i], player.x, player.y, player.torch); // re-decide
            npcMove(&swarm[i]);                                     // then step
        }
        // the agentic beat: THINK (score plans, pick one) comes before MOVE
        // (urge meter). the torch flag is passed in fresh every turn, so
        // picking it up scares the swarm on the very next frame.

        // ----- STEP 4: SWARM DAMAGE ----------------------------------------
        // REFS: book: K&R 3.3 p.55 | slides: Lecture 3 Control Flow (accumulator -> damage formula)
        adj = npcCountAdjacent(swarm, NPC_COUNT, player.x, player.y);
        if (adj > 0) {                          // any bee touching you?
            dmg = 5 * adj;                      // 5 damage PER bee
            actionShow(ACTION_STING, turn);      // the sting flipbook
            damageHealth(&player.health, dmg);
            printf("The swarm stings you for %d (5 x %d bees)!\n", dmg, adj);
        }
        // the MATH: linear scaling - dmg = 5 * adj. one bee stings for 5,
        // three bees for 15. surrounding the player is genuinely dangerous,
        // which is what makes it a SWARM and not six separate monsters.

        // ----- STEP 5: THE STARS FALL, AND YOU CAN CATCH THEM --------------
        // REFS: book: Rosen 4.5 p.305 (the LCG family for respawn), Rosen 2.4.3 p.167 (gravity recurrence) | slides: Lecture 3 Control Flow
        for (i = 0; i < STAR_COUNT; i++) {
            int ddx, ddy;
            spritePhysics(&stars[i]);           // gravity + bounce + frames
            ddx = stars[i].x - player.x;        // horizontal gap
            ddy = stars[i].y - player.y;        // vertical gap
            if (ddx >= -2 && ddx <= 2 && ddy >= -1 && ddy <= 1) {  // in reach?
                healHealth(&player.health, 5);
                printf("You catch a falling star (+5 health). It leaps back to the sky!\n");
                stars[i].y = 1;                 // teleport it back to the top
                stars[i].vy = 0;                // ...at rest...
                stars[i].x = (stars[i].x * 7 + 3) % (COLS - 2) + 1;
                // ...and a new column. the MATH: x' = (7x + 3) mod 38 + 1 is
                // a tiny LINEAR CONGRUENTIAL step (the same family as the
                // LCG random generators in Rosen 4.5 p.305): deterministic,
                // keeps x inside 1..38 (never on a wall column), and the *7
                // shuffles columns so stars don't respawn where they fell.
            }
        }

        // ----- STEP 6: DEATH CHECK -----------------------------------------
        // REFS: book: K&R 3.7 p.64 (break exits the loop) | slides: Lecture 3 Control Flow
        if (player.health <= 0) {
            printf("You have been swarmed. Game over.\n");
            break;                              // leave the while loop NOW
        }

        // ----- STEP 7: DRAW EVERYTHING (the "storyboard frame") ------------
        // REFS: book: K&R 1.5 p.15 (print char-by-char) | slides: Lecture 4 Functions (the stamp-then-print pipeline)
        stampChar(grid, player.y, player.x, player.symbol);   // you
        for (i = 0; i < NPC_COUNT; i++)
            if (swarm[i].alive)
                stampChar(grid, swarm[i].y, swarm[i].x,
                          npcSymbol(&swarm[i], player.x, player.y));  // shaded bees
        for (i = 0; i < STAR_COUNT; i++)
            stampSprite(grid, &stars[i], player.x, player.y);         // sprites
        printf("\n");
        printCanvas(grid);                      // show the paper
        printf("legend: @=you *=bee/star(near) +=mid :=far #=wall g=goblin t=torch ##=chest\n");
        printf("health=%d torch=%d\n", player.health, player.torch);

        // ----- STEP 8: THE CAPTION (the honest "storyboard" readout) -------
        // REFS: book: K&R 3.5 p.60 (tally loop) | slides: Lecture 8 Testing (visibility: debug output kept as a feature)
        {
            int nChase = 0, nFlee = 0, nGuard = 0, nWander = 0, nearest = -1, nearestD2 = 999999;
            for (i = 0; i < NPC_COUNT; i++) {          // tally the plans
                int d2;
                if (!swarm[i].alive) continue;         // skip squashed bees
                if (swarm[i].goal == GOAL_CHASE) nChase++;
                else if (swarm[i].goal == GOAL_FLEE) nFlee++;
                else if (swarm[i].goal == GOAL_GUARD) nGuard++;
                else nWander++;
                d2 = (player.x - swarm[i].x) * (player.x - swarm[i].x)
                   + (player.y - swarm[i].y) * (player.y - swarm[i].y);
                if (d2 < nearestD2) { nearestD2 = d2; nearest = i; }  // closest bee
            }
            printf("[frame %d] swarm goals: %d chase, %d flee, %d guard, %d wander\n",
                   turn, nChase, nFlee, nGuard, nWander);
            // the caption is the "agentic video" storyboard line: every frame
            // announces what the swarm DECIDED, so the demo literally shows
            // the AI changing its mind as you move.

            if (nearest >= 0 && nearestD2 <= 16)       // a bee within 4 squares
                printf("a bee says: \"%s\" (%s)\n",    // gets a voice
                       npcTalk(&swarm[nearest], turn), npcGoalName(swarm[nearest].goal));
        }

        // ----- STEP 9: YOUR COMMAND -----------------------------------------
        // REFS: book: K&R 7.4 p.157 (scanf " %c" idiom) | slides: Lecture 14 File IO (formatted input), Lecture 3 Control Flow (the if-else command chain)
        printf("> ");
        if (scanf(" %c", &cmd) != 1) break;   // read ONE key; EOF (ctrl-d) quits
        // the space before %c skips leftover ENTER keys from last turn.
        // ref: K&R 7.4 p.157 (" %c" idiom); Lecture 14 / workshop input

        if (cmd == 'w') { playerMove(&player, 0, -1); addHistory(hist, "north"); }
        else if (cmd == 's') { playerMove(&player, 0, 1); addHistory(hist, "south"); }
        else if (cmd == 'a') { playerMove(&player, -1, 0); addHistory(hist, "west"); }
        else if (cmd == 'd') { playerMove(&player, 1, 0); addHistory(hist, "east"); }
        // the MATH of walking: up = row-1 (y shrinks going UP, because row 0
        // is the TOP of the screen), left = col-1. the four direction vectors
        // (0,-1),(0,1),(-1,0),(1,0) are the unit steps of the grid.
        else if (cmd == 'j') {                                  // ATTACK
            int hitAny = 0;
            int action = actionChooseCombat("player attack", turn);
            actionShow(action, turn);              // every attack gets a flipbook
            for (i = 0; i < NPC_COUNT; i++) {
                int ddx = swarm[i].x - player.x, ddy = swarm[i].y - player.y;
                if (swarm[i].alive && ddx >= -1 && ddx <= 1 && ddy >= -1 && ddy <= 1) {
                    // the 3x3 reach ring again - same chebyshev test as damage
                    int crit = (rand() % 5 == 0);   // 1-in-5 chance = a CRIT
                    damageHealth(&swarm[i].health, crit ? 20 : 10);
                    printf("You %s the bee with a %s for %d!\n",
                           crit ? "CRIT" : "hit", actionById(action)->name, crit ? 20 : 10);
                    if (swarm[i].health <= 0) { swarm[i].alive = 0; printf("Bee squashed!\n"); }
                    hitAny = 1;
                }
            }
            if (!hitAny) printf("Your %s cuts empty air.\n", actionById(action)->name);
            addHistory(hist, "attack");
        }
        // the MATH of the crit: rand() % 5 folds the roll into 0..4, so
        // == 0 hits with probability 1/5 = 20%. double damage on a crit.
        // (rand is seeded from hashWord("bitscene") above, so the sequence
        // of crits is fixed - reproducible demos again.)

        else if (cmd == 't') {                                  // NPC ENCOUNTER CHAT
            int nearest = -1, nearestD2 = 999999;
            for (i = 0; i < NPC_COUNT; i++) {          // find the closest bee
                int d2;
                if (!swarm[i].alive) continue;
                d2 = (player.x - swarm[i].x) * (player.x - swarm[i].x)
                   + (player.y - swarm[i].y) * (player.y - swarm[i].y);
                if (d2 < nearestD2) { nearestD2 = d2; nearest = i; }
            }
            if (nearest < 0 || nearestD2 > 16) {       // nobody within 4 squares?
                panelTop("NPC CHAT");
                panelLine("no bee is close enough to hear you.");
                panelBot();
            } else {
                // a real little CONVERSATION with the bee, inside an asterisk
                // window. it stays in character (its goal decides its lines),
                // it panics at torch/fire words, and /quit walks away.
                Npc *bee = &swarm[nearest];
                char sentence[64], buf[80];
                panelTop("NPC ENCOUNTER");
                snprintf(buf, sizeof buf, "the %s bee blocks your path.", npcMoodName(bee->mood));
                panelLine(buf);
                snprintf(buf, sizeof buf, "its current plan: %s.", npcGoalName(bee->goal));
                panelLine(buf);
                panelLine("type words. /quit walks. /video replays.");
                panelBot();
                snprintf(buf, sizeof buf, "bee: \"%s\"", npcTalk(bee, turn));
                chatLogLine("bee", npcTalk(bee, turn));
                printf("%s\n", buf);
                printf("npc> ");
                while (scanf(" %63[^\n]", sentence) == 1) {
                    const char *reply;
                    int actionId;
                    if (strcmp(sentence, "/quit") == 0) break;
                    if (strcmp(sentence, "/video") == 0) {
                        chatVideoShow();        // replay the recent chat film
                    } else {
                        chatLogLine("you", sentence);
                        reply = npcReply(bee, sentence, turn + 1);
                        chatLogLine("bee", reply);
                        snprintf(buf, sizeof buf, "bee: \"%s\"", reply);
                        printf("%s\n", buf);
                        wordBitmapShow(sentence);       // your words as a tiny object
                        actionId = actionForSentence(sentence, turn + 1);
                        if (actionId >= 0) actionShow(actionId, turn + 1);
                        scenarioVideoShow(sentence, turn + 1);  // reply -> scene movie
                    }
                    printf("npc> ");
                }
                panelLine("(you walk away. the bee watches.)");
                panelBot();
            }
            addHistory(hist, "npc chat");
        }
        // WHY turn + 1: the caption already showed this turn's line; +1 picks
        // the NEXT line in the phrase-book so talking feels like a reply,
        // not an echo. (the (turn+x+y) % 3 picker lives in swarm.c)

        else if (cmd == 'c') {                                  // GENERAL CHAT (the bot)
            // a full chat MODE: stay in the conversation until /quit.
            // slash commands run the SAME menu actions from inside the chat:
            // /save, /load, /history, /help - so you never have to leave the
            // conversation to use the menu.
            char sentence[64];
            panelTop("GENERAL CHAT - the dictionary bot");
            panelLine("type words to chat. slash commands:");
            panelLine("/save /load /video /history /help /quit");
            panelBot();
            chatShowRecent();                // the last exchanges, in the window
            printf("chat> ");
            while (scanf(" %63[^\n]", sentence) == 1) {
                int actionId;
                if (sentence[0] == '/') {    // a slash command, not chat words
                    if (strcmp(sentence, "/quit") == 0) break;
                    else if (strcmp(sentence, "/save") == 0)
                        printf(saveGame(&player, swarm, NPC_COUNT, dict, dcount)
                               ? "saved to save.txt (the folder you launched the game from).\n"
                               : "save FAILED: this folder is not writable. run the game from your own folder.\n");
                    else if (strcmp(sentence, "/load") == 0)
                        printf(loadGame(&player, swarm, NPC_COUNT, dict, dcount)
                               ? "loaded from save.txt.\n"
                               : "load FAILED: no save.txt found in this folder yet.\n");
                    else if (strcmp(sentence, "/history") == 0) printHistory(hist);
                    else if (strcmp(sentence, "/video") == 0) chatVideoShow();
                    else if (strcmp(sentence, "/help") == 0) {
                        panelTop("HELP - all the menu options");
                        panelLine("w/a/s/d move    j attack    t npc chat");
                        panelLine("c chat  v video  o save  l load  h history");
                        panelLine("q quit  /video replays  /quit exits");
                        panelBot();
                    }
                    else printf("unknown chat command. try /help\n");
                } else {
                    const char *answer = chatBot(sentence);   // deterministic
                    chatBotShow(sentence);                    // reply+trace+art
                    chatLogLine("you", sentence);             // remember both
                    chatLogLine("bot", answer);               // sides
                    actionId = actionForSentence(sentence, turn + 1);
                    if (actionId >= 0) actionShow(actionId, turn + 1);
                    scenarioVideoShow(sentence, turn + 1);      // reply -> scene movie
                }
                printf("chat> ");
            }
            addHistory(hist, "chat");
        }
        // WHY "%63[^\n]": [^\n] means "read everything UP TO the enter key"
        // (spaces included, unlike %s). the 63 caps it at 63 letters + the
        // '\0' = exactly sentence[64]'s size. the fence again: scanf with no
        // width is the classic buffer-overflow bug (Lecture: security/workshop;
        // K&R 7.4 p.157 warns about unbounded input).

        else if (cmd == 'v') { chatVideoShow(); addHistory(hist, "video"); }   // replay chat film
        else if (cmd == 'o') { printf(saveGame(&player, swarm, NPC_COUNT, dict, dcount) ? "Saved to save.txt (the folder you launched the game from).\n" : "Save FAILED: this folder is not writable. Run the game from your own folder (e.g. Desktop) and try again.\n"); addHistory(hist, "save"); }
        else if (cmd == 'l') { printf(loadGame(&player, swarm, NPC_COUNT, dict, dcount) ? "Loaded from save.txt.\n" : "Load FAILED: no save.txt found in this folder. Save first (o), or run the game from the folder where save.txt lives.\n"); addHistory(hist, "load"); }
        // the ternary prints the RIGHT message: saveGame/loadGame return 1 on
        // success, 0 on failure, and the user always hears which happened.

        else if (cmd == 'h') printHistory(hist);                // the tape
        else if (cmd == 'q') { running = 0; addHistory(hist, "quit"); }  // bye
        else printf("Unknown command '%c'.\n", cmd);            // typo catcher

        turn++;                  // one more turn has passed
        frame = 1 - frame;       // flip the floor shimmer: 0->1->0->1...
        // the MATH: 1 - x swaps 0 and 1 without an if. tiny, but it's the
        // same trick as the bees' leg-frames (frame = 1 - frame in npcMove).
    }

    printf("Thanks for playing.\n");
    return 0;                    // 0 = "everything went fine", by convention
}
