// core.cpp - numbers, shapes, surfaces, the scene tree, air, trees, houses and cars.
#include "kit.h"
#include <cctype>
#include <set>
namespace rk {
// ================================================================== numbers
double ease(double u, const std::string& k) {
  u = clamp(u);
  if (k == "linear") return u;
  if (k == "in") return u * u * u;
  if (k == "out") return 1 - std::pow(1 - u, 3);
  if (k == "smooth") return u * u * (3 - 2 * u);
  if (k == "smoother" || k == "soft") return u * u * u * (u * (6 * u - 15) + 10);
  if (k == "snap") return 1 - std::pow(1 - u, 5);
  if (k == "back") { double v = u - 1; return 1 + 2.7 * v * v * v + 1.7 * v * v; }
  if (k == "inOut" || k.empty()) return u < 0.5 ? 4 * u * u * u : 1 - 4 * std::pow(1 - u, 3);
  throw std::runtime_error("no ease \"" + k + "\". Use linear in out inOut smooth soft snap back");
}
std::vector<vec3> catmull(const std::vector<vec3>& p, int steps) {
  if (p.size() < 2) return p;
  std::vector<vec3> o; int n = (int)p.size();
  for (int i = 0; i + 1 < n; i++) {
    vec3 a = p[std::max(0, i - 1)], b = p[i], c = p[i + 1], d = p[std::min(n - 1, i + 2)];
    for (int k = 0; k < steps; k++) { double u = k / (double)steps, u2 = u * u, u3 = u2 * u; o.push_back((b * 2 + (c - a) * u + (a * 2 - b * 5 + c * 4 - d) * u2 + (b * 3 - a - c * 3 + d) * u3) * 0.5); }
  }
  o.push_back(p.back()); return o;
}
quat quat::axis(vec3 a, double r) { a = normalize(a) * std::sin(r / 2); return {a.x, a.y, a.z, std::cos(r / 2)}; }
quat quat::between(vec3 a, vec3 b) {
  a = normalize(a); b = normalize(b); double d = dot(a, b);
  if (d < -0.99999) return axis(std::fabs(a.x) < 0.9 ? cross(a, {1, 0, 0}) : cross(a, {0, 1, 0}), PI);
  vec3 c = cross(a, b); double w = 1 + d, l = std::sqrt(dot(c, c) + w * w); return {c.x / l, c.y / l, c.z / l, w / l};
}
quat operator*(quat a, quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
vec3 operator*(quat q, vec3 v) { vec3 u{q.x, q.y, q.z}, t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
quat slerp(quat a, quat b, double u) {
  double d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; if (d < 0) b = {-b.x, -b.y, -b.z, -b.w}, d = -d;
  double p = 1 - u, q = u; if (d < 0.9995) { double w = std::acos(d), s = std::sin(w); p = std::sin(p * w) / s; q = std::sin(q * w) / s; }
  quat r{a.x * p + b.x * q, a.y * p + b.y * q, a.z * p + b.z * q, a.w * p + b.w * q}; double l = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w); return {r.x / l, r.y / l, r.z / l, r.w / l};
}
quat euler(double x, double y, double z) { return quat::axis({1, 0, 0}, x) * quat::axis({0, 1, 0}, y) * quat::axis({0, 0, 1}, z); }
mat4 mat4::compose(vec3 p, quat q, vec3 s) {
  vec3 x = q * vec3{s.x, 0, 0}, y = q * vec3{0, s.y, 0}, z = q * vec3{0, 0, s.z}; return {{x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}};
}
vec3 mat4::dir(vec3 v) const { return {m[0] * v.x + m[4] * v.y + m[8] * v.z, m[1] * v.x + m[5] * v.y + m[9] * v.z, m[2] * v.x + m[6] * v.y + m[10] * v.z}; }
vec3 mat4::point(vec3 v) const { return dir(v) + vec3{m[12], m[13], m[14]}; }
mat4 operator*(const mat4& a, const mat4& b) { mat4 r; for (int c = 0; c < 4; c++) for (int k = 0; k < 4; k++) { double s = 0; for (int j = 0; j < 4; j++) s += a.m[j * 4 + k] * b.m[c * 4 + j]; r.m[c * 4 + k] = s; } return r; }
double rng::operator()() { s = s * 1664525u + 1013904223u; uint32_t x = s; x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; return x / 4294967296.0; }
vec3 hex(const std::string& c) {
  if (c.size() != 7 || c[0] != '#' || !std::all_of(c.begin() + 1, c.end(), [](unsigned char q) { return std::isxdigit(q); })) throw std::runtime_error("\"" + c + "\" is not a colour. Write it like #ff8800");
  int v = std::stoi(c.substr(1), nullptr, 16); return {(v >> 16) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0};
}
std::string toHex(vec3 c) { char b[8]; auto q = [](double v) { return (int)std::lround(clamp(v) * 255); }; std::snprintf(b, 8, "#%02x%02x%02x", q(c.x), q(c.y), q(c.z)); return b; }

// ================================================================== painter
Rgba::Rgba(const std::string& s) {
  if (s.rfind("rgba(", 0) == 0) { if (std::sscanf(s.c_str(), "rgba(%lf,%lf,%lf,%lf)", &r, &g, &b, &a) != 4) throw std::runtime_error("\"" + s + "\" is not a colour"); r /= 255; g /= 255; b /= 255; return; }
  vec3 c = hex(s); r = c.x; g = c.y; b = c.z;
}
Rgba rgba(Rgba c, double a) { c.a = a; return c; }
Gradient& Gradient::addColorStop(double at, Rgba c) { stops.push_back({at, c}); return *this; }
void Canvas::clear() { std::fill(px.begin(), px.end(), 0); }
static double inside(const std::vector<vec3>& cs, double x, double y) { double k = 0; for (vec3 c : cs) k = std::max(k, clamp(c.z - std::hypot(x - c.x, y - c.y) + 0.5)); return k; }
void Canvas::dab(int x, int y, double k) {
  Rgba c = paint.flat;
  if (paint.grad && !paint.grad->stops.empty()) {
    const Gradient& g = *paint.grad; double X = x + 0.5, Y = y + 0.5, u;
    if (g.radial) u = (std::hypot(X - g.x1, Y - g.y1) - g.r0) / std::max(1e-9, g.r1 - g.r0);
    else { double dx = g.x1 - g.x0, dy = g.y1 - g.y0; u = ((X - g.x0) * dx + (Y - g.y0) * dy) / std::max(1e-9, dx * dx + dy * dy); }
    c = g.stops.front().second;
    for (size_t i = 0; i < g.stops.size(); i++) if (u >= g.stops[i].first) { c = g.stops[i].second; if (i + 1 < g.stops.size()) { auto& [a, p] = g.stops[i]; auto& [b, q] = g.stops[i + 1]; double v = clamp((u - a) / std::max(1e-9, b - a)); c.r = lerp(p.r, q.r, v); c.g = lerp(p.g, q.g, v); c.b = lerp(p.b, q.b, v); c.a = lerp(p.a, q.a, v); } }
  }
  double a = c.a * k; if (a <= 0) return;
  uint8_t* q = &px[((size_t)y * w + x) * 4]; double b = q[3] / 255.0, o = a + b * (1 - a), v[3] = {c.r, c.g, c.b};
  for (int i = 0; i < 3; i++) q[i] = (uint8_t)std::lround(255 * clamp((v[i] * a + q[i] / 255.0 * b * (1 - a)) / o)); q[3] = (uint8_t)std::lround(255 * o);
}
void Canvas::fillRect(double x, double y, double W, double H) {
  for (int j = std::max(0, (int)std::floor(y)); j < std::min((double)h, y + H); j++) for (int i = std::max(0, (int)std::floor(x)); i < std::min((double)w, x + W); i++) {
    double k = clamp(std::min(i + 1.0, x + W) - std::max((double)i, x)) * clamp(std::min(j + 1.0, y + H) - std::max((double)j, y)); if (!clipTo.empty()) k *= inside(clipTo, i + 0.5, j + 0.5); if (k > 0) dab(i, j, k); }
}
void Canvas::fill() { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { double k = inside(path, i + 0.5, j + 0.5); if (k > 0 && !clipTo.empty()) k *= inside(clipTo, i + 0.5, j + 0.5); if (k > 0) dab(i, j, k); } }
Tex tex(int w, int h, const std::function<void(Canvas&)>& draw) { auto t = std::make_shared<Texture>(w, h); draw(t->c); return t; }

// ================================================================== surfaces
Mat uniqueMat(color c, MatOpt o) { auto m = std::make_shared<Material>(); m->col = c; m->emitCol = o.emitCol.empty() ? c : color(o.emitCol); if (!o.sheen.empty()) m->sheen = o.sheen; m->s = std::move(o); return m; }
Mat surf(const std::string& c, MatOpt o) {
  static std::map<std::string, Mat> all; char b[420];
  std::snprintf(b, sizeof b, "%s|%d|%g|%g|%g|%g|%g|%g|%g|%s|%g|%g|%s|%p|%d|%g|%g|%d%d%d%d|%g|%g", c.c_str(), (int)o.pattern, o.w, o.h, o.rough, o.metal, o.grime, o.ink, o.emit, o.emitCol.c_str(), o.bump, o.bumpScale, o.sheen.c_str(), (void*)o.map.get(), o.local, o.env, o.opacity, (int)o.blend, o.depthWrite, o.unlit, o.fog, o.toon, o.outline);
  Mat& m = all[b]; if (!m) m = uniqueMat(c, o); return m;
}

// ================================================================== shapes
using V = Geometry::V;
static vec3 P(const V& v) { return {v.p[0], v.p[1], v.p[2]}; }
static vec3 Q(const V& v) { return {v.n[0], v.n[1], v.n[2]}; }
static V vert(vec3 p, vec3 n = {}, double u = 0, double v = 0) { return {{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {(float)u, (float)v}}; }
void Geometry::apply(const mat4& m) {
  vec3 a = m.dir({1, 0, 0}), b = m.dir({0, 1, 0}), c = m.dir({0, 0, 1}), A = cross(b, c), B = cross(c, a), C = cross(a, b); double s = dot(a, A) < 0 ? -1 : 1;
  for (V& q : v) { vec3 p = m.point(P(q)), n = Q(q); n = normalize((A * n.x + B * n.y + C * n.z) * s); q = vert(p, n, q.uv[0], q.uv[1]); }
  if (s < 0) for (size_t k = 0; k + 2 < i.size(); k += 3) std::swap(i[k + 1], i[k + 2]);
  dirty = true;
}
void Geometry::scale(double x, double y, double z) { apply(mat4::compose({}, {}, {x, y, z})); }
void Geometry::translate(double x, double y, double z) { apply(mat4::compose({x, y, z}, {}, {1, 1, 1})); }
void Geometry::rotateX(double a) { apply(mat4::compose({}, euler(a, 0, 0), {1, 1, 1})); }
void Geometry::rotateY(double a) { apply(mat4::compose({}, euler(0, a, 0), {1, 1, 1})); }
void Geometry::add(const Geometry& g) { uint32_t b = (uint32_t)v.size(); v.insert(v.end(), g.v.begin(), g.v.end()); for (uint32_t k : g.i) i.push_back(b + k); dirty = true; }
void Geometry::normals() {
  std::vector<vec3> n(v.size()); for (size_t k = 0; k + 2 < i.size(); k += 3) { vec3 a = P(v[i[k]]), f = cross(P(v[i[k + 1]]) - a, P(v[i[k + 2]]) - a); for (int j = 0; j < 3; j++) n[i[k + j]] += f; }
  std::map<std::array<int, 3>, vec3> same; auto key = [&](const V& q) { return std::array<int, 3>{(int)std::lround(q.p[0] * 1e5), (int)std::lround(q.p[1] * 1e5), (int)std::lround(q.p[2] * 1e5)}; };   // seams share one normal
  for (size_t k = 0; k < v.size(); k++) same[key(v[k])] += n[k];
  for (size_t k = 0; k < v.size(); k++) { vec3 m = same[key(v[k])]; if (dot(m, n[k]) < 0.25 * length(m) * length(n[k])) m = n[k]; m = normalize(m); v[k].n[0] = (float)m.x; v[k].n[1] = (float)m.y; v[k].n[2] = (float)m.z; }
  dirty = true;
}
template <class F> static Geo kept(const std::string& key, F make) { static std::map<std::string, Geo> all; Geo& g = all[key]; if (!g) g = make(); return g; }
template <class... A> static std::string words(const char* n, A... a) { std::string s = n; ((s += "|" + std::to_string(a)), ...); return s; }
static void quads(Geometry& g, int nu, int nv) { for (int a = 0; a < nv; a++) for (int b = 0; b < nu; b++) { uint32_t q = a * (nu + 1) + b, r = q + nu + 1; g.i.insert(g.i.end(), {q, q + 1, r + 1, q, r + 1, r}); } }
Geo sphereGeo(double r, int ws, int hs, double p0, double pl, double t0, double tl) {
  return kept(words("s", r, ws, hs, p0, pl, t0, tl), [&] { auto g = std::make_shared<Geometry>(); for (int j = 0; j <= hs; j++) for (int i = 0; i <= ws; i++) { double u = i / (double)ws, v = 1 - j / (double)hs, a = p0 + u * pl, t = t0 + v * tl; vec3 n{-std::cos(a) * std::sin(t), std::cos(t), std::sin(a) * std::sin(t)}; g->v.push_back(vert(n * r, n, u, 1 - v)); } quads(*g, ws, hs); return g; });
}
Geo cylinderGeo(double top, double bot, double h, int seg) {
  return kept(words("c", top, bot, h, seg), [&] {
    auto g = std::make_shared<Geometry>(); double sl = (bot - top) / h; for (int j = 0; j < 2; j++) for (int i = 0; i <= seg; i++) { double u = i / (double)seg, a = u * 2 * PI, r = j ? top : bot; g->v.push_back(vert({std::sin(a) * r, (j - 0.5) * h, std::cos(a) * r}, normalize({std::sin(a), sl, std::cos(a)}), u, j)); } quads(*g, seg, 1);
    for (int j = 0; j < 2; j++) if (double r = j ? top : bot; r > 0) { uint32_t c = (uint32_t)g->v.size(); vec3 n{0, j ? 1.0 : -1.0, 0}; g->v.push_back(vert({0, (j - 0.5) * h, 0}, n, 0.5, 0.5)); for (int i = 0; i <= seg; i++) { double a = i * 2 * PI / seg; g->v.push_back(vert({std::sin(a) * r, (j - 0.5) * h, std::cos(a) * r}, n, 0.5 + 0.5 * std::sin(a), 0.5 + 0.5 * std::cos(a))); } for (int i = 0; i < seg; i++) { uint32_t p = c + 1 + i, q = p + 1; if (j) g->i.insert(g->i.end(), {c, p, q}); else g->i.insert(g->i.end(), {c, q, p}); } }
    return g; });
}
Geo coneGeo(double r, double h, int seg) { return cylinderGeo(0, r, h, seg); }
Geo torusGeo(double R, double r, int rad, int tub) { return kept(words("t", R, r, rad, tub), [&] { return gridGeo(tub, rad, [=](double u, double v) { double a = u * 2 * PI, b = v * 2 * PI; return vec3{(R + r * std::cos(b)) * std::cos(a), (R + r * std::cos(b)) * std::sin(a), r * std::sin(b)}; }); }); }
Geo icoGeo(double r, int detail) {
  if (detail) detail = std::max(detail, 3);   // round enough for a big screen
  return kept(words("i", r, detail), [&] {
    double t = (1 + std::sqrt(5.0)) / 2; std::vector<vec3> p{{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t}, {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    std::vector<uint32_t> f{0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8, 3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1};
    for (vec3& q : p) q = normalize(q);
    for (int d = 0; d < detail; d++) { std::map<std::pair<uint32_t, uint32_t>, uint32_t> mid; auto m = [&](uint32_t a, uint32_t b) { auto k = std::minmax(a, b); auto it = mid.find(k); if (it != mid.end()) return it->second; p.push_back(normalize(p[a] + p[b])); return mid[k] = (uint32_t)p.size() - 1; }; std::vector<uint32_t> n; for (size_t k = 0; k < f.size(); k += 3) { uint32_t a = f[k], b = f[k + 1], c = f[k + 2], x = m(a, b), y = m(b, c), z = m(c, a); n.insert(n.end(), {a, x, z, b, y, x, c, z, y, x, y, z}); } f = n; }
    auto g = std::make_shared<Geometry>(); for (vec3 q : p) g->v.push_back(vert(q * r, q, 0.5 + std::atan2(q.x, q.z) / (2 * PI), 0.5 + 0.5 * q.y)); g->i = f; return g; });
}
Geo planeGeo(double w, double h) { return kept(words("p", w, h), [&] { auto g = std::make_shared<Geometry>(); for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) g->v.push_back(vert({(i - 0.5) * w, (j - 0.5) * h, 0}, {0, 0, 1}, i, j)); quads(*g, 1, 1); return g; }); }
Geo boxGeo(double x, double y, double z, double r) {
  r = std::min(r, 0.499 * std::min({x, y, z}));
  return kept(words("b", x, y, z, r), [&] {   // every face is a net whose outer rows bend round the edge
    auto g = std::make_shared<Geometry>(); double h[3] = {x / 2, y / 2, z / 2}; int n = r <= 0 ? 0 : r < 0.025 ? 1 : 4;
    for (int ax = 0; ax < 3; ax++) for (int s : {-1, 1}) {
      int a = (ax + 1) % 3, b = (ax + 2) % 3; if (s < 0) std::swap(a, b);
      auto line = [&](double H) { std::vector<std::pair<double, double>> o; if (!n) return std::vector<std::pair<double, double>>{{-H, 0}, {H, 0}}; for (int k = 0; k <= n; k++) o.push_back({-(H - r), -std::tan((n - k) * PI / 4 / n)}); for (int k = 0; k <= n; k++) o.push_back({H - r, std::tan(k * PI / 4 / n)}); return o; };
      auto la = line(h[a]), lb = line(h[b]); uint32_t base = (uint32_t)g->v.size(); int A = (int)la.size(), B = (int)lb.size();
      for (auto& [pb, tb] : lb) for (auto& [pa, ta] : la) { double in[3], t[3]; in[ax] = s * (h[ax] - r); in[a] = pa; in[b] = pb; t[ax] = s; t[a] = ta; t[b] = tb; vec3 d = normalize({t[0], t[1], t[2]}), c{in[0], in[1], in[2]}; if (!n) c = {in[0], in[1], in[2]}; vec3 p = c + d * std::max(0.0, r); double q[3] = {p.x, p.y, p.z}; g->v.push_back(vert(p, d, 0.5 + q[a] / (2 * h[a]), 0.5 + q[b] / (2 * h[b]))); }
      for (int j = 0; j + 1 < B; j++) for (int i = 0; i + 1 < A; i++) { uint32_t q = base + j * A + i, w = q + A; g->i.insert(g->i.end(), {q, q + 1, w + 1, q, w + 1, w}); }
    }
    return g; });
}
Geo gridGeo(int nu, int nv, const std::function<vec3(double, double)>& f, bool smooth) {
  auto g = std::make_shared<Geometry>(); nu = std::max(1, nu); nv = std::max(1, nv);
  for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) g->v.push_back(vert(f(i / (double)nu, j / (double)nv), {}, i / (double)nu, j / (double)nv));
  quads(*g, nu, nv);
  if (!smooth) { Geometry o; for (uint32_t k : g->i) { o.i.push_back((uint32_t)o.v.size()); o.v.push_back(g->v[k]); } for (size_t k = 0; k + 2 < o.v.size(); k += 3) { vec3 a = P(o.v[k]), n = normalize(cross(P(o.v[k + 1]) - a, P(o.v[k + 2]) - a)); for (int j = 0; j < 3; j++) o.v[k + j] = vert(P(o.v[k + j]), n, o.v[k + j].uv[0], o.v[k + j].uv[1]); } *g = o; return g; }
  g->normals(); return g;
}
Geo latheGeo(const std::vector<vec2>& p, int seg, double p0, double pl) {
  auto g = std::make_shared<Geometry>(); int n = (int)p.size(); double run = 0; std::vector<double> at{0}; for (int j = 1; j < n; j++) at.push_back(run += std::hypot(p[j].x - p[j - 1].x, p[j].y - p[j - 1].y));
  for (int j = 0; j < n; j++) for (int side = 0; side < 2; side++) {   // a sharp turn of the outline keeps a sharp edge
    if ((side == 0 && j == 0) || (side == 1 && j == n - 1)) continue;
    auto nrm = [&](int a) { vec2 d = p[a + 1] - p[a]; double l = std::max(1e-9, std::hypot(d.x, d.y)); return vec2{d.y / l, -d.x / l}; }; vec2 m = nrm(side ? j : j - 1); if (j > 0 && j < n - 1) { vec2 o = nrm(side ? j - 1 : j); if (m.x * o.x + m.y * o.y > 0.55) m = (m + o) * 0.5; }
    for (int i = 0; i <= seg; i++) { double u = i / (double)seg, a = p0 + u * pl; g->v.push_back(vert({std::sin(a) * p[j].x, p[j].y, std::cos(a) * p[j].x}, normalize({std::sin(a) * m.x, m.y, std::cos(a) * m.x}), u, run > 0 ? at[j] / run : 0)); }
  }
  for (int j = 0; j + 1 < n; j++) { uint32_t b = (uint32_t)(2 * j * (seg + 1)); for (int i = 0; i < seg; i++) { uint32_t q = b + i, r = q + seg + 1; g->i.insert(g->i.end(), {q, q + 1, r + 1, q, r + 1, r}); } }
  return g;
}
Geo tubeGeo(const std::vector<vec3>& in, double r, int seg) {
  std::vector<vec3> p = in.size() < 7 ? catmull(in, 6) : in; auto g = std::make_shared<Geometry>(); int n = (int)p.size(); vec3 up{};
  for (int k = 0; k < n; k++) {
    vec3 d = normalize(p[std::min(n - 1, k + 1)] - p[std::max(0, k - 1)]); if (!k) up = normalize(cross(std::fabs(d.y) < 0.9 ? vec3{0, 1, 0} : vec3{1, 0, 0}, d)); else up = normalize(up - d * dot(up, d)); vec3 s = cross(d, up);
    for (int i = 0; i <= seg; i++) { double a = i * 2 * PI / seg; vec3 o = up * std::cos(a) + s * std::sin(a); g->v.push_back(vert(p[k] + o * r, o, i / (double)seg, k / (double)(n - 1))); }
  }
  quads(*g, seg, n - 1);
  for (int e : {0, 1}) { uint32_t c = (uint32_t)g->v.size(), b = e ? (n - 1) * (seg + 1) : 0; vec3 d = normalize(e ? p[n - 1] - p[n - 2] : p[0] - p[1]); g->v.push_back(vert(p[e ? n - 1 : 0], d)); for (int i = 0; i < seg; i++) { if (e) g->i.insert(g->i.end(), {c, b + i, b + i + 1}); else g->i.insert(g->i.end(), {c, b + i + 1, b + i}); } }
  return g;
}
void Shape::bezierTo(double ax, double ay, double bx, double by, double x, double y) { vec2 s = p.back(); for (int k = 1; k <= 14; k++) { double u = k / 14.0, v = 1 - u; p.push_back(s * (v * v * v) + vec2{ax, ay} * (3 * v * v * u) + vec2{bx, by} * (3 * v * u * u) + vec2{x, y} * (u * u * u)); } }
void Shape::quadTo(double ax, double ay, double x, double y) { vec2 s = p.back(); for (int k = 1; k <= 10; k++) { double u = k / 10.0, v = 1 - u; p.push_back(s * (v * v) + vec2{ax, ay} * (2 * v * u) + vec2{x, y} * (u * u)); } }
static std::vector<vec2> tidy(const Shape& s) {   // no doubled points, anti-clockwise
  std::vector<vec2> p; for (vec2 q : s.p) if (p.empty() || std::hypot(q.x - p.back().x, q.y - p.back().y) > 1e-6) p.push_back(q); while (p.size() > 1 && std::hypot(p[0].x - p.back().x, p[0].y - p.back().y) < 1e-6) p.pop_back();
  double a = 0; for (size_t i = 0; i < p.size(); i++) { vec2 q = p[(i + 1) % p.size()]; a += p[i].x * q.y - q.x * p[i].y; } if (a < 0) std::reverse(p.begin(), p.end()); return p;
}
static std::vector<uint32_t> ears(const std::vector<vec2>& p) {
  std::vector<uint32_t> id(p.size()), o; for (size_t k = 0; k < p.size(); k++) id[k] = (uint32_t)k; auto cr = [](vec2 a, vec2 b, vec2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
  for (size_t guard = 0; id.size() > 2 && guard < p.size() * p.size() + 9; ) { bool cut = false; size_t n = id.size();
    for (size_t k = 0; k < n && !cut; k++) { uint32_t a = id[(k + n - 1) % n], b = id[k], c = id[(k + 1) % n]; if (cr(p[a], p[b], p[c]) <= 1e-12) continue; bool in = false; for (uint32_t q : id) if (q != a && q != b && q != c && cr(p[a], p[b], p[q]) >= 0 && cr(p[b], p[c], p[q]) >= 0 && cr(p[c], p[a], p[q]) >= 0) { in = true; break; } if (in) continue; o.insert(o.end(), {a, b, c}); id.erase(id.begin() + (long long)k); cut = true; }
    if (!cut) id.erase(id.begin()); guard++; }
  return o;
}
Geo shapeGeo(const Shape& s) { auto p = tidy(s); auto g = std::make_shared<Geometry>(); for (vec2 q : p) g->v.push_back(vert({q.x, q.y, 0}, {0, 0, 1}, q.x, q.y)); g->i = ears(p); return g; }
Geo extrudeGeo(const Shape& s, ExtrudeOpt o) {
  auto p = tidy(s); auto g = std::make_shared<Geometry>(); size_t n = p.size(); auto t = ears(p); double b = o.bevel; std::vector<vec2> out(n);
  for (size_t k = 0; k < n; k++) { vec2 e = p[k] - p[(k + n - 1) % n], f = p[(k + 1) % n] - p[k]; double le = std::hypot(e.x, e.y), lf = std::hypot(f.x, f.y); vec2 m{e.y / le + f.y / lf, -e.x / le - f.x / lf}; double l = std::max(0.35, std::hypot(m.x, m.y)); out[k] = {m.x / l, m.y / l}; }
  for (int side : {0, 1}) { uint32_t c = (uint32_t)g->v.size(); double z = side ? o.depth + b : -b; for (vec2 q : p) g->v.push_back(vert({q.x, q.y, z}, {0, 0, side ? 1.0 : -1.0}, q.x, q.y)); for (size_t k = 0; k < t.size(); k += 3) { if (side) g->i.insert(g->i.end(), {c + t[k], c + t[k + 1], c + t[k + 2]}); else g->i.insert(g->i.end(), {c + t[k], c + t[k + 2], c + t[k + 1]}); } }
  std::vector<std::array<double, 4>> ring; if (b > 0) for (int k = 0; k <= 3; k++) { double a = k * PI / 6; ring.push_back({b * std::sin(a), -b * std::cos(a), std::sin(a), -std::cos(a)}); } else ring.push_back({0, 0, 1, 0}); size_t half = ring.size(); for (size_t k = 0; k < half; k++) { auto r = ring[half - 1 - k]; ring.push_back({r[0], o.depth - r[1], r[2], -r[3]}); }
  for (size_t k = 0; k < n; k++) { size_t q = (k + 1) % n; vec2 d = p[q] - p[k]; double l = std::hypot(d.x, d.y); vec2 fn{d.y / l, -d.x / l}; vec2 na = out[k].x * fn.x + out[k].y * fn.y > 0.8 ? out[k] : fn, nb = out[q].x * fn.x + out[q].y * fn.y > 0.8 ? out[q] : fn; uint32_t c = (uint32_t)g->v.size();
    for (auto& r : ring) { g->v.push_back(vert({p[k].x + out[k].x * r[0], p[k].y + out[k].y * r[0], r[1]}, normalize({na.x * r[2], na.y * r[2], r[3]}))); g->v.push_back(vert({p[q].x + out[q].x * r[0], p[q].y + out[q].y * r[0], r[1]}, normalize({nb.x * r[2], nb.y * r[2], r[3]}))); }
    for (uint32_t j = 0; j + 1 < ring.size(); j++) { uint32_t a = c + 2 * j; g->i.insert(g->i.end(), {a, a + 1, a + 3, a, a + 3, a + 2}); } }
  return g;
}

// ================================================================== scene tree
N group(std::initializer_list<N> kids) { auto n = std::make_shared<Node>(); for (auto& k : kids) n->add(k); return n; }
N mesh(Geo g, Mat m, vec3 p, quat q) { auto n = std::make_shared<Node>(); n->geo = std::move(g); n->mat = std::move(m); n->pos = p; n->rot = q; n->cast = n->mat->s.blend == Blend::None; return n; }
N box(vec3 s, vec3 p, Mat m, BoxOpt o) { double k = std::min({s.x, s.y, s.z}); return mesh(boxGeo(s.x, s.y, s.z, o.r >= 0 ? o.r : k < 0.012 ? 0 : std::min(0.018, k * 0.12)), std::move(m), p, euler(o.rot.x, o.rot.y, o.rot.z)); }
N bar(vec3 a, vec3 b, double d, Mat m, bool caps) {
  vec3 v = b - a; double l = length(v); N n = mesh(cylinderGeo(0.5, 0.5, 1, d > 0.4 ? 28 : d > 0.06 ? 14 : 8), m, (a + b) * 0.5, quat::between({0, 1, 0}, v)); n->scl = {d, l, d}; if (!caps) return n;
  N g = group({n}); for (vec3 p : {a, b}) { N c = mesh(sphereGeo(0.5, 12, 8), m, p); c->scl = {d, d, d}; g->add(c); } return g;
}
N many(Geo g, Mat m, const std::vector<Put>& where, bool cast) { N n = mesh(std::move(g), std::move(m)); n->cast = cast; for (const Put& p : where) n->inst.push_back(mat4::compose(p.at, euler(0, p.turn, 0) * euler(0, 0, p.lean), {p.size, p.size, p.size})); return n; }
N bake(N root) {
  N out = group(); struct Key { Material* m; bool cast; int order; auto operator<=>(const Key&) const = default; }; std::map<Key, N> big;
  std::function<void(const N&, const mat4&)> walk = [&](const N& n, const mat4& up) {
    if (n->dynamic || !n->visible) { N w = group({n}); w->local = up; out->add(w); return; }
    mat4 at = up * n->own();
    if (n->geo && !n->inst.empty()) { N c = mesh(n->geo, n->mat); c->cast = n->cast; c->order = n->order; for (auto& i : n->inst) c->inst.push_back(at * i); out->add(c); }
    else if (n->geo) { N& b = big[{n->mat.get(), n->cast, n->order}]; if (!b) { b = mesh(std::make_shared<Geometry>(), n->mat); b->cast = n->cast; b->order = n->order; out->add(b); } Geometry g = *n->geo; g.apply(at); b->geo->add(g); }
    for (auto& k : n->kids) walk(k, at);
  };
  bool dyn = root->dynamic; root->dynamic = false; walk(root, {}); out->dynamic = dyn; return out;
}
N decal(Tex t, double w, double h, vec3 p, DecalOpt o) { N n = mesh(planeGeo(w, h), uniqueMat("#ffffff", {.pattern = Pat::None, .emit = o.emit, .map = std::move(t), .blend = Blend::Alpha, .depthWrite = false}), p); n->order = 1; n->cast = false; return n; }

// ================================================================== light by name
Look::Look(const std::string& n) {
  struct L { Glow sun, amb, side, bounce; std::array<std::string, 3> sky; double clouds, stars, moon, bloom, expo; const char* fog; };
  static const std::map<std::string, L> all{
    {"day",       {{"#fff1d6", 3.0}, {"#a9ccf2", 0.95}, {"#9fc0ff", 0.45}, {"#d9c9a0", 0.55}, {"#1f6fd6", "#5fb0f0", "#cfe8f6"}, 0.6, 0, 0, 0.30, 1.0, "#bcd8ee"}},
    {"country",   {{"#ffe9c8", 3.1}, {"#a6cbf0", 0.92}, {"#9fc0ff", 0.42}, {"#cfd08e", 0.60}, {"#1f6fd6", "#5fb0f0", "#e4eedc"}, 0.7, 0, 0, 0.32, 1.0, "#c4dcea"}},
    {"cityDay",   {{"#fff0d8", 3.0}, {"#a9c4ee", 0.95}, {"#a8b8ff", 0.45}, {"#d8c8b0", 0.55}, {"#1c62cc", "#4f9fea", "#c4e0f4"}, 0.6, 0, 0, 0.30, 1.0, "#bcd2ea"}},
    {"golden",    {{"#ffc98a", 7.0}, {"#b9a4d8", 0.85}, {"#8fa0f0", 0.45}, {"#ffb070", 0.70}, {"#5f8fd8", "#f6b8a0", "#ffe3b0"}, 0.7, 0, 0, 0.45, 1.0, "#ffd3a6"}},
    {"dusk",      {{"#ff9fae", 5.6}, {"#7a68c8", 1.00}, {"#6f7cf0", 0.60}, {"#e0709a", 0.55}, {"#2b2a78", "#6a4bb0", "#ff9e7d"}, 0.7, 0.35, 0, 0.55, 1.12, "#b06a9a"}},
    {"night",     {{"#a8c4ff", 0.52}, {"#4660c4", 0.85}, {"#5a7cf0", 0.55}, {"#3a4aa0", 0.45}, {"#0b1550", "#1c2f86", "#3f69c4"}, 0.45, 1, 1, 0.65, 1.2, "#2c4694"}},
    {"roomNight", {{"#a8c4ff", 0.35}, {"#4a5cb0", 0.75}, {"#6a7cf0", 0.45}, {"#5a4a80", 0.40}, {"#0b1550", "#1c2f86", "#3f69c4"}, 0, 0, 0, 0.55, 1.25, "#2c3a74"}},
    {"storm",     {{"#d4deee", 0.80}, {"#8c9cc0", 1.05}, {"#8a9ac8", 0.45}, {"#6a7078", 0.45}, {"#28304a", "#46526e", "#8c9ab0"}, 1.3, 0, 0, 0.45, 1.1, "#66748c"}}};
  auto it = all.find(n); if (it == all.end()) throw std::runtime_error("no light \"" + n + "\"");
  const L& l = it->second; sun = l.sun; amb = l.amb; side = l.side; bounce = l.bounce; sky = l.sky; clouds = l.clouds; stars = l.stars; moon = l.moon; bloom = l.bloom; expo = l.expo; fogCol = l.fog;
}
void Camera::lookAt(vec3 t, double roll) {
  vec3 z = normalize(pos - t), x = normalize(cross({0, 1, 0}, z)), y = cross(z, x); double T = x.x + y.y + z.z; quat q;
  if (T > 0) { double s = std::sqrt(T + 1) * 2; q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, s / 4}; }
  else if (x.x > y.y && x.x > z.z) { double s = std::sqrt(1 + x.x - y.y - z.z) * 2; q = {s / 4, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
  else if (y.y > z.z) { double s = std::sqrt(1 + y.y - x.x - z.z) * 2; q = {(y.x + x.y) / s, s / 4, (z.y + y.z) / s, (z.x - x.z) / s}; }
  else { double s = std::sqrt(1 + z.z - x.x - y.y) * 2; q = {(z.x + x.z) / s, (z.y + y.z) / s, s / 4, (x.y - y.x) / s}; }
  rot = q * quat::axis({0, 0, 1}, roll);
}
void World::to(double t) { time = t; if (camera) camera(t, cam); for (size_t i = 0; i < ticks.size(); i++) ticks[i](t, *this); if (camera) camera(t, cam); for (size_t i = 0; i < lateTicks.size(); i++) lateTicks[i](t, *this); }
std::function<void(double, Camera&)> cameraPath(std::vector<CamKey> k) {
  if (k.empty()) throw std::runtime_error("cameraPath needs at least one place");
  return [k](double t, Camera& c) {
    auto at = [&](size_t i, double q, vec3& p, vec3& l, double& f) { vec3 d = normalize(k[i].look - k[i].p); p = k[i].p + d * (k[i].creep * std::max(0.0, q - k[i].t) / 2.5); l = k[i].look; f = k[i].fov; };
    vec3 p, l; double f; at(0, t, p, l, f);
    for (size_t i = 1; i < k.size(); i++) if (t > k[i].t) { double u = k[i].move > 0 ? ease((t - k[i].t) / k[i].move, k[i].ease) : 1; vec3 q, m; double g; at(i, t, q, m, g); p = mix(p, q, u); l = mix(l, m, u); f = lerp(f, g, u); }
    c.pos = p; c.fov = f; c.lookAt(l);
  };
}

// ================================================================== air
static double hash(int i, int k) { double s = std::sin(i * 91.345 + k * 47.853 + 0.7) * 24634.6345; return s - std::floor(s); }
static void bits(World& w, const std::string& col, int n, double size, double glow, vec3 wind) {   // dust in the light: a box of it travels with the camera
  static Tex dot = tex(64, 64, [](Canvas& c) { for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { uint8_t v = (uint8_t)std::lround(255 * std::pow(clamp(1 - std::hypot(x - 31.5, y - 31.5) / 31.5), 1.8)); for (int k = 0; k < 4; k++) c.px[(y * 64 + x) * 4 + k] = v; } });
  N m = mesh(planeGeo(1, 1), uniqueMat(hex(col) * glow, {.map = dot, .blend = Blend::Add, .depthWrite = false, .unlit = true})); m->dynamic = true; m->order = 7; m->inst.resize(n); Node* p = m.get(); w.add(m);
  w.lateTick([=](double t, World& q) { vec3 c = q.cam.pos + q.cam.rot * vec3{0, 0, -4.5}; const double H[3] = {4, 5, 4}; for (int i = 0; i < n; i++) { double b[3] = {hash(i, 1) * 8 + wind.x * t + 0.25 * std::sin(0.5 * t + i), hash(i, 2) * 10 + wind.y * t + 0.2 * std::sin(0.37 * t + 2 * i), hash(i, 3) * 8 + wind.z * t}, o[3] = {c.x, c.y, c.z}, v[3]; for (int k = 0; k < 3; k++) { double r = b[k] - o[k] + H[k]; v[k] = o[k] - H[k] + r - std::floor(r / (2 * H[k])) * 2 * H[k]; } double s = size * (0.4 + hash(i, 4)) * (0.6 + 0.4 * std::sin(1.3 * t + 5 * hash(i, 5))); p->inst[i] = mat4::compose({v[0], v[1], v[2]}, q.cam.rot, {s, s, s}); } });
}
void breathe(World& w, Air a) { w.look.fogCol = a.col; w.look.haze = a.haze; w.look.hazeLen = a.len; w.look.hazeFrom = a.from; w.look.veil = a.veil * 0.3; w.look.mist = a.soft * 0.4 * (1 - a.thin); if (!a.bits.empty()) bits(w, "#ffffff", (int)(150 * a.amount), 0.030, 0.35, a.wind); }
void breathe(World& w, AirOpt o) {
  Look& L = w.look; double k = o.strength; bool wet = o.weather == "rain", fog = o.weather == "foggy", night = o.time == "night"; L.haze = clamp((fog ? 0.98 : wet ? 0.85 : 0.62) * (0.4 + 0.75 * k)); L.hazeFrom = fog ? 3 : 14; L.hazeLen = (fog ? 26 : wet ? 60 : o.place == "city" ? 90 : 120) / std::max(0.3, k); L.mist = (o.time == "morning" ? 0.5 : fog ? 0.8 : 0.12) * k; L.veil = 0.05 * k;
  if (!wet) { bits(w, night ? "#9fc0ff" : "#fff0c8", (int)(110 * k), 0.022, night ? 0.5 : 0.35, {0.14, 0.03, 0}); return; }
  N r = mesh(cylinderGeo(0.5, 0.5, 1, 4), uniqueMat("#cfdcf0", {.opacity = 0.34, .blend = Blend::Alpha, .depthWrite = false, .unlit = true})); r->dynamic = true; r->order = 7; r->inst.resize(900); Node* p = r.get(); w.add(r); double g = o.ground;
  w.lateTick([=](double t, World& q) { vec3 c = q.cam.pos + q.cam.rot * vec3{0, 0, -6}; for (int i = 0; i < 900; i++) { double v = 11 + 4 * hash(i, 4), y = 10 - std::fmod(hash(i, 2) * 11 + v * t, 11.0), x = c.x + (hash(i, 1) - 0.5) * 12, z = c.z + (hash(i, 3) - 0.5) * 13; p->inst[i] = std::hypot(x - q.cam.pos.x, z - q.cam.pos.z) < 1.6 ? mat4::compose({}, {}, {0, 0, 0}) : mat4::compose({x - 0.08 * y, std::max(g, g + y), z}, euler(0, 0, 0.08), {0.007, 0.55 + 0.25 * hash(i, 5), 0.007}); } });
}

// ================================================================== trees, houses, cars
N tree(vec3 at, TreeOpt o) {
  N g = group(); int s = (int)(o.seed * 13); double h = o.h; Mat bark = surf("#6b4a34", {.pattern = Pat::Planks, .w = 0.5, .h = 0.06}); auto q = [&](int i, int k) { return hash(i + s, k); };
  g->add(mesh(latheGeo({{0.075 * h, 0}, {0.045 * h, 0.06 * h}, {0.034 * h, 0.3 * h}, {0.026 * h, 0.62 * h}}, 10), bark)); for (int i = 0; i < 4; i++) { double a = i * 1.7 + s, y = h * (0.34 + 0.07 * i); g->add(bar({0, y, 0}, {std::cos(a) * 0.2 * h, y + 0.17 * h, std::sin(a) * 0.2 * h}, 0.026 * h, bark)); }
  auto lump = [&](int v) { Geometry b = *icoGeo(1, o.detail > 0.7 ? 3 : 2); for (auto& k : b.v) { double f = 1 + 0.11 * std::sin(5 * k.p[0] + v) * std::sin(5 * k.p[1] + 2 * v) + 0.08 * std::sin(9 * k.p[2] + 3 * v); for (float& c : k.p) c *= (float)f; } b.normals(); return std::make_shared<Geometry>(b); };
  std::string tone[3] = {toHex(mix(hex(o.col), hex("#1f4a3a"), 0.35)), o.col, toHex(mix(hex(o.col), hex("#e6e06a"), 0.35))};
  for (int c = 0; c < 3; c++) { std::vector<Put> p; for (int i = c; i < 21; i += 3) { double a = i * 2.4 + s, r = std::sqrt(q(i, 1)) * 0.27 * h, y = h * (0.58 + 0.30 * q(i, 2)) + (c - 1) * 0.05 * h; p.push_back({{std::cos(a) * r * (1.2 - 0.7 * (y / h - 0.55)), y, std::sin(a) * r}, h * (0.13 + 0.06 * q(i, 3)) * (1.1 - 0.12 * c), i * 1.0}); } g->add(many(lump(c), surf(tone[c], {.pattern = Pat::Grass, .w = 0.3}), p)); }
  g = bake(g); g->pos = at; return g;
}
N tower(vec3 at, double w, double d, double h, int style) {
  static const char* wall[] = {"#d9cbb8", "#8fa9c4", "#c98d6b", "#b9b6d3"}; static const char* trim[] = {"#f4ead8", "#dbe8f4", "#ecc9a8", "#e6e2f6"}; style = ((style % 4) + 4) % 4; N g = group(); Mat m = surf(wall[style], {.pattern = Pat::Block, .w = 3, .h = 3}), t = surf(trim[style]);
  g->add(box({w, h, d}, {0, h / 2, 0}, m)); g->add(box({w * 1.05, 0.5, d * 1.05}, {0, h + 0.1, 0}, t)); g->add(box({w * 0.4, 1.8, d * 0.4}, {w * 0.12, h + 1, 0}, m)); if (style % 2) g->add(bar({0, h, 0}, {0, h + 5, 0}, 0.14, t));
  std::vector<Put> lit, dark, sill; int nx = (int)(w / 2.1), nz = (int)(d / 2.1), ny = (int)(h / 2.6); auto put = [&](vec3 p, double turn, int k) { (hash(k, style + 3) < 0.42 ? lit : dark).push_back({p, 1, turn}); };
  for (int y = 0; y < ny; y++) { double Y = 1.8 + y * 2.6; if (Y > h - 0.9) break; for (int x = 0; x < nx; x++) put({(x - (nx - 1) / 2.0) * 2.1, Y, d / 2 + 0.02}, 0, y * 31 + x); for (int k : {-1, 1}) for (int z = 0; z < nz; z++) put({k * (w / 2 + 0.02), Y, (z - (nz - 1) / 2.0) * 2.1}, PI / 2, y * 37 + z + 900 * k); g->add(box({w + 0.16, 0.12, d + 0.16}, {0, Y - 0.85, 0}, t)); }
  Geo pane = boxGeo(1.25, 1.35, 0.08); if (!lit.empty()) g->add(many(pane, surf("#ffd894", {.rough = 0.3, .emit = 0.9, .emitCol = "#ffbe62"}), lit, false)); if (!dark.empty()) g->add(many(pane, surf("#3a5578", {.rough = 0.15, .env = 0.5}), dark, false));
  g = bake(g); g->pos = at; return g;
}
N trafficCar(const std::string& kind, const std::string& col) {
  bool van = kind == "van"; N g = group(); Mat p = surf(col, {.pattern = Pat::None, .rough = 0.28, .env = 0.35}), gl = surf("#1d2c44", {.pattern = Pat::None, .rough = 0.1, .env = 0.6}), blk = surf("#1c1d22", {.pattern = Pat::None}), chrome = surf("#d8dde6", {.pattern = Pat::None, .rough = 0.25, .metal = 0.6}); double L = 4.1, top = van ? 1.95 : 1.42;
  g->add(box({L, 0.62, 1.72}, {0, 0.66, 0}, p, {.r = 0.2})); double x0 = van ? -1.95 : -1.45, x1 = van ? 1.45 : 0.85; g->add(box({x1 - x0, top - 0.86, 1.52}, {(x0 + x1) / 2, (top + 0.9) / 2, 0}, gl, {.r = 0.2})); g->add(box({x1 - x0 - 0.12, 0.14, 1.46}, {(x0 + x1) / 2 - 0.02, top, 0}, p, {.r = 0.06})); for (double x : {x0 + 0.08, (x0 + x1) / 2, x1 - 0.12}) for (int k : {-1, 1}) g->add(bar({x, 0.92, k * 0.77}, {x, top, k * 0.71}, 0.08, p));
  for (double x : {-1.25, 1.25}) for (int k : {-1, 1}) { g->add(mesh(cylinderGeo(0.36, 0.36, 0.22, 24), blk, {x, 0.36, k * 0.80}, euler(PI / 2, 0, 0))); g->add(mesh(cylinderGeo(0.19, 0.19, 0.24, 18), chrome, {x, 0.36, k * 0.80}, euler(PI / 2, 0, 0))); }
  for (int k : {-1, 1}) { g->add(mesh(sphereGeo(0.13, 14, 10), surf("#fff6d8", {.pattern = Pat::None, .emit = 1.6}), {L / 2 - 0.06, 0.72, k * 0.58})); g->add(box({0.06, 0.13, 0.3}, {-L / 2 + 0.01, 0.76, k * 0.58}, surf("#ff3a30", {.pattern = Pat::None, .emit = 1.1}))); } g->add(box({0.1, 0.16, 1.5}, {L / 2, 0.44, 0}, chrome, {.r = 0.04})); g->add(box({0.1, 0.16, 1.5}, {-L / 2, 0.44, 0}, chrome, {.r = 0.04}));
  N o = bake(g); o->dynamic = true; return o;
}
N asphalt(double x0, double z0, double x1, double z1, double y) { N n = mesh(planeGeo(1, 1), surf("#5a5f70", {.pattern = Pat::Asphalt}), {(x0 + x1) / 2, y + 0.006, (z0 + z1) / 2}, euler(-PI / 2, 0, 0)); n->scl = {std::fabs(x1 - x0), std::fabs(z1 - z0), 1}; return n; }
N roadLine(vec2 a, vec2 b, double w, const std::string& col, double dash, double gap, double y) {
  N g = group(); Mat m = surf(col, {.pattern = Pat::Paint}); double l = std::hypot(b.x - a.x, b.y - a.y), turn = std::atan2(-(b.y - a.y), b.x - a.x); if (dash <= 0) dash = l;
  for (double s = 0; s < l - 1e-6; s += dash + gap) { double e = std::min(l, s + dash), c = (s + e) / 2 / l; g->add(box({e - s, 0.012, w}, {a.x + (b.x - a.x) * c, y, a.y + (b.y - a.y) * c}, m, {.r = 0, .rot = {0, turn, 0}})); } return bake(g);
}
Star::Star() {
  Tex ray = tex(128, 128, [](Canvas& c) { for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { double u = std::fabs(x - 63.5) / 63.5, v = std::fabs(y - 63.5) / 63.5, d = std::hypot(u, v), k = clamp(std::pow(clamp(1 - d), 3) * 0.8 + clamp(1 - u) * std::exp(-v * 34) + clamp(1 - v) * std::exp(-u * 34)); for (int i = 0; i < 4; i++) c.px[(y * 128 + x) * 4 + i] = (uint8_t)std::lround(255 * k); } });
  N n = mesh(planeGeo(1, 1), uniqueMat("#fff6d8", {.map = ray, .blend = Blend::Add, .depthWrite = false, .unlit = true, .fog = false})); n->order = 8; node->add(n); node->dynamic = true; node->visible = false;
}
void Star::show(double k, vec3 at, double size, World& w) { node->visible = k > 0.01; double s = 2.4 * size * k; node->pos = at + normalize(w.cam.pos - at) * 0.1; node->rot = w.cam.rot * euler(0, 0, 0.5 * k); node->scl = {s, s, s}; }
}  // namespace rk
