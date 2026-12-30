// render.cpp - draws a World with OpenGL 4.1 and hands out finished pictures. shortcut: Windows only (hidden window), add EGL when somebody needs Linux.
#include "kit.h"
#include "shaders.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef near
#undef far
#undef NEAR
#undef FAR
#include <GL/gl.h>
#include <GL/glext.h>
#include <fcntl.h>
#include <io.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#define GLS(X) X(GENBUFFERS, GenBuffers) X(BINDBUFFER, BindBuffer) X(BUFFERDATA, BufferData) X(BUFFERSUBDATA, BufferSubData) X(GENVERTEXARRAYS, GenVertexArrays) X(BINDVERTEXARRAY, BindVertexArray) X(DELETEBUFFERS, DeleteBuffers) X(DELETEVERTEXARRAYS, DeleteVertexArrays) \
  X(ENABLEVERTEXATTRIBARRAY, EnableVertexAttribArray) X(VERTEXATTRIBPOINTER, VertexAttribPointer) X(VERTEXATTRIBDIVISOR, VertexAttribDivisor) X(DRAWELEMENTSINSTANCED, DrawElementsInstanced) X(CREATESHADER, CreateShader) X(SHADERSOURCE, ShaderSource) X(COMPILESHADER, CompileShader) \
  X(GETSHADERIV, GetShaderiv) X(GETSHADERINFOLOG, GetShaderInfoLog) X(CREATEPROGRAM, CreateProgram) X(ATTACHSHADER, AttachShader) X(LINKPROGRAM, LinkProgram) X(GETPROGRAMIV, GetProgramiv) X(GETPROGRAMINFOLOG, GetProgramInfoLog) X(USEPROGRAM, UseProgram) X(GETUNIFORMLOCATION, GetUniformLocation) \
  X(UNIFORM1I, Uniform1i) X(UNIFORM1F, Uniform1f) X(UNIFORM2F, Uniform2f) X(UNIFORM3F, Uniform3f) X(UNIFORM4F, Uniform4f) X(UNIFORM3FV, Uniform3fv) X(UNIFORM4FV, Uniform4fv) X(UNIFORM1FV, Uniform1fv) X(UNIFORMMATRIX4FV, UniformMatrix4fv) X(ACTIVETEXTURE, ActiveTexture) X(GENERATEMIPMAP, GenerateMipmap) \
  X(GENFRAMEBUFFERS, GenFramebuffers) X(BINDFRAMEBUFFER, BindFramebuffer) X(FRAMEBUFFERTEXTURE2D, FramebufferTexture2D) X(CHECKFRAMEBUFFERSTATUS, CheckFramebufferStatus) X(BLITFRAMEBUFFER, BlitFramebuffer) X(TEXIMAGE2DMULTISAMPLE, TexImage2DMultisample) X(MAPBUFFERRANGE, MapBufferRange) X(UNMAPBUFFER, UnmapBuffer)
#define DECL(U, n) static PFNGL##U##PROC gl##n;
GLS(DECL)
namespace rk {
static double lin(double c) { return c <= 0 ? 0 : std::pow(c, 2.2); }
static vec3 lin(vec3 c) { return {lin(c.x), lin(c.y), lin(c.z)}; }
static vec3 lin(const Glow& g) { return lin(g.col) * g.k; }
struct Program {
  GLuint id = 0; std::unordered_map<std::string, GLint> at;
  Program(std::string vs, std::string fs) {
    id = glCreateProgram(); for (auto [t, s] : {std::pair{GL_VERTEX_SHADER, &vs}, {GL_FRAGMENT_SHADER, &fs}}) { GLuint h = glCreateShader(t); const char* c = s->c_str(); glShaderSource(h, 1, &c, nullptr); glCompileShader(h); GLint ok; glGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char b[4000]; glGetShaderInfoLog(h, 4000, nullptr, b); throw std::runtime_error(std::string("shader: ") + b); } glAttachShader(id, h); }
    glLinkProgram(id); GLint ok; glGetProgramiv(id, GL_LINK_STATUS, &ok); if (!ok) { char b[4000]; glGetProgramInfoLog(id, 4000, nullptr, b); throw std::runtime_error(std::string("shader link: ") + b); }
  }
  GLint u(const char* n) { auto it = at.find(n); return it != at.end() ? it->second : at[n] = glGetUniformLocation(id, n); }
  void use() { glUseProgram(id); }
  void i(const char* n, int v) { glUniform1i(u(n), v); }
  void f(const char* n, double v) { glUniform1f(u(n), (float)v); }
  void v2(const char* n, double a, double b) { glUniform2f(u(n), (float)a, (float)b); }
  void v3(const char* n, vec3 v) { glUniform3f(u(n), (float)v.x, (float)v.y, (float)v.z); }
  void v4(const char* n, double a, double b, double c, double d) { glUniform4f(u(n), (float)a, (float)b, (float)c, (float)d); }
  void m4(const char* n, const mat4& m) { float q[16]; for (int k = 0; k < 16; k++) q[k] = (float)m.m[k]; glUniformMatrix4fv(u(n), 1, GL_FALSE, q); }
};
static mat4 inverse(const mat4& m) {   // Gauss
  double a[4][8]; for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) a[r][c] = m.m[c * 4 + r], a[r][c + 4] = r == c;
  for (int c = 0; c < 4; c++) { int p = c; for (int r = c; r < 4; r++) if (std::fabs(a[r][c]) > std::fabs(a[p][c])) p = r; std::swap(a[c], a[p]); double d = a[c][c]; for (double& x : a[c]) x /= d; for (int r = 0; r < 4; r++) if (r != c) { double k = a[r][c]; for (int j = 0; j < 8; j++) a[r][j] -= k * a[c][j]; } }
  mat4 o; for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o.m[c * 4 + r] = a[r][c + 4]; return o;
}
static mat4 viewOf(vec3 p, quat q) { return mat4::compose({}, {-q.x, -q.y, -q.z, q.w}, {1, 1, 1}) * mat4::compose(-p, {}, {1, 1, 1}); }
struct Target { GLuint fb = 0, tex = 0, depth = 0; int w = 0, h = 0; };
class Renderer {
  struct Draw { Geometry* g; Material* m; int order; bool cast; std::vector<float> inst; size_t at = 0; int n = 0; double far = 0; };
  int W, H; HDC dc{}; GLuint empty = 0, ibuf = 0, white = 0, pbo[3]{}; int queued = 0; Target ms, pic, mir, sN, sF, aoA, aoB, out; std::vector<Target> glow; std::vector<Draw> draws; std::optional<Program> world, depth, sky, ao, blur, down, up, last;
  static constexpr double NEAR = 0.08, FAR = 700;

  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }
  void context() {
    HINSTANCE in = GetModuleHandleA(nullptr); WNDCLASSA c{}; c.style = CS_OWNDC; c.lpfnWndProc = proc; c.hInstance = in; c.lpszClassName = "goldstudio"; RegisterClassA(&c); HWND w = CreateWindowA("goldstudio", "", 0, 0, 0, 8, 8, nullptr, nullptr, in, nullptr); dc = GetDC(w);
    PIXELFORMATDESCRIPTOR p{}; p.nSize = sizeof p; p.nVersion = 1; p.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER; p.cColorBits = 32; p.cDepthBits = 24; SetPixelFormat(dc, ChoosePixelFormat(dc, &p), &p); HGLRC a = wglCreateContext(dc); wglMakeCurrent(dc, a);
    using Make = HGLRC(WINAPI*)(HDC, HGLRC, const int*); auto make = (Make)(void*)wglGetProcAddress("wglCreateContextAttribsARB"); const int want[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0}; HGLRC b = make ? make(dc, nullptr, want) : nullptr; if (!b) throw std::runtime_error("this computer has no OpenGL 4.1. Update the graphics driver"); wglMakeCurrent(dc, b); wglDeleteContext(a);
#define LOAD(U, n) gl##n = (PFNGL##U##PROC)(void*)wglGetProcAddress("gl" #n); if (!gl##n) throw std::runtime_error("OpenGL has no gl" #n);
    GLS(LOAD)
  }
  static GLuint image(int w, int h, GLenum in, GLenum fmt, GLenum type, bool compare = false) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, (GLint)in, w, h, 0, fmt, type, nullptr); for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, p, GL_LINEAR); for (GLenum p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, p, GL_CLAMP_TO_EDGE);
    if (compare) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); } return t;
  }
  static Target target(int w, int h, GLenum col, bool deep, bool many = false, bool compare = false) {
    Target t; t.w = w; t.h = h; glGenFramebuffers(1, &t.fb); glBindFramebuffer(GL_FRAMEBUFFER, t.fb); GLenum kind = many ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
    auto one = [&](GLenum f, bool d) { if (!many) return d ? image(w, h, f, GL_DEPTH_COMPONENT, GL_FLOAT, compare) : image(w, h, f, GL_RGBA, GL_FLOAT); GLuint x; glGenTextures(1, &x); glBindTexture(kind, x); glTexImage2DMultisample(kind, 4, f, w, h, GL_TRUE); return x; };
    if (col) { t.tex = one(col, false); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, kind, t.tex, 0); } else { glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE); }
    if (deep) { t.depth = one(GL_DEPTH_COMPONENT32F, true); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, kind, t.depth, 0); }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("the graphics card refused a picture buffer"); return t;
  }
  static void into(const Target& t) { glBindFramebuffer(GL_FRAMEBUFFER, t.fb); glViewport(0, 0, t.w, t.h); }
  static void bind(int unit, GLuint t) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_2D, t); }
  void load(Geometry& g) {
    if (!g.vao) { glGenVertexArrays(1, &g.vao); glGenBuffers(1, &g.vbo); glGenBuffers(1, &g.ibo); } if (!g.dirty) return; g.dirty = false;
    glBindVertexArray(g.vao); glBindBuffer(GL_ARRAY_BUFFER, g.vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(g.v.size() * sizeof(Geometry::V)), g.v.data(), GL_DYNAMIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(g.i.size() * 4), g.i.data(), GL_DYNAMIC_DRAW);
    const int n[] = {3, 3, 2}, o[] = {0, 12, 24}; for (int k = 0; k < 3; k++) { glEnableVertexAttribArray(k); glVertexAttribPointer(k, n[k], GL_FLOAT, GL_FALSE, sizeof(Geometry::V), (void*)(intptr_t)o[k]); } for (int k = 3; k < 6; k++) { glEnableVertexAttribArray(k); glVertexAttribDivisor(k, 1); }
  }
  static void load(Texture& t) {
    if (!t.gl) glGenTextures(1, &t.gl); if (!t.dirty) return; t.dirty = false; glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, t.gl); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t.c.w, t.c.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t.c.px.data()); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameterf(GL_TEXTURE_2D, 0x84FE, 8);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }
  void gather(const World& w) {
    draws.clear(); struct K { Geometry* g; Material* m; int o; bool c; bool operator==(const K&) const = default; }; struct Hsh { size_t operator()(const K& k) const { return (size_t)k.g * 31 ^ (size_t)k.m * 17 ^ (size_t)(k.o * 2 + k.c); } }; std::unordered_map<K, size_t, Hsh> seen;
    auto put = [](std::vector<float>& v, const mat4& m) { for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) v.push_back((float)m.m[c * 4 + r]); };
    std::function<void(Node&, const mat4&)> walk = [&](Node& n, const mat4& up) {
      if (!n.visible) return; mat4 at = up * n.own();
      if (n.geo && !n.geo->i.empty()) { bool solid = n.mat->s.blend == Blend::None; size_t k; if (solid) { auto [it, fresh] = seen.try_emplace({n.geo.get(), n.mat.get(), n.order, n.cast}, draws.size()); if (fresh) draws.push_back({n.geo.get(), n.mat.get(), n.order, n.cast, {}}); k = it->second; } else { k = draws.size(); draws.push_back({n.geo.get(), n.mat.get(), n.order, false, {}}); vec3 p = at.point({}); draws[k].far = length(p - w.cam.pos); }
        if (n.inst.empty()) put(draws[k].inst, at); else for (auto& i : n.inst) if (std::fabs(i.m[0]) + std::fabs(i.m[1]) + std::fabs(i.m[2]) + std::fabs(i.m[4]) + std::fabs(i.m[5]) > 5e-4) put(draws[k].inst, at * i); }
      for (auto& k : n.kids) walk(*k, at); };
    walk(*w.root, {}); std::stable_sort(draws.begin(), draws.end(), [](const Draw& a, const Draw& b) { bool A = a.m->s.blend != Blend::None, B = b.m->s.blend != Blend::None; if (A != B) return B; if (!A) return a.m < b.m; return a.order != b.order ? a.order < b.order : a.far > b.far; });
    size_t sum = 0; for (Draw& d : draws) { d.at = sum; d.n = (int)(d.inst.size() / 12); sum += d.inst.size(); } glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER, ibuf); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sum * 4), nullptr, GL_STREAM_DRAW); for (Draw& d : draws) if (d.n) glBufferSubData(GL_ARRAY_BUFFER, (GLintptr)(d.at * 4), (GLsizeiptr)(d.inst.size() * 4), d.inst.data());
    for (Draw& d : draws) { load(*d.g); if (d.m->s.map) load(*d.m->s.map); }
  }
  void issue(const Draw& d) { glBindVertexArray(d.g->vao); glBindBuffer(GL_ARRAY_BUFFER, ibuf); for (int r = 0; r < 3; r++) glVertexAttribPointer(3 + r, 4, GL_FLOAT, GL_FALSE, 48, (void*)(intptr_t)(d.at * 4 + r * 16)); glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)d.g->i.size(), GL_UNSIGNED_INT, nullptr, d.n); }
  mat4 shadow(const Target& t, const ShadowBox& b, vec3 sun) {
    Camera c; c.pos = b.center + sun * (b.depth / 2); c.lookAt(b.center); mat4 v = viewOf(c.pos, c.rot); double px = 2 * b.half / t.w; v.m[12] = std::round(v.m[12] / px) * px; v.m[13] = std::round(v.m[13] / px) * px; mat4 p; p.m[0] = p.m[5] = 1 / b.half; p.m[10] = -2 / b.depth; p.m[14] = -1; mat4 m = p * v;
    into(t); glClear(GL_DEPTH_BUFFER_BIT); depth->use(); depth->m4("VP", m); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3); for (auto& d : draws) if (d.cast && d.n && d.m->s.blend == Blend::None) issue(d); glDisable(GL_POLYGON_OFFSET_FILL); return m;
  }
  void light(Program& p, const World& w, vec3 eye) {
    const Look& L = w.look; p.use(); p.v3("eye", eye); p.v3("sunDir", w.sunDir); p.v3("sunCol", lin(L.sun)); p.v3("ambCol", lin(L.amb)); p.v3("sideCol", lin(L.side)); p.v3("bounceCol", lin(L.bounce)); p.v3("skyA", lin(hex(L.sky[0]))); p.v3("skyB", lin(hex(L.sky[1]))); p.v3("skyC", lin(hex(L.sky[2]))); p.v3("fogCol", lin(L.fogCol));
    p.v4("haze", L.haze, L.hazeFrom, std::max(1.0, L.hazeLen), L.mist); p.v4("skyOpt", L.clouds, L.stars, L.moon, w.time); p.v2("cineOpt", w.cine ? w.cine->rim : 0, w.cine ? w.cine->wrap : 0);
  }
  void scene(const World& w, const mat4& VP, vec3 eye, std::optional<double> clip, const mat4& a, const mat4& b, bool flat) {   // flat: the picture in the water
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDepthFunc(GL_LEQUAL); if (clip) glEnable(GL_CLIP_DISTANCE0);
    Program& p = *world; light(p, w, eye); p.m4("VP", VP); p.m4("mN", a); p.m4("mF", b); p.v4("clipY", clip.value_or(0), 1, clip.has_value(), 0); p.v3("faceCast", lin(w.look.face.cast)); p.v3("faceShade", lin(w.look.face.shade)); p.i("map", 0); p.i("mirror", 1); p.i("shN", 2); p.i("shF", 3); bind(1, flat ? white : mir.tex); bind(2, sN.depth); bind(3, sF.depth); glActiveTexture(GL_TEXTURE0);
    p.v4("mirrorOpt", mirrorY.value_or(0), mirrorY && !flat, 1.0 / W, 1.0 / H); { std::vector<Lamp> l = w.lamps; std::stable_sort(l.begin(), l.end(), [&](auto& x, auto& y) { return length(x.at - eye) - x.r < length(y.at - eye) - y.r; }); int n = std::min(24, (int)l.size()); float P[96], C[72]; for (int k = 0; k < n; k++) { vec3 c = lin(l[k].col) * l[k].k; float q[] = {(float)l[k].at.x, (float)l[k].at.y, (float)l[k].at.z, (float)l[k].r}, e[] = {(float)c.x, (float)c.y, (float)c.z}; std::copy(q, q + 4, P + 4 * k); std::copy(e, e + 3, C + 3 * k); } p.i("nLamp", n); if (n) { glUniform4fv(p.u("lampP"), n, P); glUniform3fv(p.u("lampC"), n, C); } }
    { int n = w.pool ? std::min(8, (int)w.pool->wakes.size()) : 0; float q[32], k[8]; for (int i = 0; i < n; i++) { auto& e = w.pool->wakes[i]; q[4 * i] = (float)e.at.x; q[4 * i + 1] = (float)e.at.y; q[4 * i + 2] = (float)e.dir.x; q[4 * i + 3] = (float)e.dir.y; k[i] = (float)e.k; } p.i("nWake", n); if (n) { glUniform4fv(p.u("wake"), n, q); glUniform1fv(p.u("wakeK"), n, k); } }
    Material* now = nullptr; bool skyDone = false; auto paintSky = [&] { if (skyDone) return; skyDone = true; Program& s = *sky; light(s, w, eye); s.m4("invVP", inverse(VP)); if (clip) glDisable(GL_CLIP_DISTANCE0); glBindVertexArray(empty); glDepthMask(GL_FALSE); glDrawArrays(GL_TRIANGLES, 0, 3); p.use(); now = nullptr; if (clip) glEnable(GL_CLIP_DISTANCE0); };
    for (const Draw& d : draws) {
      if (!d.n) continue; const MatOpt& s = d.m->s; bool see = s.blend != Blend::None; if (flat && !s.sheen.empty()) continue; if (see) { paintSky(); glEnable(GL_BLEND); glBlendFunc(GL_ONE, s.blend == Blend::Add ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA); glDepthMask(s.depthWrite); }
      if (d.m != now) { now = d.m; vec3 c = lin(d.m->col), e = lin(d.m->emitCol) * s.emit; p.v4("mCol", c.x, c.y, c.z, s.opacity); p.v4("mEmit", e.x, e.y, e.z, (int)s.pattern); p.v4("mA", s.w, s.h, s.rough, s.metal); p.v4("mB", s.grime, s.ink, s.env, s.bump); p.v4("mC", s.bumpScale, s.toon, s.unlit ? s.blend == Blend::Add && !s.map ? 2 : 1 : 0, s.fog); vec3 q = lin(d.m->sheen); p.v4("mSheen", q.x, q.y, q.z, !s.sheen.empty()); p.i("hasMap", s.map != nullptr); bind(0, s.map ? s.map->gl : white); }
      bool one = see && s.side == Side::Front && !s.map; if (one) glEnable(GL_CULL_FACE), glCullFace(GL_BACK); issue(d); if (one) glDisable(GL_CULL_FACE); if (s.outline > 0) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); p.f("hull", s.outline / 1000); issue(d); p.f("hull", 0); glDisable(GL_CULL_FACE); }
    }
    paintSky(); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_CLIP_DISTANCE0);
  }
  std::optional<double> mirrorY; Geo pond; Mat pondMat;
  void full(Program& p, const Target& t, std::initializer_list<std::pair<const char*, GLuint>> in) { into(t); p.use(); int k = 0; for (auto& [n, x] : in) { bind(k, x); p.i(n, k++); } }
  static void tri() { glDrawArrays(GL_TRIANGLES, 0, 3); }
 public:
  Renderer(int w, int h) : W(w), H(h) {
    context(); using namespace glsl; world.emplace(std::string(COMMON) + WORLD_VS, std::string(COMMON) + WORLD_FS); depth.emplace(DEPTH_VS, DEPTH_FS); sky.emplace(FULL_VS, std::string(COMMON) + SKY_FS); ao.emplace(FULL_VS, AO_FS); blur.emplace(FULL_VS, BLUR_FS); down.emplace(FULL_VS, DOWN_FS); up.emplace(FULL_VS, UP_FS); last.emplace(FULL_VS, FINAL_FS);
    glGenVertexArrays(1, &empty); glGenBuffers(1, &ibuf); glGenBuffers(3, pbo); for (GLuint b : pbo) { glBindBuffer(GL_PIXEL_PACK_BUFFER, b); glBufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)w * h * 4, nullptr, GL_STREAM_READ); } glBindBuffer(GL_PIXEL_PACK_BUFFER, 0); white = image(1, 1, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, "\xff\xff\xff\xff");
    ms = target(W, H, GL_RGBA16F, true, true); pic = target(W, H, GL_RGBA16F, true); mir = target(W / 2, H / 2, GL_RGBA16F, true); int s = w > 700 ? 4096 : 2048; sN = target(s, s, 0, true, false, true); sF = target(s, s, 0, true, false, true); aoA = target(W / 2, H / 2, GL_R8, false); aoB = target(W / 2, H / 2, GL_R8, false); out = target(W, H, GL_RGBA8, false); for (int k = 0, a = W / 2, b = H / 2; k < 7 && a > 3; k++, a /= 2, b /= 2) glow.push_back(target(a, b, GL_R11F_G11F_B10F, false));
  }
  void draw(World& w) {
    N water; if (w.pool) { Pool& q = *w.pool; Mat m = uniqueMat(q.deep, {.pattern = Pat::None, .bump = 0.55 * q.ripple, .sheen = "#6a7ca8"}); water = mesh(planeGeo(1, 1), m, {(q.lo.x + q.hi.x) / 2, q.y, (q.lo.y + q.hi.y) / 2}, euler(-PI / 2, 0, 0)); water->scl = {q.hi.x - q.lo.x, q.hi.y - q.lo.y, 1}; water->cast = false; w.root->kids.push_back(water); }
    gather(w); if (water) w.root->kids.pop_back();
    mirrorY.reset(); for (auto& d : draws) if (!d.m->s.sheen.empty() && d.n) { mirrorY = d.inst[7]; break; }
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL); glDisable(GL_BLEND); mat4 a = shadow(sN, w.nearShadow, w.sunDir), b = shadow(sF, w.farShadow, w.sunDir);
    double ty = std::tan(w.cam.fov * PI / 360), tx = ty * W / H; mat4 P; P.m[0] = 1 / tx; P.m[5] = 1 / ty; P.m[10] = -(FAR + NEAR) / (FAR - NEAR); P.m[11] = -1; P.m[14] = -2 * FAR * NEAR / (FAR - NEAR); P.m[15] = 0; mat4 V = viewOf(w.cam.pos, w.cam.rot);
    if (mirrorY && w.cam.pos.y > *mirrorY) { double y = *mirrorY; mat4 R; R.m[5] = -1; R.m[13] = 2 * y; into(mir); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); vec3 e = w.cam.pos; e.y = 2 * y - e.y; scene(w, P * V * R, e, y - 0.02, a, b, true); } else mirrorY.reset();
    into(ms); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); scene(w, P * V, w.cam.pos, {}, a, b, false);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, ms.fb); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, pic.fb); glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glBindVertexArray(empty); full(*ao, aoA, {{"depth", pic.depth}}); ao->v4("proj", NEAR, FAR, tx, ty); tri(); full(*blur, aoB, {{"a", aoA.tex}}); tri();
    const Look& L = w.look; for (size_t k = 0; k < glow.size(); k++) { full(*down, glow[k], {{"a", k ? glow[k - 1].tex : pic.tex}}); down->f("cut", k ? 0 : L.bloomAt); tri(); }
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); for (size_t k = glow.size() - 1; k-- > 0;) { full(*up, glow[k], {{"a", glow[k + 1].tex}}); up->f("k", 0.85); tri(); } glDisable(GL_BLEND);
    full(*last, out, {{"img", pic.tex}, {"depth", pic.depth}, {"ao", aoB.tex}, {"glow", glow[0].tex}}); Cine c = w.cine.value_or(Cine{.wide = 1, .blur = 0.35, .grade = 0.2, .focus = 2.6}); last->v4("proj", NEAR, FAR, tx, ty); last->v4("tone", L.expo, L.sat, L.vig, L.bloom * 0.42); last->v4("more", L.lift, c.grade + L.grade, L.veil * (1 + 0.5 * c.air), 0); last->v4("lens", c.focus, c.blur, 0.85, c.wide); last->v3("fogCol", lin(L.fogCol)); last->f("time", std::fmod(w.time, 7.0)); tri();
  }
  /** Asks for the picture just drawn; it comes back two calls later, so the card never waits. */
  bool read(std::vector<uint8_t>& px, bool more) {
    int k = queued % 3; if (more) { glBindFramebuffer(GL_READ_FRAMEBUFFER, out.fb); glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[k]); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); inflight++; queued++; }
    bool give = more ? inflight == 3 : inflight > 0; if (give) { int o = (queued - inflight) % 3; glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[o]); if (void* q = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)px.size(), GL_MAP_READ_BIT)) { std::copy((uint8_t*)q, (uint8_t*)q + px.size(), px.begin()); glUnmapBuffer(GL_PIXEL_PACK_BUFFER); } inflight--; } glBindBuffer(GL_PIXEL_PACK_BUFFER, 0); return give;
  }
  int inflight = 0;
};

/** list | frames W H FPS shot [from to] | stills W H shot second [shot second ...]     Pictures go to standard output as raw RGBA. */
int run(const Film& film, int argc, char** argv) {
  try {
    std::map<std::string, double> len; for (auto& s : film) len[s.id] = s.len; if (const wchar_t* p = _wgetenv(L"RK_TIMING")) { std::ifstream f{std::filesystem::path(p)}; std::string id; double v; while (f >> id >> v) if (len.count(id)) len[id] = v; }
    std::string cmd = argc > 1 ? argv[1] : "list"; if (cmd == "list") { for (auto& s : film) std::cout << s.id << ' ' << len[s.id] << '\n'; return 0; }
    if (argc < 6) throw std::runtime_error("list | frames W H FPS shot | stills W H shot second ..."); int W = std::atoi(argv[2]), H = std::atoi(argv[3]); _setmode(_fileno(stdout), _O_BINARY); auto find = [&](const std::string& id) -> const Shot& { for (auto& s : film) if (s.id == id) return s; throw std::runtime_error("there is no shot \"" + id + "\""); };
    Renderer r(W, H); std::vector<uint8_t> px((size_t)W * H * 4); auto send = [&](bool more) { while (r.read(px, more)) { if (std::fwrite(px.data(), 1, px.size(), stdout) != px.size()) throw std::runtime_error("nobody takes the pictures"); if (more) break; } };
    if (cmd == "frames") { double fps = std::atof(argv[4]); const Shot& s = find(argv[5]); auto w = s.make(); int n = std::max(1, (int)std::lround(len[s.id] * fps)), a = argc > 7 ? std::atoi(argv[6]) : 0, b = argc > 7 ? std::min(n, std::atoi(argv[7])) : n; for (int k = a; k < b; k++) { w->to(k / fps); r.draw(*w); send(true); } send(false); }
    else if (cmd == "stills") { std::string id; std::shared_ptr<World> w; for (int k = 4; k + 1 < argc; k += 2) { if (id != argv[k]) { id = argv[k]; w = find(id).make(); } w->to(std::atof(argv[k + 1])); r.draw(*w); send(true); } send(false); }
    else throw std::runtime_error("unknown command " + cmd); std::fflush(stdout); std::_Exit(0);
  } catch (const std::exception& e) { std::cerr << "\nSTOP: " << e.what() << "\n"; return 1; }
}
}  // namespace rk
