// gold_kit.h - the shot kit taken out of CS-EP04 "มาเฟียสะพานลอย". Everything here has been through a finished film.
// Use it with docs/08-CUT-3D-SHOTS-TH.md. Copied into each episode by `ep.py new`; signs/ sits next to it.
// Axes: x right, y up, z towards the camera. Metres. A standing figure's head is at about y = 1.45. Actors stand near z = -0.4 .. 0.
#pragma once
#include "gold_hacker_sets.h"
#include <fstream>
#include <filesystem>
#if __has_include("gold_engine.h")
#include "gold_engine.h"   // written by ep.py: what this copy of the engine can do
#else
#define GOLD_POOL 0
#define GOLD_CINE 0
namespace gold_engine { inline std::string person(const std::string& n) { return n; } inline std::string face(const std::string& n) { return n; } inline std::string pose(const std::string& n) { return n; } }
#endif
namespace gk {
using namespace rk;
using WorldP = std::shared_ptr<World>;
using ActorP = std::shared_ptr<Actor>;

inline Tex sign(const std::string& n) {   // Thai lettering shaped by libass (gen_signs.py)
  std::filesystem::path p = std::filesystem::path(std::filesystem::u8path(__FILE__)).parent_path() / "signs" / (n + ".rgba");
  std::ifstream in(p, std::ios::binary); if (!in) throw std::runtime_error("missing sign " + n);
  uint32_t w = 0, h = 0; in.read((char*)&w, 4); in.read((char*)&h, 4);
  auto t = std::make_shared<Texture>((int)w, (int)h); in.read((char*)t->c.px.data(), (std::streamsize)w * h * 4); t->dirty = true; return t;
}
inline N ball(vec3 r, vec3 p, Mat m, quat q = {}) { N n = mesh(sphereGeo(1, 26, 18), m, p, q); n->scl = r; return n; }
inline double pulse(double t, double a, double b) { return t >= a && t < b ? 1 : 0; }
inline double up(double t, double a, double d) { return clamp((t - a) / d); }

inline N goldChain() {
  N g = group(); Mat au = surf("#fbbf24", {.rough = 0.25, .metal = 0.7, .emit = 0.35, .local = true}), dk = surf("#b45309", {.local = true});
  N ring = mesh(torusGeo(0.118, 0.013, 10, 36), au); ring->rot = euler(PI / 2 + 0.42, 0, 0); g->add(ring);
  for (int i = -2; i <= 2; i++) {
    double a = i * 0.42; vec3 p{std::sin(a) * 0.125, -0.075 + 0.028 * std::abs(i), std::cos(a) * 0.125 + 0.012};
    N d = mesh(cylinderGeo(i ? 0.026 : 0.036, i ? 0.026 : 0.036, 0.014, 20), au, p, euler(PI / 2, 0, 0)); g->add(d);
    g->add(box({0.018, 0.026, 0.008}, p + vec3{0, 0, 0.009}, dk, {.r = 0.003}));
  }
  return g;
}

/** Common mynah as a little mob boss. Faces +z, feet on the origin, 0.56 m tall at scale 1. */
struct Bird {
  N node = group(), torso = group(), head = group(), jaw = group(), foldL, foldR, wingL = group(), wingR = group(), shades = group(), chain, eyes = group(), brows = group();
  double base = 1;
  explicit Bird(double s = 1, bool chick = false) : base(s) {
    Mat brown = surf(chick ? "#a9774b" : "#7a4a2a", {.local = true}), dark = surf(chick ? "#5b4a45" : "#23202a", {.local = true}), belly = surf(chick ? "#f0d9b5" : "#c99b6d", {.local = true});
    Mat yel = surf("#ffc21a", {.local = true}), org = surf("#f59300", {.local = true}), wht = surf("#ffffff", {.emit = 0.25, .local = true}), blk = surf("#0b0b10", {.rough = 0.3, .local = true}), wing = surf(chick ? "#8a5d3a" : "#54301c", {.local = true});
    node->scl = {s, s, s}; node->add(torso);
    torso->add(ball({0.135, 0.155, 0.15}, {0, 0.23, 0}, brown)); torso->add(ball({0.10, 0.115, 0.07}, {0, 0.205, 0.092}, belly));
    N tail = group(); tail->pos = {0, 0.17, -0.12}; tail->rot = euler(-0.45, 0, 0);
    tail->add(box({0.10, 0.022, 0.20}, {0, 0, -0.08}, wing, {.r = 0.008})); tail->add(box({0.104, 0.024, 0.04}, {0, 0, -0.18}, wht, {.r = 0.008})); torso->add(tail);
    for (int k : {-1, 1}) {
      node->add(bar({k * 0.055, 0.0, 0.01}, {k * 0.05, 0.11, 0}, 0.018, org, true));
      for (int j = -1; j <= 1; j++) node->add(bar({k * 0.055, 0.008, 0.01}, {k * 0.055 + j * 0.03, 0.006, 0.07}, 0.013, org, true));
      N f = group(); f->add(ball({0.035, 0.115, 0.115}, {k * 0.128, 0.225, -0.015}, wing, euler(0.35, 0, k * 0.12))); f->add(ball({0.012, 0.03, 0.055}, {k * 0.158, 0.19, 0.02}, wht)); torso->add(f); (k < 0 ? foldL : foldR) = f;
      N w = k < 0 ? wingL : wingR; w->pos = {k * 0.10, 0.29, -0.01};
      w->add(ball({0.17, 0.018, 0.085}, {k * 0.15, 0, 0}, wing)); w->add(ball({0.05, 0.02, 0.07}, {k * 0.19, 0.003, 0.01}, wht));
      for (int j = 0; j < 4; j++) w->add(ball({0.085, 0.012, 0.022}, {k * (0.25 + 0.012 * (3 - j)), 0, 0.045 - j * 0.036}, wing, euler(0, k * (0.10 + j * 0.13), 0)));
      w->visible = false; torso->add(w);
    }
    head->pos = {0, 0.41, 0.02}; torso->add(head);
    head->add(ball({0.112, 0.108, 0.108}, {0, 0, 0}, dark));
    for (int i = 0; i < 4; i++) head->add(bar({(i - 1.5) * 0.018, 0.09, 0.03 - i * 0.012}, {(i - 1.5) * 0.045, 0.155 + 0.012 * (i % 2), -0.02 - i * 0.012}, 0.018, dark, true));
    for (int k : {-1, 1}) {
      head->add(ball({0.052, 0.050, 0.03}, {k * 0.052, 0.012, 0.082}, yel, euler(0, k * 0.5, 0)));
      eyes->add(ball({0.038, 0.040, 0.022}, {k * 0.050, 0.016, 0.104}, wht, euler(0, k * 0.4, 0))); eyes->add(ball({0.015, 0.018, 0.010}, {k * 0.043, 0.012, 0.125}, blk));
      eyes->add(ball({0.005, 0.006, 0.004}, {k * 0.043 + 0.005, 0.019, 0.134}, wht));
      brows->add(box({0.075, 0.020, 0.022}, {k * 0.048, 0.056, 0.115}, blk, {.r = 0.006, .rot = {0, 0, k * 0.42}}));
    }
    head->add(eyes); head->add(brows);
    N beakTop = mesh(coneGeo(0.034, 0.13, 16), yel, {0, -0.028, 0.155}, euler(PI / 2 + 0.12, 0, 0)); head->add(beakTop);
    jaw->pos = {0, -0.045, 0.10}; jaw->add(mesh(coneGeo(0.024, 0.09, 14), org, {0, -0.004, 0.045}, euler(PI / 2 + 0.1, 0, 0))); head->add(jaw);
    Mat lens = surf("#08090d", {.rough = 0.15, .local = true, .env = 0.35}), rim = surf("#fbbf24", {.metal = 0.6, .emit = 0.3, .local = true});
    for (int k : {-1, 1}) { shades->add(box({0.094, 0.062, 0.02}, {k * 0.053, 0.014, 0.137}, lens, {.r = 0.012, .rot = {0, k * 0.25, 0}})); shades->add(bar({k * 0.10, 0.02, 0.125}, {k * 0.115, 0.02, 0.0}, 0.012, lens)); }
    shades->add(box({0.03, 0.012, 0.018}, {0, 0.028, 0.146}, rim)); shades->add(box({0.19, 0.008, 0.016}, {0, 0.048, 0.142}, rim)); head->add(shades); shades->visible = false;
    chain = goldChain(); chain->pos = {0, 0.325, 0.02}; torso->add(chain); chain->visible = false;
  }
  void fly(bool on, double t, double hz = 9) {
    wingL->visible = wingR->visible = on; foldL->visible = foldR->visible = !on;
    double a = 0.15 + 0.85 * std::sin(2 * PI * hz * t); wingL->rot = euler(0, 0, -a); wingR->rot = euler(0, 0, a);
  }
  void spread(double k) { wingL->visible = wingR->visible = k > 0.02; foldL->visible = foldR->visible = k <= 0.02; wingL->rot = euler(0, 0, 0.9 - 1.1 * k); wingR->rot = euler(0, 0, -0.9 + 1.1 * k); }
  void beak(double k) { jaw->rot = euler(0.55 * k, 0, 0); }
  void look(double yaw, double pitch = 0, double roll = 0) { head->rot = euler(pitch, yaw, roll); }
  void cute() { brows->visible = false; eyes->scl = {1.12, 1.18, 1.05}; }
  void blink(bool on) { eyes->scl.y = on ? 0.12 : 1; }
  void idle(double t, double seed = 0) { double b = std::sin(2.4 * t + seed); torso->scl = {1 + 0.012 * b, 1 - 0.012 * b, 1 + 0.012 * b}; }
};
inline std::shared_ptr<Bird> bird(World& w, vec3 at, double s = 1.25, double yaw = 0, bool chick = false) { auto b = w.keep(std::make_shared<Bird>(s, chick)); b->node->pos = at; b->node->rot = euler(0, yaw, 0); w.add(b->node); return b; }

/** City far below and behind: a road that runs away from us, a mall, towers, traffic. Deck level is y = 0. */
inline void cityBelow(N st, World& w, double y = -6.2) {
  st->add(box({420, 0.4, 420}, {0, y - 0.25, -150}, surf("#9aa58f", {.pattern = Pat::Grass}))); st->add(asphalt(-9, -190, 9, 30, y));
  for (double x : {-4.5, 4.5}) st->add(roadLine({x, 20}, {x, -170}, 0.16, "#f2eee4", 3, 4));
  for (int k : {-1, 1}) {
    st->add(box({5, 0.3, 200}, {k * 11.6, y + 0.02, -90}, surf("#cfc8ba", {.pattern = Pat::Paving, .w = 1, .h = 1})));
    for (int i = 0; i < 7; i++) w.add(tree({k * 11.6, y, -9.0 - i * 11}, {.h = 5.6 + (i * 7 % 3) * 0.5, .seed = i + k + 3.0, .detail = 0.5}));
    for (int i = 0; i < 6; i++) w.add(tower({k * (24.0 + (i % 2) * 5), y, -34.0 - i * 21}, 14, 14, 15.0 + (i * 5 + (k > 0 ? 3 : 0)) % 4 * 6.5, (i + (k > 0)) % 4));
  }
  st->add(box({26, 11, 14}, {-26, y + 5.5, -17}, surf("#e9e4d8", {.pattern = Pat::Block, .w = 2.4, .h = 1.2})));
  for (int i = 0; i < 4; i++) st->add(box({26.2, 0.7, 0.3}, {-26, y + 4 + i * 1.8, -9.9}, surf(i % 2 ? "#e4572e" : "#1f9e8f")));
  const char* cols[] = {"#d8382a", "#f2f2f2", "#2c50b4", "#ffd43b", "#1f9e8f", "#e879a6"};   // pink one: Bangkok taxi
  for (int i = 0; i < 9; i++) {
    N c = trafficCar(i % 3 ? "sedan" : "van", cols[i % 6]); double lane = (i % 4 - 1.5) * 4.4, z0 = -12.0 - i * 13; bool away = lane < 0; c->rot = euler(0, away ? PI / 2 : -PI / 2, 0); w.add(c);
    w.tick([=](double t, World&) { c->pos = {lane, y, z0 + (away ? -1 : 1) * 2.6 * t}; });
  }
}
/** The footbridge: green rail, posts, lamp beam. People walk along x, z from -1.2 to 1.2. */
inline N railing(double x0, double x1, double z, double y = 0) {
  N g = group(); Mat gr = surf("#1f8a5b", {.rough = 0.5}), dg = surf("#14613f", {.rough = 0.5});
  g->add(bar({x0, y + 1.08, z}, {x1, y + 1.08, z}, 0.075, gr, true)); g->add(bar({x0, y + 0.16, z}, {x1, y + 0.16, z}, 0.045, dg, true));
  for (double x = x0; x <= x1 + 0.01; x += 0.16) g->add(bar({x, y + 0.16, z}, {x, y + 1.06, z}, 0.022, dg));
  for (double x = x0; x <= x1 + 0.01; x += 1.92) g->add(box({0.09, 1.1, 0.09}, {x, y + 0.55, z}, gr, {.r = 0.01}));
  return g;
}
inline std::shared_ptr<World> bridge(const std::string& lk, vec3 sun, AirOpt air, const std::string& board = "", double bx = 0, double by = 2.42) {
  auto w = std::make_shared<World>(lk); w->sun(sun); w->look.face.cast = "#f0e6d8"; breathe(*w, air);
  N st = group();
  st->add(box({30, 0.3, 2.9}, {0, -0.15, 0}, surf("#c9c2b4", {.pattern = Pat::Paving, .w = 0.6, .h = 0.6}))); st->add(box({30, 0.55, 0.16}, {0, -0.3, -1.46}, surf("#e8e2d4")));
  st->add(box({30, 0.012, 0.16}, {0, 0.008, -1.1}, surf("#f2b91d")));
  st->add(railing(-9.6, 9.6, -1.3));
  Mat gr = surf("#1f8a5b", {.rough = 0.5});
  for (double x : {-4.9, -1.75, 1.75, 4.9}) st->add(bar({x, 0, -1.38}, {x, 3.15, -1.38}, 0.10, gr, true)); st->add(bar({-9, 3.15, -1.38}, {9, 3.15, -1.38}, 0.12, gr, true));
  cityBelow(st, *w); w->add(bake(st));
  if (!board.empty()) { w->add(box({1.40, 0.56, 0.05}, {bx, by, -1.40}, surf("#2b2f36"), {.r = 0.01})); w->add(decal(sign(board), 1.34, 0.506, {bx, by, -1.37}, {.emit = 0.12})); for (double k : {-0.5, 0.5}) w->add(bar({bx + k, by + 0.27, -1.40}, {bx + k, 3.12, -1.39}, 0.02, surf("#2b2f36"))); }
  w->nearShadow = {{0, 0.6, -0.4}, 8}; w->farShadow = {{0, -5, -30}, 110, 260};
  return w;
}
/** Foot of the stairs: flight going up away from us, pavement, trees. */
inline std::shared_ptr<World> stairs(const std::string& lk, vec3 sun, AirOpt air, double sx = 0) {
  auto w = std::make_shared<World>(lk); w->sun(sun); w->look.face.cast = "#f0e6d8"; breathe(*w, air);
  N st = group(); Mat conc = surf("#d6cfc0", {.pattern = Pat::Speckle}), nose = surf("#f2b91d"), gr = surf("#1f8a5b", {.rough = 0.5});
  st->add(box({160, 0.3, 160}, {0, -0.15, -40}, surf("#bfb6a6", {.pattern = Pat::Paving, .w = 0.9, .h = 0.9})));
  for (int i = 0; i < 18; i++) { double y = 0.17 * (i + 1), z = -1.9 - 0.3 * i; st->add(box({2.6, y, 0.31}, {sx, y / 2, z}, conc)); st->add(box({2.6, 0.03, 0.04}, {sx, y + 0.004, z + 0.14}, nose)); }
  for (int k : {-1, 1}) { double x = sx + k * 1.3; st->add(bar({x, 1.15, -1.8}, {x, 4.2, -7.1}, 0.08, gr, true)); for (int i = 0; i < 9; i++) st->add(bar({x, 0.34 * i, -1.9 - 0.6 * i}, {x, 1.2 + 0.34 * i, -1.9 - 0.6 * i}, 0.045, gr, true)); }
  st->add(box({30, 0.4, 3}, {sx, 2.95, -8.6}, conc)); st->add(railing(sx - 11.5, sx + 11.5, -9.6, 3.1));
  for (double x : {-6.0, 6.0}) st->add(box({0.9, 3, 0.9}, {sx + x, 1.5, -8.6}, conc));
  w->add(bake(st));
  for (int k : {-1, 1}) { w->add(tree({sx + k * 4.4, 0, -5.4}, {.h = 5.2, .seed = 5.0 + k, .detail = 0.8})); for (int i = 0; i < 3; i++) w->add(tower({sx + k * (12.0 + 9 * i), 0, -34.0 - 8 * i}, 11, 11, 17.0 + 7 * ((i + (k > 0)) % 3), i % 4)); }
  w->nearShadow = {{0, 0.6, -0.5}, 9}; return w;
}
/** Nest of twigs with a bowl; r = outer radius. */
inline N nest(double r = 0.27) {
  N g = group(); rng q(11); Mat c[3] = {surf("#8a5a2b"), surf("#b07a3c"), surf("#5f3c1d")};
  for (int i = 0; i < 230; i++) {
    double a = q() * 2 * PI, h = q(), R = r * (0.70 + 0.30 * std::sin(h * PI * 0.8 + 0.3)) * (0.93 + 0.12 * q()), l = r * (0.32 + 0.3 * q()); vec3 p{std::cos(a) * R, h * r * 0.52, std::sin(a) * R}, d{-std::sin(a), (q() - 0.5) * 0.55, std::cos(a)};
    g->add(bar(p - d * (l / 2), p + d * (l / 2), 0.010 + 0.007 * q(), c[i % 3]));
  }
  N in = mesh(cylinderGeo(r * 0.8, r * 0.55, r * 0.28, 28), surf("#6d451f"), {0, r * 0.14, 0}); g->add(in);
  return bake(g);
}
inline N egg(double s = 1) { return ball({0.060 * s, 0.080 * s, 0.060 * s}, {}, surf("#4fc3c9", {.rough = 0.5, .local = true})); }
/** Under the deck: concrete beams, a round pillar with a bracket for the nest at (0.42, 1.62, -1.15), the street beyond. */
inline std::shared_ptr<World> under(bool night) {
  auto w = std::make_shared<World>(night ? "night" : "cityDay"); if (!night) w->sun({-0.55, 0.42, -0.6}); w->look.face.cast = night ? "#c9d4f2" : "#efe3d2";
  breathe(*w, {.place = "city", .time = night ? "night" : "day", .strength = 0.7});
  N st = group(); Mat conc = surf("#a9a296", {.pattern = Pat::Speckle}), dk = surf("#8b857a", {.pattern = Pat::Speckle});
  st->add(box({80, 0.3, 70}, {0, -0.15, -20}, surf("#a79f90", {.pattern = Pat::Paving, .w = 0.9, .h = 0.9}))); st->add(asphalt(-40, -14, 40, -5, 0.012)); st->add(roadLine({-30, -9.5}, {30, -9.5}, 0.16, "#f2eee4", 2, 2));
  st->add(box({26, 0.45, 4.6}, {0, 3.45, -1.1}, conc)); for (double z : {-2.6, -1.1, 0.4}) st->add(box({26, 0.35, 0.3}, {0, 3.08, z}, dk));
  st->add(mesh(cylinderGeo(0.55, 0.55, 3.3, 36), conc, {0.62, 1.62, -1.95})); st->add(mesh(cylinderGeo(0.565, 0.565, 0.5, 36), surf("#f2b91d"), {0.62, 0.45, -1.95})); st->add(mesh(cylinderGeo(0.57, 0.57, 0.16, 36), surf("#22252b"), {0.62, 0.45, -1.95}));
  st->add(box({0.72, 0.07, 0.62}, {0.42, 1.56, -1.15}, surf("#5d6470", {.rough = 0.5, .metal = 0.4}), {.r = 0.01})); st->add(bar({0.42, 1.18, -1.42}, {0.42, 1.53, -0.95}, 0.05, surf("#5d6470")));
  w->add(bake(st));
  for (int i = 0; i < 5; i++) { w->add(tree({-13.0 + i * 6.2, 0, -16.5}, {.h = 5.4, .seed = i + 2.0, .detail = 0.5})); w->add(tower({-26.0 + i * 13, 0, -38}, 10, 10, 14.0 + (i * 3 % 4) * 6, i % 4)); }
  N n = nest(); n->pos = {0.42, 1.595, -1.15}; w->add(n);
  if (!night) w->lamps = {{{0.15, 2.25, -0.25}, hex("#ffdf9a"), 1.6, 3.2}};   // or the nest sits in the dark
  w->nearShadow = {{0, 1, -1}, 8}; return w;
}
/** A crash helmet that sits on a drawn head. Origin = middle of the head. */
inline N helmet(const std::string& col, const std::string& stripe) {
  N g = group(); Mat m = surf(col, {.rough = 0.35, .local = true, .env = 0.15}), s = surf(stripe, {.rough = 0.4, .local = true}), d = surf("#15171c", {.local = true});
  N dome = mesh(sphereGeo(0.36, 36, 18, 0, 2 * PI, 0, PI * 0.44), m); dome->scl = {1, 1.12, 1}; g->add(dome);
  N band = mesh(torusGeo(0.355, 0.022, 10, 44), d, {0, 0.072, 0}, euler(PI / 2, 0, 0)); g->add(band);
  g->add(box({0.40, 0.03, 0.16}, {0, 0.085, 0.37}, d, {.r = 0.012, .rot = {0.12, 0, 0}}));
  for (double x : {-0.055, 0.055}) { std::vector<vec3> p; for (int i = 0; i <= 10; i++) { double a = 0.12 + i * 0.135; p.push_back({x, std::sin(a) * 0.408, std::cos(a) * 0.366}); } g->add(mesh(tubeGeo(p, 0.017, 8), s)); }
  return g;
}
/** Sits on a still figure's head and follows it. */
inline void wear(World& w, std::shared_ptr<Actor> a, N hat, vec3 off = {}) { w.add(hat); double h = a->headAbove(); w.tick([=](double t, World&) { hat->pos = a->placeAt(t) + vec3{0, h, 0.02} + off; }); }
inline N plaster(double s = 1) { N g = group(); Mat m = surf("#f3c9a0", {.local = true}), p = surf("#fff3df", {.local = true}); for (int k : {-1, 1}) g->add(box({0.17 * s, 0.05 * s, 0.012}, {0, 0, k * 0.003}, m, {.r = 0.005, .rot = {0, 0, k * 0.7}})); g->add(box({0.05 * s, 0.05 * s, 0.02}, {0, 0, 0}, p, {.r = 0.004})); return g; }
/** Feathers that burst out at t0 and sink. */
inline void feathers(World& w, vec3 at, double t0, int n, double seed = 1, double k = 1) {
  rng q((int)(seed * 17)); Mat m[2] = {surf("#54301c", {.side = Side::Double, .local = true}), surf("#f7f2e8", {.side = Side::Double, .local = true})};
  for (int i = 0; i < n; i++) {
    N f = ball({0.018 * k, 0.062 * k, 0.005 * k}, at, m[i % 3 == 0]); w.add(f); vec3 v{(q() - 0.5) * 2.6 * k, 0.9 + q() * 1.6, (q() - 0.3) * 1.2 * k}; double p = q() * 6;
    w.tick([=](double t, World&) { double u = t - t0; f->visible = u > 0; if (u <= 0) return; double d = (1 - std::exp(-3 * u)) / 3; f->pos = at + v * d * 1.5 + vec3{0.07 * std::sin(4 * u + p), -0.42 * u * u / (1 + 0.6 * u), 0}; f->rot = euler(3 * u + p, 2 * u, 5 * std::sin(3 * u + p) * 0.4); });
  }
}

// ================================================================== acting: no field order to remember
/** Puts a figure on its feet at `at`. Give it start() next and finish with live(). */
inline ActorP cast(World& w, const std::string& who, vec3 at, double base = 0) { auto a = w.keep(std::make_shared<Actor>(gold_engine::person(who), ActorOpt{.at = at, .base = base, .fps = 60})); w.add(a->node); return a; }
/** How it looks on the first frame. yaw: -1.5 .. 1.5, positive looks to picture right. */
inline void start(ActorP a, const std::string& face, const std::string& pose, double yaw = 0) { a->key({.t = 0, .dur = 0, .face = gold_engine::face(face), .pose = gold_engine::pose(pose), .yaw = yaw}); }
/** The punch: at second t face and pose snap over with an overshoot. pose "" keeps the pose. pop 0.6 small, 0.9 normal, 1.2 huge. */
inline void react(ActorP a, double t, const std::string& face, const std::string& pose = "", double pop = 0.9) { a->key({.t = t, .dur = 0.12, .ease = "back", .face = gold_engine::face(face), .pose = gold_engine::pose(pose), .pop = pop}); }
/** Mouth moves from t0 to t1. mood: calm, worried, angry, shout. */
inline void say(ActorP a, double t0, double t1, const std::string& mood = "calm") { a->key({.t = t0, .dur = 0.08, .talk = mood}); a->key({.t = t1, .dur = 0.10, .talk = "off"}); }
/** Walks to `to`. A natural pace is about 1 m per second. */
inline void walkTo(ActorP a, double t, double dur, vec3 to) { a->key({.t = t, .dur = dur, .ease = "linear", .at = to, .walk = 1}); }
/** Sweat and tremble, 0 .. 1.2. */
inline void tremble(ActorP a, double t, double sweat = 1.0, double shake = 1.0) { a->key({.t = t, .dur = 0.12, .sweat = sweat, .shake = shake}); }

// ================================================================== cameras: numbers measured in EP04, faces stay above the captions (captions sit at 70 % of the height)
/** One figure from the waist up. side = how far the camera steps to the right (never 0: straight on looks flat). */
inline void camMedium(World& w, vec3 who, double side = 0.30, double creep = 0.13) { w.camera = cameraPath({{.t = 0, .p = {who.x + side, 1.50, who.z + 1.95}, .look = vec3{who.x + side * 0.3, 1.40, who.z - 0.2}, .fov = 63, .creep = creep}}); }
/** Face close-up, for the reaction right after a punchline. */
inline void camClose(World& w, vec3 who, double side = 0.22, double creep = 0.10) { w.camera = cameraPath({{.t = 0, .p = {who.x + side, 1.50, who.z + 1.35}, .look = vec3{who.x + side * 0.2, 1.36, who.z - 0.2}, .fov = 58, .creep = creep}}); }
/** Two or three figures and the place. who = the middle between them. */
inline void camWide(World& w, vec3 who, double side = 0.40, double creep = 0.14) { w.camera = cameraPath({{.t = 0, .p = {who.x + side, 1.55, who.z + 3.1}, .look = vec3{who.x + side * 0.2, 1.38, who.z - 0.2}, .fov = 62, .creep = creep}}); }
/** From knee height, looking up: arrivals, bosses, showing off. */
inline void camHero(World& w, vec3 who, double side = -0.45, double creep = 0.20) { w.camera = cameraPath({{.t = 0, .p = {who.x + side, 0.72, who.z + 2.6}, .look = vec3{who.x, 1.28, who.z}, .fov = 66, .creep = creep}}); }
/** A thing instead of a person. at = its middle, size = its height in metres. */
inline void camProp(World& w, vec3 at, double size = 0.6, double side = 0.25, double creep = 0.08) { double d = 1.1 + size * 2.2; w.camera = cameraPath({{.t = 0, .p = {at.x + side, at.y + 0.12, at.z + d}, .look = vec3{at.x, at.y - 0.10, at.z}, .fov = 56, .creep = creep}}); }
/** Starts wide and jumps in on `who` at second t (put the punch word there). */
inline void camPunch(World& w, vec3 who, double t, double side = 0.35) { w.camera = cameraPath({{.t = 0, .p = {who.x + side + 0.1, 1.55, who.z + 2.9}, .look = vec3{who.x + side * 0.2, 1.38, who.z - 0.2}, .fov = 62, .creep = 0.08}, {.t = t, .p = {who.x + side * 0.6, 1.50, who.z + 1.45}, .look = vec3{who.x, 1.36, who.z - 0.2}, .fov = 58, .move = 0.35, .creep = 0.06, .ease = "back"}}); }
/** Adds an impact shake at t0 to the camera that is already set. Call it last. */
inline void camShake(World& w, double t0, double amp = 0.035) { auto old = w.camera; w.camera = [=](double t, Camera& c) { old(t, c); if (t < t0) return; double s = amp * std::sin(47 * (t - t0)) * std::exp(-3.0 * (t - t0)); c.pos = c.pos + vec3{s, s * 0.6, 0}; }; }

// ================================================================== more places
/** Open ground with three layers of depth already behind it. Put your own things between z = -4 and z = 0.5. look: cityDay, golden, night ... */
inline WorldP openPlace(const std::string& lk = "cityDay", const std::string& groundHex = "#c9c2b4", vec3 sun = {0.5, 0.78, 0.6}) {
  auto w = std::make_shared<World>(lk); if (lk != "night" && lk != "roomNight") w->sun(sun); w->look.face.cast = "#f0e6d8"; breathe(*w, {.place = "city", .time = lk == "night" ? "night" : lk == "golden" ? "golden" : "day", .strength = 0.6});
  N st = group(); st->add(box({160, 0.3, 160}, {0, -0.15, -40}, surf(groundHex, {.pattern = Pat::Paving, .w = 0.9, .h = 0.9}))); st->add(asphalt(-60, -15, 60, -8, 0.012)); st->add(roadLine({-40, -11.5}, {40, -11.5}, 0.16, "#f2eee4", 2, 2)); w->add(bake(st));
  for (int i = 0; i < 6; i++) { w->add(tree({-13.0 + i * 5.2, 0, -6.6 - i % 2}, {.h = 4.6, .seed = i + 2.0, .detail = 0.6})); w->add(tower({-30.0 + i * 12, 0, -36}, 10, 10, 13.0 + (i * 5 % 4) * 6, i % 4)); }
  if (lk == "night") { w->look.expo = 1.45; w->lamps = {{{-1.0, 2.8, 1.0}, hex("#ffb45e"), 3.2, 7.0}, {{2.2, 2.6, -1.8}, hex("#7fd4ff"), 1.8, 6.0}}; }
  if (lk == "golden") { w->look.sun.k *= 0.58; w->look.bloom *= 0.45; }
  w->nearShadow = {{0, 0.6, -0.5}, 9}; return w;
}
/** A board with Thai lettering from episode.json "signs". Its texture is 900 x 340. w = width in metres. */
inline void board(World& w, const std::string& id, vec3 at, double width = 1.34) { double h = width * 340 / 900; w.add(box({width + 0.06, h + 0.055, 0.05}, at + vec3{0, 0, -0.03}, surf("#2b2f36"), {.r = 0.01})); w.add(decal(sign(id), width, h, at, {.emit = 0.12})); }

/** Calms burnt-out white: golden light, shops, white floors. Call right after the place is made. k = 1 changes nothing. */
inline void softLight(World& w, double k = 0.6) { w.look.sun.k *= k; w.look.bloom *= k * 0.8; for (auto& l : w.lamps) l.k *= k; }

// ================================================================== comic effects
/** A brawl nobody sees: puffs, limbs, stars. at = its middle, s = 1 is about 2 m wide. It grows at t0. */
inline void fightCloud(World& w, vec3 at, double t0 = 0, double s = 1) {
  N cl = group(); w.add(cl); Mat puff = surf("#fff8ea", {.emit = 0.18, .local = true}), limb = surf("#2a2228", {.local = true}), red = surf("#d8202f", {.local = true}), yel = surf("#ffd43b", {.emit = 0.7, .local = true}); struct P { N n; vec3 p; double r, f; }; std::vector<P> ps; rng q(5);
  for (int i = 0; i < 22; i++) { double a = q() * 2 * PI, r = 0.75 * std::sqrt(q()); vec3 p{std::cos(a) * r * 1.25, std::sin(a) * r * 0.85, (q() - 0.5) * 0.7}; N n = ball({1, 1, 1}, p, puff); cl->add(n); ps.push_back({n, p, 0.32 + 0.2 * q(), 5 + 6 * q()}); }
  std::vector<N> ls, ss; for (int i = 0; i < 6; i++) { N l = group(); l->add(bar({0, 0, 0}, {0, 1.62, 0}, 0.075, limb, true)); l->add(ball({0.11, 0.11, 0.11}, {0, 1.65, 0}, i % 2 ? limb : red)); cl->add(l); ls.push_back(l); }
  for (int i = 0; i < 5; i++) { std::vector<vec2> pts; for (int k = 0; k < 10; k++) { double a = k * PI / 5, r = k % 2 ? 0.09 : 0.21; pts.push_back({std::sin(a) * r, std::cos(a) * r}); } N n = mesh(extrudeGeo(Shape(pts), {.depth = 0.05}), yel); cl->add(n); ss.push_back(n); }
  w.tick([=](double T, World&) {
    double t = T - t0; cl->visible = t > 0; if (t <= 0) return; double k0 = s * ease(up(t, 0, 0.18), "back"); cl->pos = at + vec3{0.10 * s * std::sin(17 * t), 0.06 * s * std::sin(23 * t), 0}; cl->scl = {k0, k0, k0};
    for (auto& p : ps) { double k = p.r * (1 + 0.22 * std::sin(p.f * t * 2 + p.p.x * 9)); p.n->scl = {k, k, k}; p.n->pos = p.p + vec3{0.10 * std::sin(p.f * t), 0.10 * std::cos(p.f * 1.3 * t), 0}; }
    for (size_t i = 0; i < ls.size(); i++) { int step = (int)std::floor(t * 9 + i * 0.37); rng r(step * 13 + (int)i * 7 + 1); ls[i]->rot = euler(0, 0, r() * 2 * PI); ls[i]->scl = {1, 0.75 + 0.35 * r(), 1}; ls[i]->visible = r() < 0.7; }
    for (size_t i = 0; i < ss.size(); i++) { double v = t * 1.5 + i * 0.2, u = std::fmod(v, 1.0), a = i * 1.9 + std::floor(v) * 2.3; ss[i]->pos = vec3{0, 0, 0.6} + vec3{std::cos(a), std::sin(a) * 0.75, 0} * (1.0 + 0.7 * u); ss[i]->rot = euler(0, 0, 5 * t); double k = 1.1 * std::sin(PI * u); ss[i]->scl = {k, k, k}; }
  });
}
/** Z letters rising from `at` once t0 has passed. */
inline void zzz(World& w, vec3 at, double t0) {
  Mat z = surf("#cfe4ff", {.emit = 0.9, .local = true});
  for (int i = 0; i < 3; i++) { N n = group(); n->add(bar({-0.05, 0.06, 0}, {0.05, 0.06, 0}, 0.02, z)); n->add(bar({0.05, 0.06, 0}, {-0.05, -0.06, 0}, 0.02, z)); n->add(bar({-0.05, -0.06, 0}, {0.05, -0.06, 0}, 0.02, z)); w.add(n);
    w.tick([=](double t, World&) { double u = std::fmod(std::max(0.0, t - t0) * 0.6 + i / 3.0, 1.0), k = 0.5 + 0.9 * u; n->visible = t > t0; n->pos = at + vec3{0.16 * u + 0.03 * std::sin(6 * u), 0.5 * u, 0}; n->scl = {k, k, k}; }); }
}
/** One flash of light on gold, glasses, teeth. */
inline void sparkle(World& w, vec3 at, double t0, double size = 0.35) { Star* s = w.keep(std::make_shared<Star>()).get(); w.add(s->node); w.lateTick([=](double t, World& q) { s->show(std::sin(PI * up(t, t0, 0.55)), at, size, q); }); }
/** The bird boss drops his sunglasses onto his beak; they land at second t. */
inline void shadesDrop(World& w, std::shared_ptr<Bird> b, double t) { w.tick([=](double T, World&) { b->shades->visible = T > t - 0.20; b->brows->visible = T < t; b->shades->pos = {0, lerp(0.75, 0, ease(up(T, t - 0.20, 0.20), "in")), 0}; }); }
/** Bird flies from its perch to `to` and pecks there. It lands at second t, stops hammering at `until` and keeps hovering. */
inline void peck(World& w, std::shared_ptr<Bird> b, vec3 to, double t, double until = 1e9) {
  vec3 a = b->node->pos; double side = to.x < a.x ? -1 : 1;
  w.tick([=](double T, World&) { double go = t - 0.47; b->fly(T > go, T, 8); if (T < go) { b->idle(T); return; } double u = ease(up(T, go, 0.47), "in"), k = T > t && T < until ? std::abs(std::sin(PI * 5.2 * (T - t))) : 0; vec3 p = mix(a, to, u) + vec3{0, 0.75 * std::sin(PI * u), 0.2 * std::sin(PI * u)};
    b->node->pos = p + vec3{-side * 0.05 * k, 0.15 * k, 0}; b->node->rot = quat::axis({0, 1, 0}, side * lerp(0.6, 1.1, u)) * quat::axis({1, 0, 0}, lerp(0.2, 1.1 - 0.45 * k, u)); b->look(0, 0.15 - 0.3 * k); b->beak(k); });
}
}  // namespace gk
