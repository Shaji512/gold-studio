# Shots in C++

Only for people and large models who want more than the JSON offers: own sets, two things happening at once, walking figures. Everything the JSON makes is C++ underneath: run `ep.py check <slug>` and open `episodes/<slug>/<name>.cpp` to see it.

**Switch:** take `"place"` out of every shot in `episode.json`, so that a shot is only `{"id": "s01_box", "from": "n1"}`. From then on the `.cpp` is yours and nothing overwrites it. Words, signs, sounds and music stay in the JSON. All commands stay the same.

Examples: `python tools/ep.py example starter-mynah` (a bird, signs, hats, own camera paths), `floating-market`, `places`.

## One shot

```cpp
WorldP smashShot() {
  using namespace clk::s04_smash;                                   // the clock of this shot
  auto w = epic("market", "dusk", 4);                               // place, light, number
  N st = pedestal(); st->pos = {0.55, 0, -0.1}; w->add(st);
  N d = durian(); Node* dn = live(*w, d).get(); dn->pos = {0.55, 0.72, -0.1};
  auto k = cast(*w, "leo", {-0.35, 0, -0.2});
  start(k, "smug", "stand", 0.3);
  swingHit(*w, k, mallet(0.8), n4_hit);                             // calm before the word ...
  shatter(*w, dn, {0.55, 1.05, -0.1}, n4_hit, "#b7bd2f");           // ... everything on the word
  react(k, n4_hit + 0.1, "shock", "", 1.2);
  k->live(*w);                                                      // forgotten = frozen figure
  flyPast(*w, {0, 0, -0.2}, len);                                   // camera first, then the camera hits
  punchIn(*w, n4_hit); speedLines(*w, n4_hit); camShake(*w, n4_hit, 0.05);
  return w;
}
```

- Times are names from `clock.h`: `n4`, `n4_hit`, `n4_end`, `len`. Never type a second that belongs to a word: change the text, run `voice`, and the picture follows.
- Plain English letters only. Lettering lives in `"signs"` and is shown with `board(*w, "id", {x, y, z}, width)`.
- `joinShots({...})` at the end lists the shots in the order of the JSON.

## Figures

| Write | Does |
|---|---|
| `auto k = cast(*w, "leo", {-0.4, 0, -0.3});` | x left and right, z towards the camera. Upright heads are at about y 1.45 |
| `start(k, "nervous", "shrug", 0.2);` | first frame: face, pose, turned a little to the right |
| `walkTo(k, 0.01, 1.2, {0.1, 0, -0.3});` | walks, about 1 metre a second |
| `say(k, k1, k1_end, "worried");` | moves the mouth: `calm worried angry shout happy` |
| `react(k, n2_hit, "shock", "armsUp", 1.2);` | new face and pose with a pop. Pose `""` keeps the hands |
| `tremble(k, n2_hit);` | sweat and shaking |
| `holdIt(*w, k, moneyBag(0.55));` `wear(*w, k, crown(0.75), {0, 0.22, 0});` | in the hand, on the head |

Two figures stand at least 0.9 apart, nobody further than 0.7 from the middle.

## Cameras

Moving, for `epic` places, `(*w, where the actor stands, len)`: `flyReveal flyHero flyOrbit flyPast flyFace`; `flyAway(*w, where, t, len)`; `flyGiant(*w, {0, 0, -0.2}, position of the giant, t, len, its height)`. A last `, -1` mirrors them.
Fixed, for small sets: `camWide camMedium camClose camHero camProp`.
Hits, always after the camera: `punchIn(*w, t)`, `speedLines(*w, t)`, `whipIn(*w)`, `camShake(*w, t, 0.05)`. All three together once or twice in a film.

## Events

| Write | Seen |
|---|---|
| `splash(*w, {0.5, -0.5, -6}, t, 1.4);` | water shoots up |
| `burst(*w, {0.9, 1.2, -3.5}, t, 1);` | bang, sparks, smoke. Near a face it hides it for 0.6 s |
| `coinRain(*w, {0, 0, -0.2}, t, len);` `confetti(*w, {0, 0.6, -0.8}, t);` `fireworks(*w, t);` | |
| `beam(*w, {0, 0, -0.2}, t);` `lightning(*w, {1.2, 0, -7}, t);` | |
| `serpentRise(*w, {0.7, -0.5, -7}, t, 5.5, 0.6, "#c2283c", "#ffd23f");` | giant dragon, colours are optional |
| `serpentPass(*w, {0, 5, -14}, 4);` | dragon crossing the sky, negative speed = other way |
| `giantCat(*w, {1.6, -0.2, -8}, t, 7, "#ff9a3c", angry, talkFrom, talkTo);` | |
| `giantRobot(*w, {-1.4, 0, -9}, t, 8, "#e8433f", smashTime);` | |
| `ghost(*w, {0.85, 0, -1.5}, t, 2.3);` `ufo(*w, {0, 3.6, -0.6}, t, 0.8);` `fateHand(*w, {0, 1.85, -0.25}, t, 0.7);` | |
| `throwArc(*w, durian(0.8), {0.1, 0.9, 0.1}, {2.5, 0, -8}, t, 0.9, 2.2);` | flies in an arc. `, 9, true` at the end: gone when it lands |
| `dropIn(*w, somtamMortar(1.2), {0.55, 0, 0}, t);` | touches the ground on the word |
| `openBox(*w, {0.55, 0, 0.1}, t, "gift");` | or `"chest"` |
| `popUp(*w, thing, {0.55, 0.8, 0}, t);` `growAt(*w, node, t, 2.5);` | |
| `petals embers fireflies lanterns birdsFly` | moving air, `(*w)` is enough |

What is thrown, broken or eaten must be seen going. Never `visible = t < ...` alone.

## Film look and water

`cinema(*w);` after `epic(...)`: glowing haze around lamps, rim light, soft background. `water(*w, -0.5);`: water that mirrors the scene. Both need an engine with `Cine` and `Pool` (`ep.py doctor` tells). With the standard engine `cinema` does nothing and the water is painted.
Boats: `fm::glide(*w, boat, {-1, 0, -14}, {0.3, 0, -4}, 0, len);` with `N boat = fm::lanternBoat();`. Do not `w->add` it as well. Full code: `examples/floating-market`.

## Own things

5 to 15 round shapes in 3 or 4 strong colours, and the part that says what it is far too big. Look at `durian`, `mallet`, `crown` in `include/gold_god.h` and `struct Bird` in `include/gold_kit.h`. What moves gets its own `group()`. More ready props: `gold::prop...` in `include/gold_props.h`; rooms and streets: `gold_places.h`, `gold_hacker_sets.h`, and `bridge stairs under openPlace` in `gold_kit.h`.

## Repairs

| You see | Do |
|---|---|
| head cut off at the side | move the `x` of the camera target 0.1 towards the figure |
| too small or too big | other camera, or the `z` of the target by 0.2 |
| things float or do not touch | 0.05 at a time, then `ep.py look <slug> --shot <id>` |
| burnt white | `softLight(*w);` |
| dark | `w->look.expo *= 1.3;` |
| a sign behind a head | raise it by 0.15 or make it narrower |

## Films that are dark on purpose

In `episode.json`: `"dark_shots": ["s14_under"]` (three at most, they still need a light of 0.12) and `"black_end": true` (the last 1.2 seconds may be black).
