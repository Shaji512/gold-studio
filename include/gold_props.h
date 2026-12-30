#include <filesystem>
#include <fstream>
// gold_props.h — 26 Ready-to-Use Handcrafted 3D Props & Hero Objects for CartoonShorts-Gold-Studio
// Pure header-only C++20 kit built on rk:: primitives. Zero external meshes required.
// Usage: #include "gold_props.h"  ->  w->add(gold::propStreetCart())->at(x, WALK_Y, z);
#pragma once
#include "kit.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace gold {
using namespace rk;

inline N place(N n, double x, double y, double z, double ry = 0) {
  if (n) { n->pos = {x, y, z}; if (ry != 0) n->rot = euler(0, ry, 0); }
  return n;
}

// ============================================================================
// CATEGORY 1: IT, TECH & OFFICE PROPS (1..6)
// ============================================================================

/** 1. Laptop with adjustable lid angle (degrees, 110 = open) and glowing screen. */
inline N propLaptop(const std::string& screenCol = "#29e3ff", double openDeg = 112) {
  N g = group();
  Mat body = surf("#2a303d", {.rough = 0.36, .metal = 0.65, .local = true});
  Mat trim = surf("#151922", {.rough = 0.5, .metal = 0.4, .local = true});
  Mat keys = surf("#11151d", {.local = true});
  Mat scr = surf(screenCol, {.emit = 1.25, .local = true});
  Mat logoGlow = surf(screenCol, {.emit = 1.35, .local = true});
  // Base deck + RGB underglow strip + keycap rows + palmrest trackpad
  g->add(box({0.38, 0.018, 0.26}, {0, 0.009, 0}, body, {.r = 0.005}));
  g->add(box({0.33, 0.005, 0.14}, {0, 0.020, -0.02}, keys));
  for (int r = 0; r < 3; r++) {
    g->add(box({0.30, 0.003, 0.024}, {0, 0.023, -0.065 + r * 0.042}, surf("#1f2636", {.local = true})));
  }
  g->add(box({0.105, 0.003, 0.062}, {0, 0.020, 0.082}, trim));
  // Hinge barrel
  g->add(box({0.30, 0.016, 0.016}, {0, 0.018, -0.122}, trim, {.r = 0.004}));
  // Open display lid: +Z side of lid is glowing screen; -Z side of lid is sleek cyber back-cover with glowing V-slash logo!
  N lid = group();
  lid->pos = {0, 0.018, -0.122};
  lid->rot = euler(rad(openDeg - 90.0), 0, 0);
  lid->add(box({0.38, 0.245, 0.012}, {0, 0.122, 0}, body, {.r = 0.005}));
  lid->add(box({0.345, 0.215, 0.004}, {0, 0.122, 0.007}, scr));
  // Back-of-lid cyber armor ridges + glowing hacker V-emblem (visible to camera when laptop faces the actor!)
  lid->add(box({0.34, 0.018, 0.004}, {0, 0.215, -0.007}, trim));
  lid->add(bar({-0.065, 0.155, -0.008}, {0.0, 0.095, -0.008}, 0.007, logoGlow, true));
  lid->add(bar({0.065, 0.155, -0.008}, {0.0, 0.095, -0.008}, 0.007, logoGlow, true));
  lid->add(mesh(sphereGeo(0.012, 12, 10), logoGlow, {0, 0.145, -0.008}));
  g->add(lid);
  return g;
}

/** Helper: Laptop oriented toward an actor standing behind a desk (-Z), so screen & keyboard face the actor and lid-back faces camera! */
inline N propLaptopFacingActor(double x, double y, double z, const std::string& screenCol = "#29e3ff", double openDeg = 110, double yawOffsetDeg = 0.0) {
  return place(propLaptop(screenCol, openDeg), x, y, z, rad(180.0 + yawOffsetDeg));
}

/** 2. Smartphone with glowing display & triple camera bump. */
inline N propSmartphone(const std::string& screenCol = "#38bdf8") {
  N g = group();
  Mat frame = surf("#1e2430", {.rough = 0.35, .metal = 0.6, .local = true});
  g->add(box({0.085, 0.17, 0.012}, {0, 0.085, 0}, frame, {.r = 0.004}));
  g->add(box({0.077, 0.156, 0.003}, {0, 0.085, 0.006}, surf(screenCol, {.emit = 1.2, .local = true})));
  return g;
}

/** 3. Standalone Server Rack with blinking LED bays (alertRed = true turns LEDs crimson). */
inline N propServerRack(bool alertRed = false) {
  N g = group();
  Mat rack = surf("#1b212c", {.pattern = Pat::Metal, .w = 0.6, .h = 0.6, .rough = 0.48, .metal = 0.5, .local = true});
  Mat bay = surf("#252c3a", {.local = true});
  Mat led1 = surf(alertRed ? "#ff2e2e" : "#29e3ff", {.emit = 1.4, .local = true});
  Mat led2 = surf(alertRed ? "#ff9f1c" : "#2ee86e", {.emit = 1.25, .local = true});
  g->add(box({0.82, 2.10, 0.58}, {0, 1.05, 0}, rack, {.r = 0.02}));
  for (int i = 0; i < 6; i++) {
    double y = 0.36 + i * 0.28;
    g->add(box({0.68, 0.16, 0.03}, {0, y, 0.29}, bay));
    g->add(box({0.14, 0.045, 0.04}, {-0.20, y, 0.30}, led1));
    g->add(box({0.08, 0.045, 0.04}, {0.10, y, 0.30}, led2));
  }
  return g;
}

/** 4. Big Emergency / Deploy Dome Button on hazard base. */
inline N propBigButton(const std::string& btnCol = "#ff2a2a") {
  N g = group();
  g->add(box({0.26, 0.07, 0.26}, {0, 0.035, 0}, surf("#eab308", {.local = true}), {.r = 0.015}));
  g->add(mesh(cylinderGeo(0.10, 0.11, 0.04, 24), surf("#1f2937", {.local = true}), {0, 0.08, 0}));
  g->add(mesh(sphereGeo(0.088, 22, 14, 0, 2 * PI, 0, PI * 0.55), surf(btnCol, {.rough = 0.3, .emit = 0.65, .local = true}), {0, 0.09, 0}));
  return g;
}

/** 5. Wi-Fi Router with 4 antennas & status LEDs. */
inline N propWifiRouter() {
  N g = group();
  Mat dark = surf("#1e293b", {.rough = 0.45, .local = true});
  g->add(box({0.28, 0.045, 0.18}, {0, 0.022, 0}, dark, {.r = 0.008}));
  for (int i = 0; i < 4; i++) {
    double x = -0.105 + i * 0.07;
    g->add(bar({x, 0.04, -0.08}, {x * 1.15, 0.22, -0.10}, 0.012, dark, true));
    g->add(box({0.018, 0.008, 0.01}, {x * 0.7, 0.046, 0.07}, surf("#2ee86e", {.emit = 1.3, .local = true})));
  }
  return g;
}

/** 6. Wall-mounted CCTV Security Camera with red recording LED. */
inline N propCctvCamera(double yawDeg = -25) {
  N g = group();
  Mat white = surf("#e2e8f0", {.rough = 0.4, .local = true});
  Mat dark = surf("#1e293b", {.local = true});
  g->add(box({0.10, 0.12, 0.04}, {0, 0, 0}, dark));
  g->add(bar({0, 0, 0.02}, {0, -0.04, 0.18}, 0.028, dark, true));
  N head = group();
  head->pos = {0, -0.02, 0.18};
  head->rot = euler(rad(14), rad(yawDeg), 0);
  head->add(box({0.13, 0.12, 0.26}, {0, 0, 0.08}, white, {.r = 0.015}));
  head->add(mesh(cylinderGeo(0.042, 0.042, 0.04, 20), dark, {0, -0.01, 0.21}, euler(PI / 2, 0, 0)));
  head->add(mesh(sphereGeo(0.012, 10, 8), surf("#ff2626", {.emit = 1.6, .local = true}), {0.038, 0.035, 0.21}));
  g->add(head);
  return g;
}

// ============================================================================
// CATEGORY 2: MONEY, WEALTH, CRIME & COURTROOM PROPS (7..12)
// ============================================================================

/** 7. Stack of Cash Bundles (rows x cols x layers) with gold paper bands. */
inline N propCashStack(int cols = 3, int layers = 4, const std::string& billCol = "#22c55e") {
  N g = group();
  Mat green = surf(billCol, {.local = true});
  Mat band = surf("#facc15", {.local = true});
  for (int y = 0; y < layers; y++) {
    for (int x = 0; x < cols; x++) {
      for (int z = 0; z < 2; z++) {
        vec3 p{(x - (cols - 1) * 0.5) * 0.19, 0.022 + y * 0.046, (z - 0.5) * 0.11};
        g->add(box({0.17, 0.042, 0.095}, p, green, {.r = 0.004}));
        g->add(box({0.036, 0.044, 0.098}, p, band));
      }
    }
  }
  return g;
}

/** 8. Pyramid of gleaming Gold Bullion Bars. */
inline N propGoldBars(int baseCount = 3) {
  N g = group();
  Mat goldMat = surf("#fbbf24", {.rough = 0.25, .metal = 0.85, .local = true});
  for (int row = 0; row < baseCount; row++) {
    int n = baseCount - row;
    for (int i = 0; i < n; i++) {
      double x = (i - (n - 1) * 0.5) * 0.15;
      g->add(box({0.13, 0.055, 0.24}, {x, 0.028 + row * 0.056, 0}, goldMat, {.r = 0.008}));
    }
  }
  return g;
}

/** 9. Executive Briefcase (open = true reveals green cash bundles inside!). */
inline N propBriefcase(bool openWithCash = true) {
  N g = group();
  Mat caseMat = surf("#27272a", {.rough = 0.45, .metal = 0.35, .local = true});
  Mat brass = surf("#eab308", {.rough = 0.3, .metal = 0.8, .local = true});
  g->add(box({0.48, 0.07, 0.34}, {0, 0.035, 0}, caseMat, {.r = 0.012}));
  g->add(box({0.04, 0.025, 0.02}, {-0.14, 0.07, 0.17}, brass));
  g->add(box({0.04, 0.025, 0.02}, {0.14, 0.07, 0.17}, brass));
  if (openWithCash) {
    g->add(place(propCashStack(2, 1), 0, 0.05, 0));
    N lid = group();
    lid->pos = {0, 0.07, -0.17};
    lid->rot = euler(rad(-102), 0, 0);
    lid->add(box({0.48, 0.045, 0.34}, {0, 0.022, 0.17}, caseMat, {.r = 0.012}));
    g->add(lid);
  } else {
    g->add(box({0.48, 0.055, 0.34}, {0, 0.095, 0}, caseMat, {.r = 0.012}));
  }
  return g;
}

/** 10. Heavy Steel Bank Safe Vault with rotating spoked wheel door (openDeg = 0..110) & gold inside! */
inline N propSafeVault(double openDeg = 35) {
  N g = group();
  Mat steel = surf("#334155", {.pattern = Pat::Metal, .w = 0.5, .h = 0.5, .rough = 0.4, .metal = 0.65, .local = true});
  Mat dark = surf("#0f172a", {.local = true});
  Mat chrome = surf("#e2e8f0", {.rough = 0.25, .metal = 0.85, .local = true});
  g->add(box({0.92, 1.10, 0.76}, {0, 0.55, 0}, steel, {.r = 0.025}));
  g->add(box({0.74, 0.90, 0.62}, {0, 0.55, 0.09}, dark));
  g->add(place(propGoldBars(3), -0.14, 0.14, 0.12));
  g->add(place(propCashStack(2, 3), 0.18, 0.14, 0.14));

  N door = group();
  door->pos = {0.42, 0.55, 0.38};
  door->rot = euler(0, rad(openDeg), 0);
  door->add(box({0.84, 0.96, 0.09}, {-0.42, 0, 0}, steel, {.r = 0.015}));
  door->add(mesh(torusGeo(0.14, 0.022, 12, 28), chrome, {-0.42, 0, 0.07}));
  for (int i = 0; i < 4; i++) {
    double a = i * PI / 4;
    door->add(bar({-0.42 - std::cos(a) * 0.13, -std::sin(a) * 0.13, 0.07},
                  {-0.42 + std::cos(a) * 0.13, std::sin(a) * 0.13, 0.07}, 0.018, chrome, true));
  }
  g->add(door);
  return g;
}

/** 11. Judge's Wooden Gavel & Sound Block. */
inline N propGavel() {
  N g = group();
  Mat wood = surf("#7c2d12", {.pattern = Pat::Planks, .w = 0.6, .h = 0.12, .rough = 0.5, .local = true});
  Mat band = surf("#eab308", {.rough = 0.3, .metal = 0.8, .local = true});
  g->add(mesh(cylinderGeo(0.11, 0.12, 0.04, 24), wood, {0, 0.02, 0}));
  N mallet = group();
  mallet->pos = {0.02, 0.09, 0};
  mallet->rot = euler(0, 0, rad(-22));
  mallet->add(mesh(cylinderGeo(0.045, 0.045, 0.16, 20), wood, {0, 0, 0}, euler(0, 0, PI / 2)));
  mallet->add(mesh(cylinderGeo(0.047, 0.047, 0.02, 20), band, {0, 0, 0}, euler(0, 0, PI / 2)));
  mallet->add(bar({0, 0, 0}, {0, 0, 0.26}, 0.018, wood, true));
  g->add(mallet);
  return g;
}

/** 12. Golden Championship Trophy Cup. */
inline N propTrophyCup() {
  N g = group();
  Mat goldMat = surf("#fbbf24", {.rough = 0.22, .metal = 0.88, .local = true});
  Mat baseMat = surf("#1e1b18", {.local = true});
  g->add(box({0.18, 0.08, 0.18}, {0, 0.04, 0}, baseMat, {.r = 0.01}));
  Geo cup = latheGeo({{0.02, 0.08}, {0.07, 0.08}, {0.03, 0.15}, {0.035, 0.24}, {0.11, 0.32}, {0.13, 0.46}, {0.115, 0.46}, {0.095, 0.33}, {0.01, 0.30}}, 28);
  g->add(mesh(cup, goldMat));
  g->add(mesh(torusGeo(0.07, 0.014, 10, 20), goldMat, {-0.11, 0.39, 0}));
  g->add(mesh(torusGeo(0.07, 0.014, 10, 20), goldMat, {0.11, 0.39, 0}));
  return g;
}

// ============================================================================
// CATEGORY 3: THAI STREET FOOD, MARKET & CONVENIENCE PROPS (13..16)
// ============================================================================

/** 13. Thai Street-Food Vendor Cart with spoked wheels, charcoal grill, skewers & colorful market umbrella! */
inline N propStreetCart(const std::string& umbrellaCol = "#e11d48") {
  N g = group();
  Mat wood = surf("#9a653c", {.pattern = Pat::Planks, .w = 1.2, .h = 0.16, .local = true});
  Mat steel = surf("#cbd5e1", {.rough = 0.4, .metal = 0.65, .local = true});
  Mat dark = surf("#1e293b", {.local = true});
  Mat coalGlow = surf("#ff4500", {.emit = 1.3, .local = true});

  // Cart table & counter frame
  g->add(box({1.45, 0.12, 0.78}, {0, 0.88, 0}, wood, {.r = 0.015}));
  g->add(box({1.40, 0.46, 0.72}, {0, 0.60, 0}, surf("#b45309", {.pattern = Pat::Planks, .w = 1.0, .h = 0.15, .local = true})));
  for (double x : {-0.64, 0.64})
    for (double z : {-0.32, 0.32})
      g->add(bar({x, 0.05, z}, {x, 0.88, z}, 0.04, dark, true));
  // Push handles
  g->add(bar({0.72, 0.88, -0.28}, {0.98, 0.92, -0.28}, 0.035, wood, true));
  g->add(bar({0.72, 0.88, 0.28}, {0.98, 0.92, 0.28}, 0.035, wood, true));
  g->add(bar({0.98, 0.92, -0.30}, {0.98, 0.92, 0.30}, 0.035, wood, true));
  // Two large wheels on front/sides
  for (double z : {-0.41, 0.41}) {
    g->add(mesh(torusGeo(0.28, 0.035, 12, 28), dark, {-0.15, 0.31, z}));
    g->add(mesh(cylinderGeo(0.05, 0.05, 0.06, 16), steel, {-0.15, 0.31, z}, euler(PI / 2, 0, 0)));
  }
  // Charcoal Grill + glowing embers + 6 pork skewers!
  g->add(box({0.58, 0.14, 0.36}, {-0.28, 1.01, 0.05}, steel, {.r = 0.01}));
  g->add(box({0.52, 0.04, 0.30}, {-0.28, 1.07, 0.05}, coalGlow));
  for (int i = 0; i < 6; i++) {
    double sx = -0.48 + i * 0.08;
    g->add(bar({sx, 1.10, -0.14}, {sx, 1.10, 0.24}, 0.008, wood, true));
    g->add(box({0.05, 0.035, 0.18}, {sx, 1.105, 0.04}, surf("#92400e", {.local = true}), {.r = 0.01}));
  }
  // Glass display cabinet on right side of cart
  g->add(box({0.46, 0.36, 0.34}, {0.38, 1.12, 0.02}, surf("#bae6fd", {.local = true, .opacity = 0.45, .blend = Blend::Alpha})));
  // Tall Market Parasol Umbrella
  g->add(bar({0.05, 0.94, -0.22}, {0.05, 2.38, -0.22}, 0.038, steel, true));
  g->add(mesh(coneGeo(1.18, 0.42, 12, true), surf(umbrellaCol, {.side = Side::Double, .local = true}), {0.05, 2.45, -0.22}));
  return g;
}

/** 14. Iced Thai Tea / Coffee Cup with lid & straw. */
inline N propDrinkCup(const std::string& drinkCol = "#ea580c") {
  N g = group();
  g->add(mesh(cylinderGeo(0.052, 0.038, 0.15, 20), surf(drinkCol, {.local = true}), {0, 0.075, 0}));
  g->add(mesh(sphereGeo(0.053, 18, 12, 0, 2 * PI, 0, PI * 0.5), surf("#f8fafc", {.local = true, .opacity = 0.65, .blend = Blend::Alpha}), {0, 0.15, 0}));
  g->add(bar({0, 0.12, 0}, {0.025, 0.23, 0.01}, 0.008, surf("#16a34a", {.local = true}), true));
  return g;
}

/** 15. Steaming Noodle Bowl with chopsticks. */
inline N propNoodleBowl() {
  N g = group();
  Geo bowl = latheGeo({{0.05, 0.0}, {0.06, 0.02}, {0.12, 0.10}, {0.11, 0.10}, {0.05, 0.025}, {0.0, 0.025}}, 24);
  g->add(mesh(bowl, surf("#dc2626", {.local = true})));
  g->add(mesh(cylinderGeo(0.105, 0.10, 0.015, 20), surf("#fde047", {.local = true}), {0, 0.082, 0}));
  g->add(bar({-0.08, 0.10, -0.02}, {0.14, 0.13, 0.03}, 0.007, surf("#92400e", {.local = true}), true));
  g->add(bar({-0.08, 0.10, 0.02}, {0.14, 0.125, 0.05}, 0.007, surf("#92400e", {.local = true}), true));
  return g;
}

/** 16. Office / Store Refrigerator (openDeg = 0..105 reveals glowing shelves). */
inline N propFridge(double openDeg = 0) {
  N g = group();
  Mat body = surf("#e2e8f0", {.rough = 0.35, .metal = 0.25, .local = true});
  Mat handle = surf("#64748b", {.metal = 0.7, .local = true});
  g->add(box({0.78, 1.78, 0.68}, {0, 0.89, 0}, body, {.r = 0.02}));
  if (openDeg > 1) {
    g->add(box({0.68, 1.56, 0.56}, {0, 0.90, 0.05}, surf("#bae6fd", {.emit = 0.75, .local = true})));
  }
  N door = group();
  door->pos = {0.38, 0.89, 0.34};
  door->rot = euler(0, rad(openDeg), 0);
  door->add(box({0.76, 1.74, 0.06}, {-0.38, 0, 0.03}, body, {.r = 0.015}));
  door->add(bar({-0.68, -0.25, 0.08}, {-0.68, 0.35, 0.08}, 0.022, handle, true));
  g->add(door);
  return g;
}

// ============================================================================
// CATEGORY 4: SCI-FI, MEDICAL & THAI MYSTERY / HORROR PROPS (17..22)
// ============================================================================

/** 17. Glowing Lab Potion Flask. */
inline N propPotionFlask(const std::string& glowCol = "#25e866") {
  N g = group();
  g->add(mesh(sphereGeo(0.095, 20, 16), surf("#e0f2fe", {.local = true, .opacity = 0.45, .blend = Blend::Alpha}), {0, 0.095, 0}));
  g->add(mesh(sphereGeo(0.082, 18, 14), surf(glowCol, {.emit = 1.4, .local = true}), {0, 0.092, 0}));
  g->add(mesh(cylinderGeo(0.028, 0.032, 0.11, 16), surf("#cbd5e1", {.local = true}), {0, 0.21, 0}));
  return g;
}

/** 18. Hospital Patient Bed with IV Drip Stand & Heart Monitor! */
inline N propHospitalBed(bool flatlineRed = false) {
  N g = group();
  Mat frame = surf("#cbd5e1", {.metal = 0.6, .local = true});
  Mat sheet = surf("#f8fafc", {.local = true});
  Mat blanket = surf("#38bdf8", {.local = true});
  g->add(box({2.05, 0.18, 0.96}, {0, 0.56, 0}, sheet, {.r = 0.03}));
  g->add(box({1.35, 0.20, 0.98}, {0.32, 0.57, 0}, blanket, {.r = 0.03}));
  g->add(box({0.36, 0.10, 0.68}, {-0.76, 0.70, 0}, sheet, {.r = 0.03}));
  g->add(box({0.08, 0.95, 0.98}, {-1.04, 0.48, 0}, frame, {.r = 0.015}));
  g->add(box({0.08, 0.76, 0.98}, {1.04, 0.38, 0}, frame, {.r = 0.015}));
  for (double x : {-0.95, 0.95})
    for (double z : {-0.42, 0.42})
      g->add(bar({x, 0, z}, {x, 0.48, z}, 0.04, frame, true));
  // IV Drip Stand
  g->add(bar({-0.85, 0, -0.62}, {-0.85, 1.82, -0.62}, 0.025, frame, true));
  g->add(bar({-0.85, 1.80, -0.62}, {-0.68, 1.80, -0.62}, 0.02, frame, true));
  g->add(box({0.10, 0.18, 0.05}, {-0.68, 1.66, -0.62}, surf("#bae6fd", {.emit = 0.5, .local = true}), {.r = 0.015}));
  // ECG Heart Monitor on stand
  g->add(bar({-0.42, 0, -0.68}, {-0.42, 1.18, -0.68}, 0.04, surf("#334155", {.local = true}), true));
  g->add(box({0.42, 0.32, 0.18}, {-0.42, 1.32, -0.68}, surf("#1e293b", {.local = true}), {.r = 0.015}));
  g->add(box({0.36, 0.24, 0.02}, {-0.42, 1.33, -0.58}, surf(flatlineRed ? "#ff2626" : "#22c55e", {.emit = 1.45, .local = true})));
  return g;
}

/** 19. Traditional Thai Spirit Shrine (ศาลพระภูมิ/ศาลเจ้า) in crimson & gold with glowing incense! */
inline N propSpiritShrine() {
  N g = group();
  Mat pillar = surf("#e2e8f0", {.pattern = Pat::Block, .w = 0.4, .h = 0.4, .local = true});
  Mat redWood = surf("#b91c1c", {.local = true});
  Mat goldTrim = surf("#f59e0b", {.rough = 0.3, .metal = 0.75, .local = true});
  Mat glow = surf("#ff922b", {.emit = 1.5, .local = true});

  g->add(box({0.58, 0.16, 0.58}, {0, 0.08, 0}, pillar));
  g->add(mesh(cylinderGeo(0.11, 0.13, 1.05, 16), pillar, {0, 0.68, 0}));
  g->add(box({0.88, 0.09, 0.88}, {0, 1.22, 0}, goldTrim, {.r = 0.01}));
  // Shrine house chamber & tiered Thai gable roof
  g->add(box({0.54, 0.48, 0.54}, {0, 1.50, -0.04}, redWood));
  g->add(box({0.26, 0.34, 0.06}, {0, 1.43, 0.22}, glow));
  g->add(mesh(coneGeo(0.56, 0.42, 4), redWood, {0, 1.94, -0.04}, euler(0, PI / 4, 0)));
  g->add(mesh(coneGeo(0.32, 0.38, 4), goldTrim, {0, 2.26, -0.04}, euler(0, PI / 4, 0)));
  // Incense pot & 3 glowing joss sticks
  g->add(mesh(cylinderGeo(0.06, 0.05, 0.08, 16), goldTrim, {0, 1.30, 0.32}));
  for (int i = -1; i <= 1; i++) {
    g->add(bar({i * 0.02, 1.34, 0.32}, {i * 0.025, 1.48, 0.33}, 0.005, redWood, true));
    g->add(mesh(sphereGeo(0.011, 8, 8), glow, {i * 0.025, 1.485, 0.33}));
  }
  return g;
}

/** 20. Wall Clock showing exact real story hour & minute! */
inline N propWallClock(int hour = 3, int minute = 0) {
  N g = group();
  Mat rim = surf("#1e293b", {.local = true});
  Mat face = surf("#f8fafc", {.local = true});
  g->add(mesh(cylinderGeo(0.24, 0.24, 0.04, 32), rim, {0, 0, 0}, euler(PI / 2, 0, 0)));
  g->add(mesh(cylinderGeo(0.21, 0.21, 0.045, 32), face, {0, 0, 0.005}, euler(PI / 2, 0, 0)));
  double mAng = (minute / 60.0) * 2 * PI;
  double hAng = (((hour % 12) + minute / 60.0) / 12.0) * 2 * PI;
  g->add(bar({0, 0, 0.032}, {std::sin(hAng) * 0.11, std::cos(hAng) * 0.11, 0.032}, 0.016, rim, true));
  g->add(bar({0, 0, 0.034}, {std::sin(mAng) * 0.16, std::cos(mAng) * 0.16, 0.034}, 0.011, rim, true));
  g->add(mesh(sphereGeo(0.018, 12, 10), surf("#dc2626", {.local = true}), {0, 0, 0.036}));
  return g;
}

/** 21. Heavy Flashlight with bright beam lens. */
inline N propFlashlight() {
  N g = group();
  Mat dark = surf("#1f2937", {.metal = 0.6, .local = true});
  g->add(mesh(cylinderGeo(0.026, 0.026, 0.22, 16), dark, {0, 0, 0}, euler(PI / 2, 0, 0)));
  g->add(mesh(cylinderGeo(0.044, 0.028, 0.06, 18), dark, {0, 0, 0.13}, euler(PI / 2, 0, 0)));
  g->add(mesh(cylinderGeo(0.039, 0.039, 0.01, 18), surf("#fef08a", {.emit = 1.6, .local = true}), {0, 0, 0.16}, euler(PI / 2, 0, 0)));
  return g;
}

/** 22. Orange Traffic / Hazard Warning Cone. */
inline N propWarningCone() {
  N g = group();
  Mat org = surf("#f97316", {.local = true});
  Mat wht = surf("#f8fafc", {.local = true});
  g->add(box({0.36, 0.04, 0.36}, {0, 0.02, 0}, org, {.r = 0.008}));
  g->add(mesh(coneGeo(0.13, 0.56, 20), org, {0, 0.30, 0}));
  g->add(mesh(cylinderGeo(0.062, 0.086, 0.11, 20), wht, {0, 0.32, 0}));
  return g;
}

// ============================================================================
// CATEGORY 5: GYM, ACTION & GAG PROPS (23..26)
// ============================================================================

/** 23. Heavy Gym Barbell with Iron Weight Plates. */
inline N propBarbell(int platesPerSide = 3) {
  N g = group();
  Mat chrome = surf("#cbd5e1", {.rough = 0.3, .metal = 0.85, .local = true});
  Mat plate = surf("#18181b", {.rough = 0.55, .metal = 0.4, .local = true});
  double rMax = 0.21;
  g->add(bar({-0.95, rMax, 0}, {0.95, rMax, 0}, 0.026, chrome, true));
  for (int s : {-1, 1}) {
    for (int i = 0; i < platesPerSide; i++) {
      double r = rMax - i * 0.022;
      g->add(mesh(cylinderGeo(r, r, 0.038, 24), plate, {s * (0.62 + i * 0.05), rMax, 0}, euler(0, 0, PI / 2)));
    }
  }
  return g;
}

/** 24. Cartoon TNT Dynamite Bundle with glowing fuse spark! */
inline N propDynamiteBundle() {
  N g = group();
  Mat red = surf("#dc2626", {.local = true});
  Mat tape = surf("#18181b", {.local = true});
  for (auto [ox, oz] : std::vector<std::pair<double, double>>{{-0.035, -0.02}, {0.035, -0.02}, {0.0, 0.035}}) {
    g->add(mesh(cylinderGeo(0.032, 0.032, 0.26, 16), red, {ox, 0.13, oz}));
  }
  g->add(mesh(cylinderGeo(0.072, 0.072, 0.03, 20), tape, {0, 0.08, 0}));
  g->add(mesh(cylinderGeo(0.072, 0.072, 0.03, 20), tape, {0, 0.18, 0}));
  g->add(bar({0, 0.26, 0}, {0.04, 0.34, 0.02}, 0.008, surf("#d6d3d1", {.local = true}), true));
  g->add(mesh(sphereGeo(0.024, 12, 10), surf("#fde047", {.emit = 1.8, .local = true}), {0.042, 0.345, 0.02}));
  return g;
}

/** 25. Loudhailer Megaphone. */
inline N propMegaphone() {
  N g = group();
  Mat wht = surf("#f8fafc", {.local = true});
  Mat red = surf("#ef4444", {.local = true});
  g->add(mesh(cylinderGeo(0.12, 0.042, 0.28, 22), wht, {0, 0.12, 0.10}, euler(PI / 2, 0, 0)));
  g->add(mesh(torusGeo(0.12, 0.014, 10, 22), red, {0, 0.12, 0.24}));
  g->add(box({0.035, 0.11, 0.05}, {0, 0.04, -0.01}, red, {.r = 0.008}));
  return g;
}

/** 26. Cardboard Moving / Fired Employee Box. */
inline N propCardboardBox() {
  N g = group();
  Mat card = surf("#c28e5c", {.local = true});
  Mat dark = surf("#8c5e32", {.local = true});
  g->add(box({0.46, 0.34, 0.36}, {0, 0.17, 0}, card, {.r = 0.008}));
  g->add(box({0.42, 0.04, 0.32}, {0, 0.33, 0}, dark));
  return g;
}


/** A picture of your own on a wall: put <slug>.rgba (width, height as 32-bit numbers, then RGBA bytes) into signs/ next to the scene. */
inline Tex loadAssetTex(const std::string& slug) {
  std::filesystem::path p = std::filesystem::path(std::filesystem::u8path(__FILE__)).parent_path() / "signs" / (slug + ".rgba");
  std::ifstream in(p, std::ios::binary);
  if (!in) {
    return tex(512, 288, [=](Canvas& c) { c.fillStyle("#1e293b"); c.fillRect(0, 0, 512, 288); c.font("Anton-Regular", 44); c.textAlign("center"); c.fillStyle("#ffd43b"); c.fillText(slug, 256, 156); });
  }
  uint32_t w = 0, h = 0;
  in.read(reinterpret_cast<char*>(&w), 4);
  in.read(reinterpret_cast<char*>(&h), 4);
  auto t = std::make_shared<Texture>((int)w, (int)h);
  in.read(reinterpret_cast<char*>(t->c.px.data()), (std::streamsize)w * h * 4);
  t->dirty = true;
  return t;
}

}  // namespace gold