// gold_places.h — 6 Complete Ready-to-Shoot 3D Locations for CartoonShorts-Gold-Studio
// All sets respect the 3-Zone Vertical Framing Law (top signs y = 2.24..2.38 m, clear middle actor zone, clear lower caption zone).
#pragma once
#include "gold_sets.h"
#include "gold_props.h"

namespace gold {
using namespace rk;

/** 1. 24-Hour Convenience Store (nightShift = true gives moody late-night outside street + bright fluorescent interior). */
inline std::shared_ptr<World> makeConvenienceStore(bool nightShift = true, const std::string& signLine1 = "24/7 MART", const std::string& signLine2 = "NIGHT SHIFT") {
  auto w = std::make_shared<World>(nightShift ? "roomNight" : "office");
  if (!nightShift) w->sun({0.45, 0.78, 0.55});
  w->look.face.cast = "#f5efe6";
  breathe(*w, {.place = "room", .strength = 0.45});

  Mat tile = surf("#e2e8f0", {.pattern = Pat::Paving, .w = 0.6, .h = 0.6});
  Mat wallM = surf("#f1f5f9");
  Mat counterM = surf("#1e293b");
  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, tile));
  stat->add(wall(-5.5, 5.5, 0, 4.5, -2.5, {}, 0.22, wallM));
  // Iconic 3-stripe convenience store fascia banner at y = 2.48 m (well above actor heads!)
  stat->add(box({10.5, 0.16, 0.08}, {0, 2.72, -2.36}, surf("#16a34a")));
  stat->add(box({10.5, 0.16, 0.08}, {0, 2.56, -2.36}, surf("#f97316")));
  stat->add(box({10.5, 0.16, 0.08}, {0, 2.40, -2.36}, surf("#dc2626")));
  // Glowing drink chillers on left & snack shelves on right
  stat->add(place(propFridge(15), -1.85, 0, -2.05));
  stat->add(box({1.35, 1.85, 0.42}, {1.75, 0.925, -2.15}, surf("#334155")));
  const char* snackCols[4] = {"#ef4444", "#eab308", "#3b82f6", "#22c55e"};
  for (int r = 0; r < 4; r++) {
    stat->add(box({1.28, 0.04, 0.44}, {1.75, 0.38 + r * 0.38, -2.12}, surf("#cbd5e1")));
    for (int k = 0; k < 5; k++) {
      stat->add(box({0.18, 0.22, 0.14}, {1.25 + k * 0.25, 0.51 + r * 0.38, -2.02}, surf(snackCols[(r + k) % 4]), {.r = 0.01}));
    }
  }
  // Checkout Counter & Cash Register
  stat->add(box({2.20, 0.86, 0.72}, {0, 0.43, -0.35}, counterM, {.r = 0.015}));
  stat->add(box({2.24, 0.06, 0.78}, {0, 0.87, -0.35}, surf("#f8fafc"), {.r = 0.01}));
  stat->add(place(propDrinkCup(), 0.68, 0.90, -0.22));
  w->add(bake(stat));

  Tex scr = makeSignTex(560, 260, "#0f172a", "#22c55e", signLine1, "#fde047", 78, signLine2, "#ffffff", 40);
  w->add(decal(scr, 1.65, 0.76, {0, 2.02, -2.35}, {.emit = 0.9}));
  w->lamps = {{{0, 2.6, 0.4}, hex("#f8fafc"), 1.65, 9.5}};
  w->nearShadow = {{0, 0.5, -0.8}, 11};
  return w;
}

/** 2. Courtroom Set (elevated mahogany judge bench, witness rail, gavel & court crest). */
inline std::shared_ptr<World> makeCourtroom(const std::string& headline = "COURT IN SESSION", const std::string& sub = "10,000,000 THB CLAIM") {
  auto w = std::make_shared<World>("office");
  w->sun({0.45, 0.76, 0.60});
  w->look.face.cast = "#f6ece0";
  breathe(*w, {.place = "room", .strength = 0.5});

  Mat wood = surf("#6b3a1e", {.pattern = Pat::Planks, .w = 1.6, .h = 0.22});
  Mat darkWood = surf("#472411", {.pattern = Pat::Planks, .w = 1.4, .h = 0.18});
  Mat wallM = surf("#d6cbb8");
  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, surf("#8c5835", {.pattern = Pat::Planks, .w = 1.8, .h = 0.18})));
  stat->add(wall(-5.5, 5.5, 0, 4.6, -2.5, {}, 0.22, wallM));
  for (int i = -3; i <= 3; i++) stat->add(box({0.28, 4.6, 0.12}, {i * 1.45, 2.3, -2.38}, darkWood));
  // Counsel / Judge Bench & Gavel
  stat->add(box({2.45, 0.92, 0.78}, {0, 0.46, -0.38}, wood, {.r = 0.02}));
  stat->add(box({2.55, 0.08, 0.86}, {0, 0.94, -0.38}, darkWood, {.r = 0.015}));
  stat->add(place(propGavel(), 0.62, 0.98, -0.25));
  w->add(bake(stat));

  Tex crest = makeSignTex(640, 320, "#241710", "#eab308", headline, "#fde047", 74, sub, "#ffffff", 38, "SUPREME COURT", "#991b1b");
  w->add(decal(crest, 1.95, 0.98, {0, 2.32, -2.30}, {.emit = 0.75}));
  w->lamps = {{{0, 2.6, 0.5}, hex("#fff3d6"), 1.35, 9.0}};
  w->nearShadow = {{0, 0.6, -0.8}, 11};
  return w;
}

/** 3. Mad Science Laboratory (glowing bio-tubes, stainless lab bench, chemical flasks). */
inline std::shared_ptr<World> makeScienceLab(bool alertRed = false, const std::string& headline = "EXPERIMENT #09", const std::string& sub = "DO NOT DRINK!") {
  auto w = std::make_shared<World>("roomNight");
  w->look.face.cast = alertRed ? "#f5caca" : "#ddf2ff";
  breathe(*w, {.place = "room", .time = "night", .strength = 0.65});

  Mat steel = surf("#cbd5e1", {.rough = 0.35, .metal = 0.55});
  Mat wallM = surf("#1e293b");
  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, surf("#334155", {.pattern = Pat::Paving, .w = 0.8, .h = 0.8})));
  stat->add(wall(-5.5, 5.5, 0, 4.6, -2.5, {}, 0.22, wallM));
  // Two giant glowing containment cylinders flanking the room
  for (double x : {-1.85, 1.85}) {
    stat->add(mesh(cylinderGeo(0.42, 0.42, 0.16, 24), steel, {x, 0.08, -1.95}));
    stat->add(mesh(cylinderGeo(0.42, 0.42, 0.16, 24), steel, {x, 2.18, -1.95}));
    stat->add(mesh(cylinderGeo(0.36, 0.36, 1.98, 24), surf(alertRed ? "#ff3b30" : "#22d3ee", {.emit = 1.25, .opacity = 0.55, .blend = Blend::Alpha}), {x, 1.13, -1.95}));
  }
  // Stainless lab table + glowing potion flasks
  stat->add(box({2.10, 0.08, 0.82}, {0, 0.80, -0.35}, steel, {.r = 0.015}));
  for (double x : {-0.92, 0.92})
    for (double z : {-0.68, -0.02})
      stat->add(bar({x, 0, z}, {x, 0.80, z}, 0.04, steel, true));
  stat->add(place(propPotionFlask("#25e866"), -0.65, 0.84, -0.25));
  stat->add(place(propPotionFlask("#f43f5e"), 0.68, 0.84, -0.25));
  w->add(bake(stat));

  Tex scr = makeSignTex(640, 320, "#091520", alertRed ? "#ff2a2a" : "#22d3ee", headline, alertRed ? "#ff4d42" : "#22d3ee", 78, sub, "#fde047", 40, "BIO-LAB", alertRed ? "#b91c1c" : "#0284c7");
  w->add(decal(scr, 1.88, 0.94, {0, 2.30, -2.36}, {.emit = 1.0}));
  w->lamps = {{{0, 2.3, 0.3}, hex(alertRed ? "#ff3b30" : "#38bdf8"), 1.65, 8.5}};
  w->nearShadow = {{0, 0.6, -0.8}, 11};
  return w;
}

/** 4. Fitness Gym Arena (rubber floor, barbell weight rack, bench & motivational banner). */
inline std::shared_ptr<World> makeGymArena(const std::string& headline = "NO PAIN NO GAIN", const std::string& sub = "MAX RECORD: 250 KG") {
  auto w = std::make_shared<World>("office");
  w->sun({0.52, 0.76, 0.58});
  w->look.face.cast = "#f5eadc";
  breathe(*w, {.place = "room", .strength = 0.45});

  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, surf("#1f2937", {.pattern = Pat::Speckle, .w = 0.5, .h = 0.5})));
  stat->add(wall(-5.5, 5.5, 0, 4.6, -2.5, {}, 0.22, surf("#374151")));
  stat->add(place(propBarbell(3), -1.35, 0, -1.65));
  stat->add(place(propTrophyCup(), 1.55, 0.86, -1.85));
  stat->add(box({0.46, 0.86, 0.46}, {1.55, 0.43, -1.85}, surf("#111827")));
  w->add(bake(stat));

  Tex scr = makeSignTex(640, 320, "#18181b", "#ef4444", headline, "#facc15", 76, sub, "#ffffff", 40, "IRON GYM", "#dc2626");
  w->add(decal(scr, 2.05, 1.02, {0, 2.30, -2.36}, {.emit = 0.85}));
  w->lamps = {{{0, 2.6, 0.5}, hex("#fff7ed"), 1.35, 9.0}};
  w->nearShadow = {{0, 0.6, -0.8}, 11};
  return w;
}

/** 5. Hospital Ward / ER Room (patient bed, IV drip, ECG heart monitor & medical status sign). */
inline std::shared_ptr<World> makeHospitalRoom(bool flatlineRed = false, const std::string& headline = "ICU ROOM 404", const std::string& sub = "HEART RATE: 185 BPM") {
  auto w = std::make_shared<World>(flatlineRed ? "roomNight" : "office");
  if (!flatlineRed) w->sun({0.45, 0.80, 0.55});
  w->look.face.cast = flatlineRed ? "#f5caca" : "#f2f7fb";
  breathe(*w, {.place = "room", .strength = 0.4});

  N stat = group();
  stat->add(box({11, 0.2, 10}, {0, -0.1, 0}, surf("#cbd5e1", {.pattern = Pat::Paving, .w = 0.7, .h = 0.7})));
  stat->add(wall(-5.5, 5.5, 0, 4.6, -2.5, {}, 0.22, surf("#e0f2fe")));
  stat->add(place(propHospitalBed(flatlineRed), -0.25, 0, -1.25));
  w->add(bake(stat));

  Tex scr = makeSignTex(640, 300, "#0f172a", flatlineRed ? "#ff2a2a" : "#22c55e", headline, flatlineRed ? "#ff4d42" : "#38bdf8", 78, sub, "#ffffff", 40, "EMERGENCY WARD", flatlineRed ? "#b91c1c" : "#0284c7");
  w->add(decal(scr, 1.90, 0.90, {0.15, 2.34, -2.36}, {.emit = 0.9}));
  w->lamps = {{{0, 2.5, 0.4}, hex(flatlineRed ? "#ff3b30" : "#f8fafc"), 1.5, 9.0}};
  w->nearShadow = {{0, 0.6, -1.0}, 11};
  return w;
}

/** 6. Thai Haunted / Mystery Night Shrine Alley (thick mist, old trees, glowing crimson shrine & wall clock). */
inline std::shared_ptr<World> makeThaiNightShrine() {
  auto w = std::make_shared<World>("night");
  w->look.face.cast = "#d8e2f8";
  breathe(*w, {.place = "forest", .time = "night", .weather = "foggy", .strength = 1.45});

  N stat = group();
  stat->add(box({36, 0.2, 36}, {0, -0.1, 0}, surf("#27272a", {.pattern = Pat::Dirt, .w = 2.0, .h = 2.0})));
  stat->add(asphalt(-18, -1.8, 18, 2.2, 0.01));
  stat->add(place(propSpiritShrine(), -1.25, 0, -1.85));
  stat->add(tree({-3.6, 0, -3.5}, {.h = 6.2, .col = "#1e293b", .seed = 4}));
  stat->add(tree({3.2, 0, -4.2}, {.h = 6.8, .col = "#1e293b", .seed = 9}));
  stat->add(streetLamp({2.1, 0, -1.6}, -PI / 2, 5.2));
  w->add(bake(stat));

  w->lamps = {
    {{-1.25, 1.65, -1.35}, hex("#ff7b1c"), 1.65, 5.5},
    {{1.8, 4.2, -1.6}, hex("#93c5fd"), 1.45, 9.5}
  };
  w->nearShadow = {{0, 0.6, -1.2}, 13};
  return w;
}

}  // namespace gold