// gold_sets.h — Pre-calibrated 3-Zone Sets & Helpers for Cartoon-Shorts Gold Studio
// Drop this header next to your episode's <scene>.cpp and #include "gold_sets.h"
//
// 3-ZONE VERTICAL LAYOUT GUARANTEE (1080x1920):
//   1. Top Screen/Sign Zone (0..28% Y): Wall Dashboard centered at y = 2.26 m (NEVER blocked by actor heads!)
//   2. Actor Face Zone      (28..60% Y): Camera at y = 1.40..1.46 m looking at y = 1.28..1.34 m; desk monitor shifted left (x = -0.64, y = 0.97)
//   3. Thai Subtitle Zone   (62..78% Y): Desk front / floor / street kept free of faces and text signs!
#pragma once
#include "kit.h"
#include "kit/truck.h"
#include <cmath>
#include <string>

namespace gold {
using namespace rk;

inline Tex makeSignTex(int w, int h, const std::string& bg, const std::string& border,
                       const std::string& line1, const std::string& col1, int sz1,
                       const std::string& line2, const std::string& col2, int sz2,
                       const std::string& badge = "", const std::string& badgeBg = "#d9362e") {
  return tex(w, h, [=](Canvas& c) {
    c.fillStyle(border); c.fillRect(0, 0, w, h);
    c.fillStyle(bg); c.fillRect(10, 10, w - 20, h - 20);
    if (!badge.empty()) {
      c.fillStyle(badgeBg); c.fillRect(24, 22, w - 48, 56);
      c.font("ArchivoBlack-Regular", 34); c.textAlign("center");
      c.fillStyle("#ffffff"); c.fillText(badge, w * 0.5, 62);
    }
    double y1 = badge.empty() ? h * 0.40 : h * 0.54;
    double y2 = badge.empty() ? h * 0.76 : h * 0.83;
    c.font("Anton-Regular", sz1); c.textAlign("center");
    c.fillStyle(col1); c.fillText(line1, w * 0.5, y1);
    if (!line2.empty()) {
      c.font("ArchivoBlack-Regular", sz2); c.textAlign("center");
      c.fillStyle(col2); c.fillText(line2, w * 0.5, y2);
    }
  });
}

enum class OfficeMood { Day, NightBlue, GoldMorning, RedAlarm, ThreeAM };

struct GoldOffice {
  std::shared_ptr<World> w;
  N leverPivot;
  N meterGreen;
  N meterRed;
  N cableNode;
  N deployBtn;
  N screenDecal;
};

inline GoldOffice makeGoldOffice(OfficeMood mood, const Tex& screenTex) {
  GoldOffice st;
  std::string lookName = (mood == OfficeMood::Day) ? "office"
                       : (mood == OfficeMood::GoldMorning) ? "golden"
                       : "roomNight";
  st.w = std::make_shared<World>(lookName);
  World& w = *st.w;

  // Always lift face.cast so 2D faces never turn muddy grey in indoor shade!
  if (mood == OfficeMood::Day) {
    w.sun({0.52, 0.78, 0.62});
    w.look.face.cast = "#f0e6d8";
    breathe(w, {.place = "room", .strength = 0.55});
  } else if (mood == OfficeMood::GoldMorning) {
    w.sun({0.58, 0.52, 0.62});
    w.look.bloom = 0.14;
    w.look.face.cast = "#f7ead4";
    breathe(w, {.place = "room", .time = "golden", .strength = 0.65});
  } else {
    w.look.face.cast = (mood == OfficeMood::RedAlarm) ? "#f2c6c6" : "#dce2f5";
    breathe(w, {.place = "room", .time = "night", .strength = 0.75});
  }

  Mat wallMat = surf((mood == OfficeMood::Day || mood == OfficeMood::GoldMorning) ? "#5a7094" : "#2b3752");
  Mat floorMat = surf("#8b5d3e", {.pattern = Pat::Planks, .w = 1.8, .h = 0.18});
  Mat trimMat = surf("#ede6d6");
  Mat deskWood = surf("#9e6b43", {.pattern = Pat::Planks, .w = 1.5, .h = 0.2});
  Mat darkSteel = surf("#232834", {.rough = 0.45, .metal = 0.4});
  Mat rackBody = surf("#1b212c", {.pattern = Pat::Metal, .w = 0.6, .h = 0.6, .rough = 0.48, .metal = 0.5});
  Mat cyanGlow = surf("#29e3ff", {.emit = 1.35});
  Mat greenGlow = surf("#2ee86e", {.emit = 1.25});
  Mat redGlow = surf("#ff3333", {.emit = 1.45});
  Mat mugRed = surf("#d93b2b", {.rough = 0.4});

  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, floorMat));
  stat->add(box({11, 0.14, 0.06}, {0, 0.07, -2.36}, trimMat));
  stat->add(wall(-5.5, 5.5, 0, 4.6, -2.4, {{1.55, 1.05, 3.35, 2.85}}, 0.22, wallMat));
  for (double x : {1.55, 2.45, 3.35}) stat->add(box({0.07, 1.86, 0.09}, {x, 1.95, -2.36}, trimMat));
  for (double y : {1.05, 1.95, 2.85}) stat->add(box({1.86, 0.07, 0.09}, {2.45, y, -2.36}, trimMat));
  stat->add(tower({3.5, -6, -18}, 6.5, 6.5, 22, 0, 1));
  stat->add(tower({-2.0, -6, -24}, 7.0, 7.0, 26, 2, 0));

  // Server rack on far left
  stat->add(box({0.82, 2.15, 0.58}, {-1.85, 1.075, -1.95}, rackBody, {.r = 0.02}));
  for (int i = 0; i < 5; i++) {
    double y = 0.45 + i * 0.32;
    stat->add(box({0.66, 0.16, 0.04}, {-1.85, y, -1.65}, darkSteel));
    stat->add(box({0.14, 0.045, 0.05}, {-2.05, y, -1.64}, (mood == OfficeMood::RedAlarm) ? redGlow : cyanGlow));
    stat->add(box({0.08, 0.045, 0.05}, {-1.78, y, -1.64}, greenGlow));
  }

  // Wall dashboard raised to y = 2.26 m so actor heads (y ~ 1.50 m) NEVER block the main headline!
  stat->add(box({2.18, 1.32, 0.09}, {-0.15, 2.26, -2.31}, darkSteel, {.r = 0.02}));
  stat->add(box({0.34, 0.44, 0.14}, {-1.32, 1.38, -2.28}, surf("#b82924"), {.r = 0.015}));

  // Desk with low-left monitor (x = -0.64, y = 0.97) so centre actor faces stay 100% unobstructed
  stat->add(box({2.15, 0.075, 0.88}, {0.0, 0.76, -0.35}, deskWood, {.r = 0.02}));
  for (double x : {-0.95, 0.95})
    for (double z : {-0.70, 0.00})
      stat->add(box({0.07, 0.74, 0.07}, {x, 0.37, z}, darkSteel));
  stat->add(box({0.54, 0.32, 0.04}, {-0.64, 0.97, -0.54}, darkSteel, {.r = 0.01}));
  stat->add(box({0.08, 0.14, 0.08}, {-0.64, 0.82, -0.54}, darkSteel));
  stat->add(box({0.46, 0.025, 0.18}, {0.05, 0.805, -0.22}, darkSteel, {.r = 0.005}));
  stat->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 18), mugRed, {0.68, 0.855, -0.18}));

  w.add(bake(stat));

  st.screenDecal = decal(screenTex, 1.98, 1.12, {-0.15, 2.26, -2.25}, {.emit = 0.85});
  w.add(st.screenDecal);

  w.add(box({1.96, 0.11, 0.06}, {-0.15, 1.50, -2.26}, darkSteel));
  st.meterGreen = box({1.88, 0.07, 0.07}, {-0.15, 1.50, -2.24}, surf("#2ee86e", {.emit = 1.1, .local = true}));
  st.meterRed = box({1.88, 0.07, 0.07}, {-0.15, 1.50, -2.24}, surf("#ff2a2a", {.emit = 1.4, .local = true}));
  st.meterRed->visible = false;
  w.add(st.meterGreen);
  w.add(st.meterRed);

  st.leverPivot = group();
  st.leverPivot->pos = {-1.32, 1.33, -2.20};
  st.leverPivot->add(bar({0, 0, 0}, {0, 0.22, 0.14}, 0.035, darkSteel, true));
  st.leverPivot->add(mesh(sphereGeo(0.055, 16, 12), surf("#ff382e", {.rough = 0.35, .local = true}), {0, 0.23, 0.15}));
  w.add(st.leverPivot);

  Geo cableGeo = tubeGeo({{-1.50, 1.15, -1.66}, {-1.15, 0.62, -1.45}, {-0.68, 0.72, -1.62}, {-0.35, 1.26, -2.22}}, 0.032, 10, 28, false);
  st.cableNode = mesh(cableGeo, surf("#ff7b1c", {.emit = 0.95, .local = true}));
  st.cableNode->visible = false;
  w.add(st.cableNode);

  st.deployBtn = box({0.18, 0.06, 0.16}, {0.42, 0.82, -0.22}, surf("#25e866", {.emit = 1.2, .local = true}), {.r = 0.015});
  w.add(st.deployBtn);

  if (mood == OfficeMood::Day) {
    w.lamps = {{{0.0, 2.5, 0.4}, hex("#fff0d6"), 1.15, 8.0}};
  } else if (mood == OfficeMood::GoldMorning) {
    w.lamps = {{{0.2, 2.4, 0.5}, hex("#ffe09e"), 1.35, 9.0}};
  } else if (mood == OfficeMood::NightBlue) {
    w.lamps = {{{-0.1, 1.35, 0.15}, hex("#7be0ff"), 1.15, 5.5}, {{-1.8, 1.6, -1.1}, hex("#2ad4ff"), 0.85, 4.5}};
  } else if (mood == OfficeMood::RedAlarm) {
    w.lamps = {{{0.0, 2.2, 0.4}, hex("#ff2e2e"), 2.2, 9.0}, {{-1.2, 1.4, -0.4}, hex("#ff4a3d"), 1.4, 6.0}};
  } else {
    w.lamps = {{{-0.05, 1.28, 0.18}, hex("#ffb86c"), 0.95, 4.8}};
  }

  w.nearShadow = {{0, 0.6, -0.8}, 11};
  return st;
}

/** Places a glowing freestanding street neon sign cleanly in front of cityStreet() shops (z = 7.65, facing camera at -z). */
inline void addStreetNeonSign(World& w, double x, const std::string& line1, const std::string& line2,
                              const std::string& borderCol = "#29e3ff") {
  Tex neon = makeSignTex(512, 240, "#0b1324", borderCol, line1, borderCol, 78, line2, "#2ee86e", 44);
  w.add(bar({x, WALK_Y, 7.65}, {x, 1.55, 7.65}, 0.08, surf("#1e293b"), true));
  w.add(box({2.25, 1.05, 0.14}, {x, 2.05, 7.65}, surf("#0f172a"), {.r = 0.02}));
  w.add(decal(neon, 2.10, 0.92, {x, 2.05, 7.56}, {.rot = {0, PI, 0}, .emit = 1.35}));
}

}  // namespace gold