---
name: gold-studio
description: >-
  Gold Studio makes finished vertical Thai story Shorts (1080x1920, 60 fps, 2D ink characters in true 3D worlds, Thai voices,
  captions, sounds) with one tool, tools/ep.py: 17 places, giants, breaking and flying props and moving cameras as one-line
  calls, plus measured gates (score, beauty, proof) that name the fix. Use whenever somebody asks for a cartoon Short, a Thai
  story clip or a new episode. Needs the user's own copy of the Cartoon Shorts engine.
---

# Gold Studio

Studio: `<REPO>` · Tool: `python <REPO>/tools/ep.py <command> <slug>`
Answer in the language of the user. The films are in Thai. You write two files only: `episode.json` (words, cuts, sounds) and `<scene>.cpp` (pictures). The engine, the places and the checks are ready.

## Read first, in this order
1. Run `ep.py doctor` once. It says what is missing and which figures and features this copy of the engine has. The engine is not part of the studio: the user needs their own copy (NOTICE.md). Never put engine files into a public place.
2. `docs/09-BEAUTY-FOR-SMALL-MODELS-TH.md` (places, light, events, cameras) and `docs/10-GOD-MODE-TH.md` (giants, action, hero props, hook and ending)
3. `docs/08-CUT-3D-SHOTS-TH.md` for `episode.json` and for repairs. `docs/names-TH.md` when you choose a figure, face or pose, `docs/names-TH.md` when you choose a sound.

If you can open pictures, look at `docs/09-worlds.jpg` and `docs/10-god.jpg` once.

## The loop

| Step | Command | Go on when |
|---|---|---|
| 1 make | `ep.py new <slug>` | a working 5-shot film lies in `episodes/<slug>` |
| 2 write | edit `episode.json` | the story passes the 6 questions below |
| 3 voice | `ep.py voice <slug>` | it printed the second of every word; `clock.h` exists |
| 4 plan | table on top of the `.cpp`: shot, place+light, before the word, the word, what changes, camera | no empty cell, no two equal neighbours |
| 5 build | write the shots, then `ep.py check <slug>` | `CHECK OK` |
| 6 draft | `ep.py draft <slug>` | `DRAFT OK`: score 80 or more and `BEAUTY OK` |
| 7 look | open the sheet it printed, answer the 8 questions in docs/08 step 6 | every answer is yes |
| 8 finish | `ep.py finish <slug>` (run it in the background, no short timeout. Stopped half way? Run it again, finished shots are kept) | `PROOF OK`, and you opened every `proof_*.jpg` |

After each `FIX` line change only the shot it names; unchanged shots are not rendered again. If the same line comes back three times, replace the shot instead of tuning it.

## 6 questions for the story, before any code
1. Is the first picture impossible or absurd, and does something hit within 1.6 seconds?
2. Is there one object or one wish that everybody fights about?
3. Does it get worse three times, each time bigger and in another place?
4. Can the joke be seen with the sound off?
5. Is the ending both a surprise and explained by the beginning?
6. Is it new? New names, new plot, new place+light+number, one thing modelled only for this story.

45 to 60 s = 540 to 680 letters, 12 to 17 lines, 14 to 19 shots of 1.5 to 4 s. Every third line is a `"punch": true` with `gap` 0.65 to 1.10 and a sound at its `.end`.

## One shot
```cpp
WorldP smashShot() {
  using namespace clk::s04_smash;                                   // the shot's own clock
  auto w = epic("market", "dusk", 4);                               // place, light, number
  N st = pedestal(); st->pos = {0.55, 0, -0.1}; w->add(st);
  N d = durian(); Node* dn = live(*w, d).get(); dn->pos = {0.55, 0.72, -0.1};
  auto k = cast(*w, "ton", {-0.35, 0, -0.2});
  start(k, "smug", "stand", 0.3);
  swingHit(*w, k, mallet(0.8), n4_hit);                             // calm before the word ...
  shatter(*w, dn, {0.55, 1.05, -0.1}, n4_hit, "#b7bd2f");           // ... everything on the word
  react(k, n4_hit + 0.1, "shockJawDrop", "", 1.2);
  k->live(*w);                                                      // forgotten = frozen figure
  flyPast(*w, {0, 0, -0.2}, len);                                   // camera, then the camera hits
  punchIn(*w, n4_hit); speedLines(*w, n4_hit); camShake(*w, n4_hit, 0.05);
  return w;
}
```
- Times are names from `clock.h` (`n4_hit`, `n4_end`, `len`), never typed seconds.
- Upright poses, safe everywhere: `stand relaxed armsUp crossed facepalm handOnHip hipsHands holdPhone laughHard point pockets shrug slump strut think wave wobbly`. Poses that throw the body over, for a blow, a fall or a jump only: `cling tuck slideSit sitFloor flyBack brace duck stepIn hugLow`. Pictures: `docs/10-poses.jpg`.
- `react(..., "stand")` lets go of anything in the hand. A figure that holds something reacts with pose `""`.
- Figures stand near `{0, 0, -0.2}`, at most 0.7 to a side. No Thai letters in the `.cpp`: signs live in `episode.json`.
- Film look on any place: `cinema(*w);` after `epic(...)`. Strong in dark places with lamps, slight by day. `epic("floating", "night", 0)` (floating market, real mirror water) has it switched on. Real water elsewhere: `water(*w, -0.5);`. A boat that sails: `fm::glide(...)`, docs/10.
- What is thrown, broken or eaten must be seen going (`throwArc`, `shatter`, `dropIn`). Never `visible = t < ...` alone.
- Never the same camera twice in a row. First shot of a new place: `flyReveal`. Giant: `flyGiant`. Last shot: the biggest picture of the film.
- At least 5 places and 3 lights. `check` tells you when another episode already used a place+light+number.
- Need something that is not in the kit? Model it from 5 to 15 round, saturated shapes and make the part that says what it is too big. Look at `durian`, `mallet`, `crown` in `gold_god.h`.

## Who can do what
- **You cannot open pictures:** score and beauty still work. Say plainly in the end that nobody has looked at the pictures.
- **You are a small model:** copy the shot above and change place, figure, event, camera. Do not model sets.
- **You are a big model:** use the kit for half of the shots at most and model the rest new.

## Hard rules
- If `check` says a figure is drawn as another one, do not put both of them into one scene.
- Speech at 1.00x. Edge voices are free; better ones from AI Studio come in through `tools/import_voice.py` (the user makes them there).
- Never print an API key. Never post for the user. Never call a film done on numbers alone.
- Report: link to `out/<scene>_final.mp4`, two lines of story, length, score, beauty and proof results, and what was not checked. You cannot hear: the user has to judge the voices.
