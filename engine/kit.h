// kit.h - everything a scene may use. Gold Studio's own engine, MIT like the rest of the repository.
// Axes: x right, y up, z towards the camera. Metres, seconds, radians. Colours are written "#rrggbb" and kept as sRGB 0..1; the renderer makes them linear.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace rk {
// ================================================================== numbers
constexpr double PI = 3.14159265358979323846;
struct vec2 { double x = 0, y = 0; };
struct vec3 { double x = 0, y = 0, z = 0; };
constexpr vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
constexpr vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
constexpr vec2 operator*(vec2 a, double k) { return {a.x * k, a.y * k}; }
constexpr vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
constexpr vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
constexpr vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
constexpr vec3 operator*(vec3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
constexpr vec3 operator*(double k, vec3 a) { return a * k; }
constexpr vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
constexpr vec3 operator/(vec3 a, double k) { return a * (1 / k); }
constexpr vec3& operator+=(vec3& a, vec3 b) { return a = a + b; }
constexpr double dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(vec3 a) { return std::sqrt(dot(a, a)); }
inline vec3 normalize(vec3 a) { double l = length(a); return l > 1e-12 ? a / l : vec3{0, 1, 0}; }
constexpr double clamp(double x, double a = 0, double b = 1) { return x < a ? a : x > b ? b : x; }
constexpr double lerp(double a, double b, double u) { return a + (b - a) * u; }
constexpr vec3 mix(vec3 a, vec3 b, double u) { return a + (b - a) * u; }
constexpr double smoothstep(double a, double b, double x) { double u = clamp((x - a) / (b - a)); return u * u * (3 - 2 * u); }
/** linear in out inOut smooth smoother snap soft back. u runs from 0 to 1. */
double ease(double u, const std::string& kind = "inOut");
/** A smooth line through all points, `steps` pieces between two of them. */
std::vector<vec3> catmull(const std::vector<vec3>& p, int steps);

struct quat {
  double x = 0, y = 0, z = 0, w = 1;
  static quat axis(vec3 a, double r);
  static quat between(vec3 a, vec3 b);   // turns direction a into direction b
};
quat operator*(quat a, quat b);
vec3 operator*(quat q, vec3 v);
quat slerp(quat a, quat b, double u);
quat euler(double x, double y, double z);   // first z, then y, then x
struct mat4 {   // column major
  double m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  static mat4 compose(vec3 p, quat q, vec3 s);
  vec3 point(vec3 v) const;
  vec3 dir(vec3 v) const;
};
mat4 operator*(const mat4& a, const mat4& b);

/** Seeded random numbers 0..1. The same seed gives the same film. */
struct rng { uint32_t s; explicit rng(int seed) : s((uint32_t)seed * 2654435761u + 77u) {} double operator()(); };

vec3 hex(const std::string& c);
std::string toHex(vec3 c);
struct color : vec3 {
  constexpr color() = default;
  constexpr color(vec3 v) : vec3(v) {}
  color(const char* c) : vec3(hex(c)) {}
  color(const std::string& c) : vec3(hex(c)) {}
};

// ================================================================== pictures on surfaces
struct Rgba { double r = 0, g = 0, b = 0, a = 1; Rgba() = default; Rgba(const std::string& css); Rgba(const char* css) : Rgba(std::string(css)) {} };
Rgba rgba(Rgba c, double a);
struct Gradient { double x0, y0, r0, x1, y1, r1; bool radial; std::vector<std::pair<double, Rgba>> stops; Gradient& addColorStop(double at, Rgba c); };
struct Paint { Rgba flat; std::optional<Gradient> grad; Paint() = default; Paint(const char* c) : flat(c) {} Paint(const std::string& c) : flat(c) {} Paint(Rgba c) : flat(c) {} Paint(const Gradient& g) : grad(g) {} };
/** A small painter: rectangles, circles, gradients. Or write c.px yourself (r g b a, top row first). */
struct Canvas {
  int w, h; std::vector<uint8_t> px;
  Canvas(int w, int h) : w(w), h(h), px((size_t)w * h * 4, 0) {}
  void clear();
  void beginPath() { path.clear(); }
  void arc(double x, double y, double r, double a0 = 0, double a1 = 2 * PI) { (void)a0, (void)a1; path.push_back({x, y, r}); }   // shortcut: whole circles only, add angles when a sign needs a slice
  void fill();
  void fillRect(double x, double y, double w, double h);
  void fillStyle(Paint p) { paint = std::move(p); }
  void save() { stack.push_back(clipTo); }
  void restore() { if (!stack.empty()) { clipTo = stack.back(); stack.pop_back(); } }
  void clip() { clipTo = path; }
  Gradient createLinearGradient(double x0, double y0, double x1, double y1) { return {x0, y0, 0, x1, y1, 0, false, {}}; }
  Gradient createRadialGradient(double x0, double y0, double r0, double x1, double y1, double r1) { return {x0, y0, r0, x1, y1, r1, true, {}}; }
 private:
  Paint paint; std::vector<vec3> path, clipTo; std::vector<std::vector<vec3>> stack;
  void dab(int x, int y, double cover);
};
struct Texture { Canvas c; bool dirty = true; uint32_t gl = 0; Texture(int w, int h) : c(w, h) {} };
using Tex = std::shared_ptr<Texture>;
Tex tex(int w, int h, const std::function<void(Canvas&)>& draw);

// ================================================================== surfaces
enum class Pat { Auto, None, Asphalt, Block, Brick, Dirt, Grass, Gravel, Paint, Paving, Planks, Rock, Siding, Speckle };
enum class Side { Front, Double };          // both are lit and seen from both sides; the word is kept for the reader
enum class Blend { None, Alpha, Add };
struct MatOpt {
  Pat pattern = Pat::Auto; double w = 0, h = 0;               // size of one brick, plank or tile
  double rough = 0.8, metal = 0, grime = 0, ink = 0.3;        // ink: how dark the joints are
  double emit = 0; std::string emitCol; double bump = 0, bumpScale = 1;
  std::string sheen;                                          // a colour makes it water
  Side side = Side::Front; Tex map; bool local = false; double env = 0.06;
  double opacity = 1; Blend blend = Blend::None; bool depthWrite = true, unlit = false, fog = true;
  double toon = 0, outline = 0;                               // figures: painted light, and an ink line of so many thousandths of a metre
};
struct Material { color col; MatOpt s; color emitCol, sheen; };
using Mat = std::shared_ptr<Material>;
Mat uniqueMat(color c, MatOpt o = {});      // one of its own: change m->col while the film runs
Mat surf(const std::string& c, MatOpt o = {});   // the same words give the same material

// ================================================================== shapes
struct Geometry {
  struct V { float p[3], n[3], uv[2]; };
  std::vector<V> v; std::vector<uint32_t> i;
  uint32_t vao = 0, vbo = 0, ibo = 0; bool dirty = true;
  Geometry() = default;
  Geometry(const Geometry& o) : v(o.v), i(o.i) {}
  Geometry& operator=(const Geometry& o) { v = o.v; i = o.i; dirty = true; return *this; }
  void scale(double x, double y, double z);
  void translate(double x, double y, double z);
  void rotateX(double a);
  void rotateY(double a);
  void add(const Geometry& g);
  void apply(const mat4& m);
  void normals();                           // smooth ones, from the triangles
};
using Geo = std::shared_ptr<Geometry>;
struct Shape {
  std::vector<vec2> p; Shape() = default; Shape(std::vector<vec2> q) : p(std::move(q)) {}
  void moveTo(double x, double y) { p.push_back({x, y}); }
  void lineTo(double x, double y) { p.push_back({x, y}); }
  void bezierTo(double ax, double ay, double bx, double by, double x, double y);
  void quadTo(double ax, double ay, double x, double y);
};
struct ExtrudeOpt { double depth = 1, bevel = 0; };
Geo sphereGeo(double r, int ws = 24, int hs = 16, double phi0 = 0, double phiLen = 2 * PI, double th0 = 0, double thLen = PI);
Geo cylinderGeo(double top, double bottom, double h, int seg = 24);
Geo coneGeo(double r, double h, int seg = 24);
Geo torusGeo(double R, double r, int radial = 10, int tubular = 32);
Geo icoGeo(double r, int detail = 1);
Geo planeGeo(double w, double h);
Geo boxGeo(double x, double y, double z, double r = 0);
Geo gridGeo(int nu, int nv, const std::function<vec3(double, double)>& f, bool smooth = true);
Geo latheGeo(const std::vector<vec2>& profile, int seg = 24, double phi0 = 0, double phiLen = 2 * PI);
Geo tubeGeo(const std::vector<vec3>& p, double r, int seg = 8);
Geo extrudeGeo(const Shape& s, ExtrudeOpt o = {});
Geo shapeGeo(const Shape& s);

// ================================================================== things in the scene
struct Node; using N = std::shared_ptr<Node>;
struct Node {
  vec3 pos; quat rot; vec3 scl{1, 1, 1}; bool visible = true, cast = true, dynamic = false; int order = 0;
  std::optional<mat4> local;                // set it to place the node by hand
  Geo geo; Mat mat; std::vector<mat4> inst; bool instDirty = false; std::vector<N> kids; Node* up = nullptr;
  N add(N k) { k->up = this; kids.push_back(k); return k; }
  mat4 own() const { return local ? *local : mat4::compose(pos, rot, scl); }
  mat4 matrix() const { return up ? up->matrix() * own() : own(); }   // in the world
};
N group(std::initializer_list<N> kids = {});
N mesh(Geo g, Mat m, vec3 pos = {}, quat rot = {});
struct BoxOpt { double r = -1; vec3 rot; };
N box(vec3 size, vec3 pos, Mat m, BoxOpt o = {});
/** A rod from a to b, `thick` across. */
N bar(vec3 a, vec3 b, double thick, Mat m, bool roundCaps = false);
/** Many copies of one shape. turn: round the upright axis, lean: tipped over, both in radians. */
struct Put { vec3 at; double size = 1, turn = 0, lean = 0; };
N many(Geo g, Mat m, const std::vector<Put>& where, bool cast = true);
/** Melts everything that never moves into a few big pieces: many small parts, fast film. */
N bake(N n);
struct DecalOpt { double emit = 0; };
N decal(Tex t, double w, double h, vec3 pos, DecalOpt o = {});

// ================================================================== the world
struct Glow { color col; double k = 1; };
struct Look {
  Glow sun, amb, side, bounce; std::array<std::string, 3> sky; double clouds = 0.6, stars = 0, moon = 0, bloom = 0.35, bloomAt = 1.1, vig = 0.2, sat = 1.16, expo = 1;
  double haze = 0.5, hazeFrom = 14, hazeLen = 90, mist = 0, veil = 0, lamp = 0, lift = 0, grade = 0; color fogCol;
  struct { color cast = "#f0e6d8", shade = "#8d86b8"; } face;       // figures: light side, dark side
  explicit Look(const std::string& name = "day");
};
struct Lamp { vec3 at; vec3 col{1, 1, 1}; double k = 1, r = 5; };
struct Camera { vec3 pos{0, 1.5, 4}; quat rot; double fov = 55; void lookAt(vec3 target, double roll = 0); };
struct ShadowBox { vec3 center; double half = 10, depth = 60; };
struct Wake { vec2 at, dir{0, 1}; double k = 0; };
/** Water that mirrors the scene. */
struct Pool { double y = 0; vec2 lo{-40, -80}, hi{40, 12}; color deep = "#0a2a38"; double ripple = 1, shine = 1; std::vector<Wake> wakes; };
/** Film look: glow in the air, light round the edges, soft background. */
struct Cine { double air = 0.3, wide = 1, keep = 0.75, rim = 0.6, wrap = 0.2, blur = 0, grade = 0.4, focus = 3; };
struct World {
  using Fn = std::function<void(double, World&)>;
  Look look; N root = group(); Camera cam; std::function<void(double, Camera&)> camera; vec3 sunDir = normalize({-0.5, 0.7, 0.6});
  std::vector<Lamp> lamps; ShadowBox nearShadow{{0, 0.7, -0.6}, 10, 60}, farShadow{{0, 0, -30}, 90, 260}; std::optional<Pool> pool; std::optional<Cine> cine;
  std::vector<Fn> ticks, lateTicks; std::vector<std::shared_ptr<void>> kept; double time = 0;
  explicit World(const std::string& lookName = "day") : look(lookName) {}
  N add(N n) { return root->add(n); }
  void tick(Fn f) { ticks.push_back(std::move(f)); }
  void lateTick(Fn f) { lateTicks.push_back(std::move(f)); }
  void sun(vec3 towards) { sunDir = normalize(towards); }
  template <class T> std::shared_ptr<T> keep(std::shared_ptr<T> p) { kept.push_back(p); return p; }
  void to(double t);                        // puts everything where it is at second t
};
struct CamKey { double t = 0; vec3 p, look; double fov = 55, move = 0, creep = 0; std::string ease = "inOut"; };
std::function<void(double, Camera&)> cameraPath(std::vector<CamKey> keys);

struct AirOpt { std::string place = "country", time = "day", weather = "clear"; double strength = 0.7, ground = 0; };
struct Air { color col = "#a9cdf0"; double haze = 0.5, len = 60, from = 8, thin = 1, soft = 0.5, veil = 0; std::string bits; double amount = 0.4; vec3 wind{0.3, 0, 0}; };
void breathe(World& w, AirOpt o);           // haze, dust, rain
void breathe(World& w, Air a);              // the same by hand
struct TreeOpt { double h = 5, seed = 1, detail = 1; std::string col = "#5d9a42"; };
N tree(vec3 at, TreeOpt o = {});
N tower(vec3 at, double w, double d, double h, int style);
N trafficCar(const std::string& kind, const std::string& col);   // its nose points to +x
N asphalt(double x0, double z0, double x1, double z1, double y = 0);
N roadLine(vec2 a, vec2 b, double w, const std::string& col, double dash = 0, double gap = 0, double y = 0.02);
/** One flash of light. */
struct Star { N node = group(); Star(); void show(double k, vec3 at, double size, World& w); };

// ================================================================== figures
struct ActorOpt { vec3 at; double base = 0; int fps = 60; bool seated = false, groundShadow = true; };
struct Key {   // only what is written changes; the rest goes on
  double t = 0, dur = 0.25; std::string ease = "inOut", face, pose; std::optional<double> yaw; std::string talk; std::optional<vec3> at; double walk = 0;
  std::optional<double> sweat, shake; double pop = 0; std::optional<vec3> gripR, gripL;
};
struct Rig;
struct Actor {
  N node = group();
  Actor(const std::string& who, ActorOpt o = {});
  void key(Key k);
  void live(World& w);                      // call it after the last key
  vec3 placeAt(double t) const;             // where the feet are
  double headAbove() const;                 // height of the middle of the head
  static const std::vector<std::string>& people();
  static const std::vector<std::string>& faces();
  static const std::vector<std::string>& poses();
 private:
  std::shared_ptr<Rig> r;
};

// ================================================================== the film
struct Shot { std::string id; double len; std::function<std::shared_ptr<World>()> make; };
using Film = std::vector<Shot>;
inline Film joinShots(Film f) { return f; }
int run(const Film& f, int argc, char** argv);
}  // namespace rk

/** The film. Write it once, at the end of the scene file. */
#define RK_SCENE(name) static rk::Film name##_film(); int main(int argc, char** argv) { return rk::run(name##_film(), argc, argv); } static rk::Film name##_film()
