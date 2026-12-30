// gold_hacker_sets.h — 6 Bespoke 3D Cyber/Street/Vault Environments for CartoonShorts-Gold-Studio
// Zero reuse of corporate makeGoldOffice: every set has unique 3D architecture, materials, props & lighting,
// and every laptop uses propLaptopFacingActor() so screen & keyboard face the hacker (-Z) while lid-back faces camera (+Z).
#pragma once
#include "gold_places.h"

namespace gold {
using namespace rk;

/** SET 1: Underground Concrete Cyber Bunker War-Room  */
inline std::shared_ptr<World> makeBunkerWarRoom(bool redAlert, const Tex& mainTex, bool includeTableLaptop = true) {
  auto w = std::make_shared<World>("roomNight");
  w->look.face.cast = redAlert ? "#f4c8c8" : "#dce6f7";
  w->look.bloom = 0.14;
  breathe(*w, {.place = "room", .time = "night", .strength = 0.72});

  const std::string accentHex = redAlert ? "#ff2e2e" : "#22d3ee";
  const std::string subGlowHex = redAlert ? "#f97316" : "#10b981";
  Mat concrete = surf("#1f2430", {.rough = 0.75});
  Mat ribSteel = surf("#131720", {.rough = 0.45, .metal = 0.65});
  Mat grateFloor = surf("#1a202c", {.pattern = Pat::Paving, .w = 0.55, .h = 0.55, .rough = 0.5, .metal = 0.45});
  Mat accentGlow = surf(accentHex, {.emit = 1.35});
  Mat subGlow = surf(subGlowHex, {.emit = 1.20});
  Mat tableSteel = surf("#151b26", {.rough = 0.35, .metal = 0.7});

  N stat = group();
  // Catwalk steel floor + glowing recessed cyber cable trenches
  stat->add(box({12, 0.2, 10}, {0, -0.1, 0}, grateFloor));
  for (double x : {-1.45, 1.45}) {
    stat->add(box({0.10, 0.02, 5.5}, {x, 0.005, -0.5}, accentGlow));
  }
  // Reinforced bunker back blast wall + heavy angled concrete/steel ribs
  stat->add(wall(-6.0, 6.0, 0, 4.8, -2.45, {}, 0.25, concrete));
  for (double x : {-2.35, -1.28, 1.28, 2.35}) {
    stat->add(box({0.24, 4.6, 0.32}, {x, 2.3, -2.30}, ribSteel, {.r = 0.02}));
    stat->add(box({0.05, 3.8, 0.35}, {x, 2.0, -2.28}, accentGlow));
  }
  // Overhead bunker truss beam + tactical warning beacons
  stat->add(box({7.0, 0.24, 0.32}, {0, 3.45, -2.22}, ribSteel));
  for (double x : {-1.65, 1.65}) {
    stat->add(mesh(cylinderGeo(0.08, 0.10, 0.16, 16), accentGlow, {x, 3.28, -2.18}));
  }
  // Twin side server towers & angled side radar monitors
  for (int s : {-1, 1}) {
    stat->add(place(propServerRack(redAlert), s * 1.85, 0, -1.92, s * -0.25));
    stat->add(box({0.62, 0.42, 0.05}, {s * 1.65, 1.92, -2.12}, ribSteel, {.r = 0.015}));
    stat->add(box({0.56, 0.36, 0.02}, {s * 1.65, 1.92, -2.09}, subGlow));
  }
  // Center raised Command Screen Frame (y = 2.28 m — well above actor heads!)
  stat->add(box({2.26, 1.34, 0.10}, {0.0, 2.28, -2.34}, ribSteel, {.r = 0.02}));
  stat->add(box({2.32, 0.04, 0.12}, {0.0, 2.96, -2.33}, accentGlow));
  stat->add(box({2.32, 0.04, 0.12}, {0.0, 1.60, -2.33}, accentGlow));

  // Tactical Holographic War Table in foreground (z = -0.38)
  stat->add(box({2.20, 0.08, 0.86}, {0.0, 0.76, -0.38}, tableSteel, {.r = 0.02}));
  stat->add(box({2.22, 0.025, 0.88}, {0.0, 0.795, -0.38}, accentGlow));
  for (double x : {-0.92, 0.92}) {
    stat->add(box({0.14, 0.74, 0.68}, {x, 0.37, -0.38}, ribSteel, {.r = 0.015}));
  }
  // 3D Holo-Projector Emitter Disk + Floating Translucent Bank Wireframe Blocks on right side of war table
  stat->add(mesh(cylinderGeo(0.20, 0.24, 0.03, 24), subGlow, {0.58, 0.815, -0.34}));
  stat->add(box({0.12, 0.22, 0.12}, {0.58, 0.95, -0.34}, accentGlow));
  stat->add(box({0.07, 0.14, 0.07}, {0.44, 0.91, -0.30}, subGlow));

  // Correctly oriented Hacker Laptop FACING THE ACTOR (-Z) so screen shines toward actor and cyber V-logo faces camera!
  if (includeTableLaptop) {
    stat->add(propLaptopFacingActor(-0.42, 0.805, -0.44, accentHex, 110, 12.0));
  }

  w->add(bake(stat));
  w->add(decal(mainTex, 2.08, 1.16, {0.0, 2.28, -2.28}, {.emit = 0.90}));
  w->lamps = {
    {{0.0, 2.55, 0.65}, hex(redAlert ? "#ffd6d6" : "#d8f3ff"), 1.55, 9.0},
    {{-0.42, 1.08, -0.58}, hex(accentHex), 0.75, 2.4}
  };
  w->nearShadow = {{0, 0.5, -0.8}, 11};
  return w;
}

/** SET 2: Pa Yo's Street-Racer Motorcycle Garage Cyber Den (Wave 125i Tuning Shop!) */
inline std::shared_ptr<World> makeRacerGarageSet(const Tex& bannerTex) {
  auto w = std::make_shared<World>("roomNight");
  w->look.face.cast = "#e2f5ea";
  w->look.bloom = 0.15;
  breathe(*w, {.place = "room", .time = "night", .strength = 0.68});

  Mat checkerFloor = surf("#1e293b", {.pattern = Pat::Paving, .w = 0.48, .h = 0.48, .rough = 0.42});
  Mat shutterBlue = surf("#1d3557", {.pattern = Pat::Metal, .w = 1.2, .h = 0.22, .rough = 0.48, .metal = 0.55});
  Mat redChest = surf("#dc2626", {.rough = 0.35, .metal = 0.45});
  Mat chrome = surf("#e2e8f0", {.rough = 0.18, .metal = 0.88});
  Mat tireRubber = surf("#111317", {.rough = 0.85});
  Mat goldRim = surf("#f59e0b", {.rough = 0.25, .metal = 0.85});
  Mat neonGreen = surf("#00e676", {.emit = 1.35});
  Mat neonYellow = surf("#facc15", {.emit = 1.25});

  N stat = group();
  stat->add(box({12, 0.2, 10}, {0, -0.1, 0}, checkerFloor));
  // Yellow/green pit-lane racing stripes on garage floor
  stat->add(box({8.0, 0.012, 0.10}, {0, 0.005, 0.32}, neonYellow));
  stat->add(box({8.0, 0.012, 0.08}, {0, 0.005, -1.55}, neonGreen));

  // Corrugated Steel Garage Roller-Shutter Back Wall + horizontal shutter slats
  stat->add(wall(-6.0, 6.0, 0, 4.8, -2.40, {}, 0.22, shutterBlue));
  for (int i = 0; i < 12; i++) {
    stat->add(box({5.6, 0.03, 0.05}, {0, 0.32 + i * 0.34, -2.28}, surf("#0f172a")));
  }
  // Neon Green & Yellow Street-Racing LED Tubes framing the garage shutter
  stat->add(box({0.07, 3.6, 0.07}, {-2.25, 1.9, -2.24}, neonGreen));
  stat->add(box({0.07, 3.6, 0.07}, {2.25, 1.9, -2.24}, neonGreen));

  // Stacked Rubber Street-Racing Tires + Gold Alloy Rims on Left & Right!
  for (int s : {-1, 1}) {
    for (int k = 0; k < 4; k++) {
      double ty = 0.14 + k * 0.27;
      double tx = s * 1.24 + (k == 3 ? -s * 0.04 : 0.0);
      stat->add(mesh(cylinderGeo(0.32, 0.32, 0.25, 22), tireRubber, {tx, ty, -1.78}));
      stat->add(mesh(cylinderGeo(0.18, 0.18, 0.26, 18), goldRim, {tx, ty, -1.78}));
    }
  }

  // Red Mechanic Pegboard + Chrome "ท่อผ่า" Racing Exhaust Pipes mounted on left & right walls!
  for (int s : {-1, 1}) {
    stat->add(box({0.85, 0.95, 0.05}, {s * 1.58, 1.75, -2.24}, redChest, {.r = 0.015}));
    stat->add(bar({s * 1.32, 1.62, -2.18}, {s * 1.80, 1.92, -2.18}, 0.055, chrome, true));
    stat->add(bar({s * 1.22, 1.56, -2.18}, {s * 1.35, 1.64, -2.18}, 0.032, goldRim, true));
  }

  // Garage Scoreboard Frame at y = 2.28 m
  stat->add(box({2.20, 1.28, 0.09}, {0.0, 2.28, -2.26}, surf("#0f172a"), {.r = 0.02}));

  // Custom Red Mechanic Tool-Chest Desk + Welded Racing Motorcycle Handlebars & Speedometer Gauges!
  stat->add(box({1.95, 0.78, 0.82}, {0.05, 0.39, -0.38}, redChest, {.r = 0.02}));
  for (int d = 0; d < 3; d++) {
    stat->add(box({0.76, 0.16, 0.03}, {-0.42, 0.22 + d * 0.21, 0.03}, surf("#991b1b")));
    stat->add(box({0.55, 0.025, 0.05}, {-0.42, 0.25 + d * 0.21, 0.05}, chrome));
    stat->add(box({0.76, 0.16, 0.03}, {0.52, 0.22 + d * 0.21, 0.03}, surf("#991b1b")));
    stat->add(box({0.55, 0.025, 0.05}, {0.52, 0.25 + d * 0.21, 0.05}, chrome));
  }
  stat->add(box({2.06, 0.05, 0.88}, {0.05, 0.80, -0.38}, surf("#1e293b"), {.r = 0.01}));
  // Welded Chrome Racing Handlebars + Twin Round Speedometer Pods on left side of desk!
  stat->add(bar({-0.68, 0.82, -0.25}, {-0.52, 0.98, -0.32}, 0.024, chrome, true));
  stat->add(bar({-0.52, 0.98, -0.32}, {-0.84, 1.04, -0.24}, 0.022, chrome, true));
  stat->add(bar({-0.84, 1.04, -0.24}, {-0.96, 1.02, -0.20}, 0.030, surf("#00e676", {.emit = 0.8}), true));
  stat->add(mesh(cylinderGeo(0.06, 0.06, 0.05, 16), neonYellow, {-0.54, 1.03, -0.32}));

  // Pa Yo's Neon-Green Gaming Laptop FACING PA YO (-Z, slight 3/4 yaw so screen faces him & cyber V-lid faces camera!)
  stat->add(propLaptopFacingActor(0.08, 0.825, -0.46, "#00e676", 108, -14.0));
  stat->add(place(propDrinkCup(), 0.72, 0.825, -0.26));

  w->add(bake(stat));
  w->add(decal(bannerTex, 2.02, 1.12, {0.0, 2.28, -2.20}, {.emit = 0.90}));
  w->lamps = {
    {{0.35, 2.45, 0.85}, hex("#e2fff0"), 1.55, 9.0},
    {{0.08, 1.08, -0.60}, hex("#00e676"), 0.95, 2.5}
  };
  w->nearShadow = {{0.05, 0.5, -0.75}, 10};
  return w;
}

/** SET 3: Sia Nut's Obsidian Gothic Dark-Web Sanctum (Purple/Indigo Cyber Cathedral + Empty Mousepad!) */
inline std::shared_ptr<World> makeDarkWebSanctum(const Tex& topTex, bool showDeskAndEmptyMousepad = true) {
  auto w = std::make_shared<World>("roomNight");
  w->look.face.cast = "#e2ddf7";
  w->look.bloom = 0.16;
  breathe(*w, {.place = "room", .time = "night", .strength = 0.75});

  Mat obsidian = surf("#0d0b18", {.rough = 0.32, .metal = 0.5});
  Mat slateTile = surf("#151226", {.pattern = Pat::Paving, .w = 0.70, .h = 0.70, .rough = 0.38});
  Mat violetGlow = surf("#8b5cf6", {.emit = 1.38});
  Mat cyanPad = surf("#22d3ee", {.emit = 1.20});
  Mat crimsonGlow = surf("#f43f5e", {.emit = 1.25});

  N stat = group();
  stat->add(box({12, 0.2, 10}, {0, -0.1, 0}, slateTile));
  stat->add(wall(-6.0, 6.0, 0, 4.8, -2.45, {}, 0.24, obsidian));

  // 4 Tall Gothic Cyber Monolith Pillars with Vertical Neon-Violet Runes
  for (double x : {-2.15, -1.32, 1.32, 2.15}) {
    stat->add(box({0.28, 4.6, 0.34}, {x, 2.3, -2.26}, surf("#19152e"), {.r = 0.02}));
    stat->add(box({0.045, 3.9, 0.36}, {x, 2.05, -2.24}, violetGlow));
  }
  // Glowing Neon Illuminati Triangle Frame behind the upper monitor!
  stat->add(bar({-1.55, 1.45, -2.32}, {0.0, 3.55, -2.32}, 0.032, violetGlow, true));
  stat->add(bar({1.55, 1.45, -2.32}, {0.0, 3.55, -2.32}, 0.032, violetGlow, true));
  stat->add(bar({-1.55, 1.45, -2.32}, {1.55, 1.45, -2.32}, 0.032, violetGlow, true));

  // Upper Sanctum Display Frame (y = 2.28 m)
  stat->add(box({2.14, 1.24, 0.09}, {0.0, 2.28, -2.28}, obsidian, {.r = 0.02}));

  if (showDeskAndEmptyMousepad) {
    // Sleek Black Marble Cyber Altar Desk
    stat->add(box({2.10, 0.07, 0.84}, {0.0, 0.77, -0.36}, obsidian, {.r = 0.02}));
    stat->add(box({2.12, 0.02, 0.86}, {0.0, 0.805, -0.36}, violetGlow));
    for (double x : {-0.86, 0.86}) {
      stat->add(box({0.18, 0.75, 0.64}, {x, 0.375, -0.36}, surf("#171329"), {.r = 0.015}));
    }
    // Sia Nut's Matte-Black Laptop FACING SIA NUT (-Z, screen facing him, crimson cyber V-lid facing camera!)
    stat->add(propLaptopFacingActor(-0.26, 0.815, -0.46, "#f43f5e", 110, 14.0));

    // HERO GAG PROP: Bright RGB Cyan Mousepad on Sia Nut's right side — 100% EMPTY + Snapped Frayed USB Wire!
    stat->add(box({0.34, 0.014, 0.28}, {0.34, 0.818, -0.34}, cyanPad, {.r = 0.006}));
    stat->add(box({0.30, 0.016, 0.24}, {0.34, 0.820, -0.34}, surf("#0f172a"), {.r = 0.004}));
    Geo cutCord = tubeGeo({{-0.06, 0.825, -0.44}, {0.12, 0.830, -0.42}, {0.26, 0.826, -0.36}}, 0.009, 8, 16, false);
    stat->add(mesh(cutCord, surf("#e2e8f0")));
    stat->add(box({0.026, 0.016, 0.036}, {0.27, 0.826, -0.35}, crimsonGlow));
  }

  w->add(bake(stat));
  w->add(decal(topTex, 1.96, 1.08, {0.0, 2.28, -2.22}, {.emit = 0.90}));
  w->lamps = {
    {{0.15, 2.50, 0.75}, hex("#e9d5ff"), 1.48, 9.0},
    {{0.34, 1.12, -0.34}, hex("#22d3ee"), 0.85, 2.2}
  };
  w->nearShadow = {{0, 0.5, -0.8}, 11};
  return w;
}

/** SET 4: P'Sai's Bangkok Midnight Neon Rooftop Deck (Open Night Skyline + Hacking Dish!) */
inline std::shared_ptr<World> makeNeonRooftopSet(const Tex& billboardTex) {
  auto w = std::make_shared<World>("night");
  w->look.face.cast = "#f5e6d8";
  w->look.bloom = 0.16;
  breathe(*w, {.place = "city", .time = "night", .strength = 0.75});

  Mat roofConcrete = surf("#28303d", {.pattern = Pat::Paving, .w = 0.8, .h = 0.8, .rough = 0.7});
  Mat parapetBrick = surf("#3b2322", {.rough = 0.75});
  Mat steelScaff = surf("#1e293b", {.rough = 0.45, .metal = 0.65});
  Mat orangeNeon = surf("#f97316", {.emit = 1.35});
  Mat cyanNeon = surf("#38bdf8", {.emit = 1.30});

  N stat = group();
  // Rooftop concrete deck + brick safety parapet wall (y = 1.02 m so Bangkok night skyline glows behind P'Sai!)
  stat->add(box({12, 0.25, 10}, {0, -0.125, 0}, roofConcrete));
  stat->add(box({10.0, 1.02, 0.26}, {0, 0.51, -2.25}, parapetBrick));
  stat->add(box({10.2, 0.08, 0.34}, {0, 1.05, -2.25}, surf("#64748b")));
  stat->add(box({9.8, 0.035, 0.05}, {0, 0.92, -2.10}, orangeNeon));

  // Distant Glowing Bangkok Skyscraper Skyline
  stat->add(tower({-4.8, -8, -16}, 5.2, 5.2, 24, 1, 0));
  stat->add(tower({-1.2, -8, -21}, 6.0, 6.0, 29, 0, 1));
  stat->add(tower({3.2, -8, -18}, 5.6, 5.6, 26, 2, 1));
  stat->add(tower({6.5, -8, -23}, 6.4, 6.4, 22, 1, 2));

  // Rooftop Steel Billboard Scaffolding holding the top sign at y = 2.30 m
  for (double x : {-1.05, 1.05}) {
    stat->add(bar({x, 1.05, -2.22}, {x, 2.95, -2.22}, 0.045, steelScaff, true));
    stat->add(bar({x, 1.05, -2.22}, {x * 0.85, 2.15, -1.85}, 0.030, steelScaff, true));
  }
  stat->add(box({2.24, 1.24, 0.08}, {0.0, 2.30, -2.20}, steelScaff, {.r = 0.02}));

  // Left Rooftop Hacking Satellite Dish Mast + Blinking Beacon
  stat->add(bar({-1.75, 1.05, -1.95}, {-1.75, 2.55, -1.95}, 0.05, steelScaff, true));
  stat->add(mesh(cylinderGeo(0.36, 0.12, 0.14, 20), surf("#cbd5e1", {.metal = 0.7}), {-1.68, 2.18, -1.88}));
  stat->add(mesh(sphereGeo(0.06, 12, 10), orangeNeon, {-1.75, 2.62, -1.95}));

  // Foreground Rooftop Plastic Crate Table + Energy Drink & Laptop (facing actor!)
  stat->add(box({1.35, 0.74, 0.68}, {0.08, 0.37, -0.34}, surf("#c2410c"), {.r = 0.02}));
  stat->add(box({1.44, 0.05, 0.74}, {0.08, 0.76, -0.34}, surf("#1e293b"), {.r = 0.01}));
  stat->add(propLaptopFacingActor(-0.24, 0.785, -0.40, "#f97316", 110, 15.0));
  stat->add(place(propDrinkCup(), 0.48, 0.785, -0.25));
  stat->add(box({0.06, 0.45, 0.06}, {1.65, 1.28, -2.05}, cyanNeon));

  w->add(bake(stat));
  w->add(decal(billboardTex, 2.06, 1.08, {0.0, 2.30, -2.14}, {.emit = 0.92}));
  w->lamps = {{{0.2, 2.5, 0.9}, hex("#ffedd5"), 1.55, 10.0}};
  w->nearShadow = {{0, 0.5, -0.8}, 11};
  return w;
}

/** SET 5: Royal Marble & Giant Circular Bank-Vault Golden Hall (Master M All-New's Entrance & Amulet Slam!) */
inline std::shared_ptr<World> makeGoldenAmuletVault(const Tex& vaultBanner, bool includePedestal = false) {
  auto w = std::make_shared<World>("golden");
  w->sun({0.45, 0.62, 0.65});
  w->look.bloom = 0.17;
  w->look.face.cast = "#fbf0dc";
  breathe(*w, {.place = "room", .time = "golden", .strength = 0.70});

  Mat marbleFloor = surf("#f8fafc", {.pattern = Pat::Paving, .w = 0.85, .h = 0.85, .rough = 0.25});
  Mat redCarpet = surf("#b91c1c", {.rough = 0.65});
  Mat goldMetal = surf("#f59e0b", {.rough = 0.22, .metal = 0.88});
  Mat goldGlow = surf("#fde047", {.emit = 1.25});
  Mat vaultSteel = surf("#334155", {.rough = 0.32, .metal = 0.82});
  Mat creamWall = surf("#292218", {.rough = 0.55});

  N stat = group();
  stat->add(box({12, 0.2, 10}, {0, -0.1, 0}, marbleFloor));
  // Royal Red Carpet Runner bordered in gleaming gold trim!
  stat->add(box({1.75, 0.014, 8.0}, {0, 0.007, -0.5}, goldMetal));
  stat->add(box({1.55, 0.018, 8.0}, {0, 0.009, -0.5}, redCarpet));

  stat->add(wall(-6.0, 6.0, 0, 5.0, -2.50, {}, 0.25, creamWall));

  // 4 Towering Gold-Fluted Temple/Vault Pillars
  for (double x : {-2.15, -1.35, 1.35, 2.15}) {
    stat->add(mesh(cylinderGeo(0.16, 0.18, 4.5, 20), goldMetal, {x, 2.25, -2.24}));
    stat->add(box({0.44, 0.18, 0.44}, {x, 0.09, -2.24}, vaultSteel));
    stat->add(box({0.05, 3.6, 0.05}, {x + (x < 0 ? 0.20 : -0.20), 1.95, -2.18}, goldGlow));
  }

  // GIANT CIRCULAR STEEL & GOLD BANK VAULT BLAST DOOR centered at y = 1.15 m on back wall!
  N door = group();
  door->pos = {0, 1.05, -2.35};
  door->rot = euler(rad(90), 0, 0);
  door->add(mesh(cylinderGeo(0.92, 0.92, 0.18, 32), goldMetal, {0, 0, 0}));
  door->add(mesh(cylinderGeo(0.78, 0.78, 0.22, 32), vaultSteel, {0, 0.02, 0}));
  door->add(mesh(cylinderGeo(0.22, 0.22, 0.28, 20), goldMetal, {0, 0.05, 0}));
  stat->add(door);
  // Vault Wheel Spokes
  for (int k = 0; k < 4; k++) {
    double a = rad(k * 45.0);
    stat->add(bar({-0.48 * std::cos(a), 1.05 - 0.48 * std::sin(a), -2.20},
                  { 0.48 * std::cos(a), 1.05 + 0.48 * std::sin(a), -2.20}, 0.028, goldGlow, true));
  }

  // Upper Golden Banner Frame (y = 2.34 m — cleanly above vault door & actor heads!)
  stat->add(box({2.22, 1.18, 0.09}, {0.0, 2.38, -2.32}, surf("#1c1917"), {.r = 0.02}));
  stat->add(box({2.28, 0.045, 0.11}, {0.0, 2.98, -2.30}, goldGlow));

  if (includePedestal) {
    // Master Black-and-Gold Console Pedestal + Laptop Facing M All-New (-Z)
    stat->add(box({1.65, 0.78, 0.72}, {0.0, 0.39, -0.34}, surf("#18181b"), {.r = 0.02}));
    stat->add(box({1.72, 0.05, 0.78}, {0.0, 0.79, -0.34}, goldMetal, {.r = 0.01}));
    stat->add(propLaptopFacingActor(-0.34, 0.815, -0.40, "#25e866", 110, 12.0));
  }

  w->add(bake(stat));
  w->add(decal(vaultBanner, 2.04, 1.04, {0.0, 2.38, -2.26}, {.emit = 0.90}));
  w->lamps = {{{0.0, 2.75, 0.85}, hex("#fef3c7"), 1.65, 10.0}};
  w->nearShadow = {{0, 0.5, -0.85}, 11};
  return w;
}

/** SET 6: Hazard-Striped Finance Server Meltdown Arena (Shots 10 & 11 — 0 THB Auto-Loan Twist) */
inline std::shared_ptr<World> makeFinanceMeltdownArena(const Tex& tickerTex) {
  auto w = std::make_shared<World>("roomNight");
  w->look.face.cast = "#f7cece";
  w->look.bloom = 0.16;
  breathe(*w, {.place = "room", .time = "night", .strength = 0.78});

  Mat darkFloor = surf("#18181b", {.pattern = Pat::Paving, .w = 0.65, .h = 0.65, .rough = 0.45});
  Mat blastWall = surf("#27151a", {.rough = 0.6});
  Mat hazardYellow = surf("#facc15", {.rough = 0.4});
  Mat hazardBlack = surf("#111113", {.rough = 0.5});
  Mat redSiren = surf("#ff2a2a", {.emit = 1.45});
  Mat orangePipe = surf("#f97316", {.emit = 1.15});

  N stat = group();
  stat->add(box({12, 0.2, 10}, {0, -0.1, 0}, darkFloor));
  stat->add(wall(-6.0, 6.0, 0, 4.8, -2.45, {}, 0.24, blastWall));

  // Industrial Yellow/Black Hazard Bulkhead Stripes across the arena wall!
  for (int i = -10; i <= 10; i++) {
    stat->add(box({0.28, 0.36, 0.08}, {i * 0.28, 0.22, -2.32}, (i % 2 == 0) ? hazardYellow : hazardBlack));
  }
  // Glowing Red Cash-Drain Conduits & Twin Tall Emergency Strobe Columns
  for (int s : {-1, 1}) {
    stat->add(box({0.32, 3.8, 0.32}, {s * 1.92, 1.9, -2.18}, surf("#1f2937"), {.r = 0.02}));
    stat->add(mesh(cylinderGeo(0.11, 0.13, 0.24, 18), redSiren, {s * 1.92, 3.25, -2.05}));
    Geo pipe = tubeGeo({{s * 1.75, 2.25, -2.18}, {s * 1.35, 1.35, -2.18}, {s * 1.15, 0.45, -2.18}}, 0.04, 10, 20, false);
    stat->add(mesh(pipe, orangePipe));
  }

  // Giant Digital Finance Debt Scoreboard (y = 2.30 m)
  stat->add(box({2.30, 1.30, 0.10}, {0.0, 2.30, -2.30}, hazardBlack, {.r = 0.02}));
  stat->add(box({2.36, 0.05, 0.12}, {0.0, 2.96, -2.28}, redSiren));
  stat->add(box({2.36, 0.05, 0.12}, {0.0, 1.64, -2.28}, redSiren));

  // Low Forensic Finance Terminal Counter (kept low y = 0.74 m so all 3 actors & slap action read clearly!)
  stat->add(box({2.35, 0.72, 0.65}, {0.0, 0.36, -0.32}, surf("#1f1f26"), {.r = 0.02}));
  stat->add(box({2.40, 0.04, 0.70}, {0.0, 0.74, -0.32}, redSiren));
  stat->add(propLaptopFacingActor(-0.68, 0.76, -0.38, "#ff2a2a", 110, 16.0));

  w->add(bake(stat));
  w->add(decal(tickerTex, 2.12, 1.14, {0.0, 2.30, -2.23}, {.emit = 0.92}));
  w->lamps = {{{0.0, 2.65, 0.95}, hex("#ffe4e6"), 1.58, 10.5}};
  w->nearShadow = {{0, 0.5, -0.85}, 12};
  return w;
}

}  // namespace gold