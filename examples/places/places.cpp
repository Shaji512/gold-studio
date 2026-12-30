// All 17 places, one shot each. python tools/ep.py example places
#include "gold_god.h"
using namespace rk; using namespace gk; using namespace gw;
namespace {
WorldP place(const char* kind, const char* light, const char* who, int side) { auto w = epic(kind, light, 0); auto a = cast(*w, who, {0.1, 0, -0.2}); start(a, "cheerful", "hipsHands", 0.15); a->live(*w); flyPast(*w, {0, 0, -0.2}, 3, side, 3.3); return w; }
WorldP riverShot() { return place("river", "golden", "ivy", -1); }
WorldP seaShot() { return place("sea", "noon", "leo", 1); }
WorldP peaksShot() { return place("peaks", "morning", "gus", -1); }
WorldP templeShot() { return place("temple", "dusk", "max", 1); }
WorldP palaceShot() { return place("palace", "golden", "ivy", -1); }
WorldP treasureShot() { return place("treasure", "golden", "leo", 1); }
WorldP reefShot() { return place("reef", "noon", "gus", -1); }
WorldP villageShot() { return place("village", "morning", "max", 1); }
WorldP cityShot() { return place("city", "night", "ivy", -1); }
WorldP skyShot() { return place("sky", "golden", "leo", 1); }
WorldP lavaShot() { return place("lava", "dusk", "gus", -1); }
WorldP forestShot() { return place("forest", "night", "max", 1); }
WorldP moonShot() { return place("moon", "night", "ivy", -1); }
WorldP marketShot() { return place("market", "dusk", "leo", 1); }
WorldP fairShot() { return place("fair", "dusk", "gus", -1); }
WorldP ruinsShot() { return place("ruins", "golden", "max", 1); }
WorldP floatingShot() { return place("floating", "night", "ivy", -1); }
}
RK_SCENE(places) { return joinShots({{"river", 3, riverShot}, {"sea", 3, seaShot}, {"peaks", 3, peaksShot}, {"temple", 3, templeShot}, {"palace", 3, palaceShot}, {"treasure", 3, treasureShot}, {"reef", 3, reefShot}, {"village", 3, villageShot}, {"city", 3, cityShot}, {"sky", 3, skyShot}, {"lava", 3, lavaShot}, {"forest", 3, forestShot}, {"moon", 3, moonShot}, {"market", 3, marketShot}, {"fair", 3, fairShot}, {"ruins", 3, ruinsShot}, {"floating", 3, floatingShot}}); }
