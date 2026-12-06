// g++ -std=c++17 -I mod/src tools/stance_switch_y_test.cpp -o /tmp/ssy && /tmp/ssy
#include "stance_switch_y.h"
#include <cstdio>
static int fails = 0;
static void c(bool ok, const char *what) { if (!ok) { fails++; printf("FAIL %s\n", what); } }
int main() {
    using namespace stance_switch_y;
    { State s; c(!step(s, false, true, false, false).y, "Y without R2: nothing (the game's Y alone is its heavy attack)");
      c(!step(s, true, true, false, false).y, "R2 pulled while Y is already down: nothing (the press must begin under R2)"); }
    { State s; step(s, true, false, false, false); Out o = step(s, true, true, false, false); c(o.y && o.began, "R2 held, then Y: the game's Y");
      c(step(s, true, true, false, false).y, "held while both stay down");
      c(!step(s, false, true, false, false).y, "R2 let go with Y still down: Y ends at once");
      c(!step(s, true, true, false, false).y, "R2 pulled again with Y never released: nothing");
      step(s, true, false, false, false); c(step(s, true, true, false, false).y, "a new press under R2: the game's Y again"); }
    { State s; step(s, true, false, true, false); Out o = step(s, true, true, false, false); c(!o.y && o.refused, "R2 pulled while an interaction was offered: that pull is the interaction's, Y sends nothing");
      step(s, true, false, false, false); c(!step(s, true, true, false, false).y, "still the same pull: still nothing");
      step(s, false, false, false, false); step(s, true, false, false, false); c(step(s, true, true, false, false).y, "a new pull with nothing offered: Y works"); }
    { State s; step(s, true, false, false, false); c(step(s, true, true, true, false).y, "a prompt that appears after the pull began does not take the pull"); }
    { State s; step(s, true, false, false, false); c(!step(s, true, true, false, true).y, "blocked (bow up / menu / assassination offered): nothing");
      c(!step(s, true, true, false, false).y, "the block ends with Y still down: nothing until a new press"); }
    { State s; step(s, true, false, false, false); step(s, true, true, false, false); c(!step(s, true, true, false, true).y, "a block during the hold ends it"); }
    // 30 Nov 11:30: a taken press stays the rule's until the button is let go; an untaken one is never hidden
    { State s; step(s, true, false, false, false); Out o = step(s, true, true, false, false); c(o.y && o.taken, "taken while held");
      o = step(s, false, true, false, false); c(!o.y && o.taken, "R2 let go first: no game button, and the press is still hidden from the button's usual job");
      o = step(s, false, false, false, false); c(!o.taken, "button let go: free again");
      o = step(s, false, true, false, false); c(!o.y && !o.taken, "the next press with no R2 is an ordinary press"); }
    { State s; Out o = step(s, false, true, false, false); c(!o.taken, "pressed with no R2: ordinary (the wheel / heal on X)");
      o = step(s, true, true, false, false); c(!o.y && !o.taken, "the button first, R2 after (the wheel, then the trigger): ordinary"); }
    { State s; step(s, true, false, true, false); Out o = step(s, true, true, false, false); c(!o.taken && o.refused, "R2 pulled for an interaction: the press is ordinary (the game's own X / Y in Jin's mode 7)"); }
    { State s; step(s, true, false, false, false); Out o = step(s, true, true, false, true); c(!o.taken && !o.y, "blocked at the press (assassination offered, bow, Jin down, katana out): ordinary"); }
    { State s; step(s, true, false, false, false); step(s, true, true, false, false); Out o = step(s, true, true, false, true); c(!o.y && o.taken, "a block that begins during the hold ends the game button; the press stays hidden to its release"); }
    // 30 Nov 13:16: with the katana out, the stance buttons work only while a tutorial holds the game (a frozen scene)
    c(!tutorialOpen(true, true, false), "katana out, the game running: closed (as before)");
    c(tutorialOpen(true, true, true), "katana out, the game's clock standing still: open");
    c(!tutorialOpen(true, false, true), "a frozen scene without the katana's block (sheathed, or the lesson's wooden sword): not this rule's business");
    c(!tutorialOpen(false, true, true), "stance_tutorial_katana 0: closed");
    c(tutorialR2(true, 0.8f, false) && !tutorialR2(true, 0.5f, false) && !tutorialR2(true, 0.8f, true) && !tutorialR2(false, 1.0f, false), "R2 = the trigger past 0.6, open, the hand not at the head");
    { State s; const bool open = tutorialOpen(true, true, true); const bool blk = true && !open;   // the block mask's part of blkS
      step(s, tutorialR2(open, 0.9f, false), false, false, blk); Out o = step(s, tutorialR2(open, 0.9f, false), true, false, blk); c(o.y && o.began && o.taken, "frozen, katana out: R2 then Y is the game's Y");
      State t; const bool shut = tutorialOpen(true, true, false); step(t, tutorialR2(shut, 0.9f, false), false, false, true && !shut); o = step(t, tutorialR2(shut, 0.9f, false), true, false, true && !shut); c(!o.y && !o.taken, "the same presses with the game running: nothing, as before"); }
    printf(fails ? "stance_switch_y_test: %d FAILED\n" : "stance_switch_y_test: all passed\n", fails); return fails ? 1 : 0;
}
