// Working starter: five shots, five places or angles. Change one shot at a time, then run `ep.py look <slug> --shot <id>`.
// Times come from clock.h (clk::<shot>::<line>_<marker>). Never type a second by hand for something that belongs to a word.
#include "gold_kit.h"
#include "clock.h"
using namespace rk; using namespace gk;
namespace {

// PATTERN A, "reveal": hold still, then one thing changes on the punch word while the camera jumps in.
WorldP bossShot() {
  using namespace clk::s01_boss;
  auto w = gold::makeConvenienceStore(true); softLight(*w);
  board(*w, "shop", {0, 2.10, -2.25}, 2.10);
  auto b = bird(*w, {0, 0.90, -0.35}, 1.15);
  w->tick([=](double t, World&) { b->idle(t); b->look(t < n1_boss ? 0.5 * std::sin(2.2 * t) : 0, 0.05); });
  shadesDrop(*w, b, n1_boss);
  w->camera = cameraPath({{.t = 0, .p = {0.62, 1.55, 2.35}, .look = vec3{0.02, 1.36, -0.5}, .fov = 60, .creep = 0.05}, {.t = n1_boss, .p = {0.22, 1.48, 1.75}, .look = vec3{0, 1.34, -0.5}, .fov = 58, .move = 0.40, .creep = 0.05, .ease = "back"}});
  return w;
}

// PATTERN B, "arrival": somebody walks into a new place, low camera, wide.
WorldP walkShot() {
  using namespace clk::s02_walk;
  auto w = openPlace("night", "#5d6470");
  auto k = cast(*w, "ken", {-0.75, 0, -0.8});
  start(k, "cheerful", "relaxed", 0.2);
  walkTo(k, 0.01, n2_ask, {0.05, 0, -0.3});
  react(k, n2_ask, "scheming", "point", 0.8);
  k->live(*w);
  camHero(*w, {0, 0, -0.35});
  return w;
}

// PATTERN C, "two-hander": the speaker is big in front, the listener reacts behind, only after the line.
WorldP begShot() {
  using namespace clk::s03_beg;
  auto w = gold::makeConvenienceStore(true); softLight(*w);
  board(*w, "shop", {0, 2.10, -2.25}, 2.10);
  auto k = cast(*w, "ken", {-0.48, 0, 0.20});
  start(k, "puppyEyes", "beg", 0.35);
  say(k, k1, k1_end, "worried");
  react(k, k1_end + 0.25, "nervous", "", 0.5);
  k->live(*w);
  auto b = bird(*w, {0.55, 0.90, -0.30}, 1.25, -0.35);
  b->shades->visible = true; b->brows->visible = false;
  w->tick([=](double t, World&) { b->idle(t); double u = ease(up(t, k1_end + 0.15, 0.25), "back"); b->shades->pos = {0, -0.045 * u, 0.02 * u}; b->look(-0.5, 0.1 + 0.14 * u); });
  camMedium(*w, {-0.02, 0, 0.75}, 0.15);
  return w;
}

// PATTERN D, "impact": wind up before the word, contact on the word, then face + shake + feathers together.
WorldP peckShot() {
  using namespace clk::s04_peck;
  auto w = openPlace("golden", "#c9c2b4");
  auto k = cast(*w, "ken", {-0.10, 0, -0.35});
  start(k, "nervous", "shrug");
  react(k, n3_hit, "shockJawDrop", "armsUp", 1.2);
  tremble(k, n3_hit + 0.05);
  react(k, n3_end + 0.15, "wince", "duck", 0.6);
  k->live(*w);
  auto b = bird(*w, {1.30, 1.75, -0.9}, 1.15, -0.5);
  peck(*w, b, {0.36, 1.66, -0.42}, n3_hit, n3_end + 0.55);
  feathers(*w, {0, 1.95, -0.1}, n3_hit, 14, 2);
  camMedium(*w, {-0.12, 0, 0.05}, 0.40);
  camShake(*w, n3_hit);
  return w;
}

// PATTERN E, "aftermath": the same people, changed. One new detail explains the whole joke.
WorldP payShot() {
  using namespace clk::s05_pay;
  auto w = openPlace("cityDay");
  board(*w, "helmet", {0.38, 2.42, -1.6}, 1.3);
  auto k = cast(*w, "ken", {-0.45, 0, -0.3});
  start(k, "deadInside", "stand", 0.2);
  react(k, n4_helm, "sideEye", "", 0.7);
  k->live(*w);
  wear(*w, k, helmet("#e11d48", "#ffffff"), {0, 0.03, 0});
  auto c = gold::propCardboardBox(); c->pos = {0.62, 0, -0.55}; w->add(c);
  auto b = bird(*w, {0.62, 0.46, -0.55}, 1.35, -0.3);
  b->shades->visible = true; b->brows->visible = false; b->chain->visible = true;
  w->tick([=](double t, World&) { b->idle(t); double u = ease(up(t, n4_end, 0.2), "back"); b->look(-0.3, 0.05 - 0.08 * u, 0.15 * u); b->spread(0.6 * std::sin(PI * up(t, n4_end, 0.7))); });
  sparkle(*w, {0.62, 0.98, -0.20}, n4_end + 0.1);
  camWide(*w, {0.05, 0, -0.55}, -0.35);
  return w;
}
}  // namespace

RK_SCENE(episode_scene) {   // the lengths here are placeholders, the timing file written by `ep.py voice` rules
  return joinShots({
    {"s01_boss", 3, bossShot}, {"s02_walk", 3, walkShot}, {"s03_beg", 3, begShot}, {"s04_peck", 3, peckShot}, {"s05_pay", 3, payShot},
  });
}
