// Working starter: five shots, five whole places. Change one shot at a time, then run `ep.py look <slug> --shot <id>`.
// Every shot = 5 decisions: place (epic), actors (cast), what happens on the word (an event), camera (fly...), light. docs/09 has pictures of every place, docs/10 of everything that moves, breaks or towers.
// Times come from clock.h (clk::<shot>::<line>_<marker>). Never type a second by hand for something that belongs to a word.
#include "gold_god.h"
#include "clock.h"
using namespace rk; using namespace gk; using namespace gw;
namespace {
constexpr vec3 ME{0, 0, -0.2};   // where the main actor stands: the middle of every epic place

// PATTERN A, "arrival": the camera flies over the new place and lands on the actor.
WorldP seaShot() {
  using namespace clk::s01_sea;
  auto w = epic("sea", "noon", 0);
  auto k = cast(*w, "ken", ME);
  start(k, "cheerful", "relaxed", 0.2);
  react(k, n1_calm, "smug", "hipsHands", 0.8);
  k->live(*w);
  flyReveal(*w, ME, len);
  return w;
}

// PATTERN B, "impact": calm before the word, on the word everything at once: event, face, shake.
WorldP pullShot() {
  using namespace clk::s02_pull;
  auto w = epic("river", "storm", 1);
  auto k = cast(*w, "ken", {-0.35, 0, -0.2});
  start(k, "nervous", "shrug", 0.3);
  react(k, n2_hit, "shockJawDrop", "armsUp", 1.2);
  tremble(k, n2_hit + 0.05);
  k->live(*w);
  splash(*w, {0.5, -0.5, -6.0}, n2_hit, 1.4);
  serpentRise(*w, {0.7, -0.5, -7.0}, n2_hit, 5.5, 0.62);
  flyPast(*w, ME, len);
  camShake(*w, n2_hit, 0.05);
  return w;
}

// PATTERN C, "the line": close on the face while it speaks; the place is still seen behind.
WorldP begShot() {
  using namespace clk::s03_beg;
  auto w = epic("forest", "dusk", 0);
  auto k = cast(*w, "ken", ME);
  start(k, "puppyEyes", "beg", 0.2);
  say(k, k1, k1_end, "worried");
  react(k, k1_end + 0.2, "nervous", "", 0.6);
  k->live(*w);
  flyFace(*w, {0.18, 0, -0.2}, len);   // "beg" leans to the right, so the camera stands a little to the right
  return w;
}

// PATTERN D, "judgement": low camera, the place towers over the actor, one light falls on them on the word.
WorldP courtShot() {
  using namespace clk::s04_court;
  auto w = epic("palace", "night", 1);
  auto k = cast(*w, "ken", ME);
  start(k, "nervous", "stand", -0.2);
  react(k, n3_free, "starStruck", "armsUp", 1.0);
  k->live(*w);
  beam(*w, ME, n3_free);
  flyHero(*w, ME, len, -1);
  return w;
}

// PATTERN E, "spectacle": the last shot is the biggest. The camera pulls away and shows how much of everything there is.
WorldP goldShot() {
  using namespace clk::s05_gold;
  auto w = epic("treasure", "golden", 0);
  auto k = cast(*w, "ken", ME);
  start(k, "shock", "armsUp", 0);
  react(k, n4_rich, "smugMax", "crossed", 1.0);
  k->live(*w);
  coinRain(*w, ME, 0.1, len);
  flyAway(*w, ME, n4_rich + 0.3, len);
  return w;
}
}  // namespace

RK_SCENE(episode_scene) {   // the lengths here are placeholders, the timing file written by `ep.py voice` rules
  return joinShots({
    {"s01_sea", 3, seaShot}, {"s02_pull", 3, pullShot}, {"s03_beg", 3, begShot}, {"s04_court", 3, courtShot}, {"s05_gold", 3, goldShot},
  });
}
