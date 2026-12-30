// shaders.h - what the graphics card does. Everything here is linear light until the last pass.
#pragma once
namespace rk::glsl {
inline const char* COMMON = R"(#version 410 core
uniform vec3 eye, sunDir, sunCol, ambCol, sideCol, bounceCol, skyA, skyB, skyC, fogCol;
uniform vec4 haze;            // strength, from, length, ground mist
uniform vec4 skyOpt;          // clouds, stars, moon, time
uniform vec2 cineOpt;         // rim, wrap
float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float hash3(vec3 p) { p = fract(p * vec3(127.1, 311.7, 74.7)); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { float s = 0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * noise(p); p = p * mat2(1.6, 1.2, -1.2, 1.6) + 3.1; a *= 0.5; } return s; }
vec3 skyFlat(vec3 d) { float y = d.y; vec3 c = mix(skyC, skyB, smoothstep(-0.02, 0.28, y)); c = mix(c, skyA, smoothstep(0.22, 0.85, y)); float s = max(dot(d, normalize(vec3(sunDir.x, max(0.12, sunDir.y * 0.4), -abs(sunDir.z)))), 0); return c + sunCol * 0.05 * pow(s, 6); }
vec3 skyFull(vec3 d) {
  vec3 c = skyFlat(d); float t = skyOpt.w;
  if (d.y > 0.0 && skyOpt.y > 0) { vec3 q = d * 90; vec3 g = floor(q); float h = hash3(g); if (h > 0.965) { vec3 o = g + 0.5 + 0.5 * (vec3(hash3(g + 7), hash3(g + 13), hash3(g + 29)) - 0.5); float r = length(q - o); c += vec3(0.9, 0.95, 1.1) * skyOpt.y * smoothstep(0.28, 0.02, r) * (0.55 + 0.45 * sin(2.4 * t + 60 * h * 50)) * (h - 0.955) * 42 * smoothstep(0.02, 0.3, d.y); } }
  if (d.y > 0.0 && skyOpt.y > 0) { float b = dot(d, normalize(vec3(0.62, 0.55, 0.42))); vec2 q = vec2(d.x - d.z * 0.6, d.y) * 3.2; float n = fbm(q + 2 * fbm(q * 1.7)), k = exp(-b * b * 9) * smoothstep(0.02, 0.35, d.y) * min(skyOpt.y, 1.5); c += (mix(vec3(0.16, 0.20, 0.55), vec3(0.62, 0.26, 0.62), smoothstep(0.35, 0.7, n)) * smoothstep(0.25, 0.75, n) * 0.62) * k; }   // milky way
  if (skyOpt.z > 0) { vec3 m = normalize(vec3(-0.30, 0.46, -1)); float a = acos(clamp(dot(d, m), -1, 1)); vec2 u = (d.xy - m.xy) * 14; float spots = smoothstep(0.42, 0.62, fbm(u * 1.4 + 4)); c = mix(c, vec3(1.0, 0.97, 0.88) * (0.95 - 0.30 * spots), smoothstep(0.074, 0.070, a) * skyOpt.z); c += vec3(0.35, 0.45, 0.9) * skyOpt.z * 0.40 * exp(-a * 7); }
  if (skyOpt.x > 0 && d.y > 0.01) {
    vec2 p = d.xz / (d.y + 0.30) * 1.7 + vec2(0.012 * t, 0); float big = fbm(p * 1.1 + 7), n = fbm(p * 2.4 + 2 * vec2(big)); float k = smoothstep(0.56 - 0.17 * min(skyOpt.x, 1.4), 0.76 - 0.15 * min(skyOpt.x, 1.4), 0.55 * big + 0.55 * n);
    float lit = clamp(0.55 + 2.2 * (n - fbm(p * 2.4 + 2 * vec2(big) + sunDir.xz * 0.16)), 0, 1); vec3 cc = mix(mix(skyB, skyC, 0.35) * 0.95, skyC * 0.65 + sunCol * 0.16 + 0.10 * skyB, lit); c = mix(c, cc, k * smoothstep(0.01, 0.20, d.y) * min(1.0, skyOpt.x * 1.2) * 0.92); }
  return c;
}
vec3 fogged(vec3 c, vec3 p) {
  vec3 v = p - eye; float d = length(v), f = haze.x * (1 - exp(-max(0, d - haze.y) / haze.z * 1.5)); f = max(f, haze.w * (1 - exp(-max(0, d - 2) * 0.05)) * exp(-max(0, p.y) * 0.55));
  float s = pow(max(dot(v / d, normalize(vec3(sunDir.x, 0.15, -abs(sunDir.z)))), 0), 5); return mix(c, fogCol * (1 + 0.10 * s) + sunCol * 0.03 * s, clamp(f, 0, 1));
}
)";
inline const char* WORLD_VS = R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; layout(location=3) in vec4 r0; layout(location=4) in vec4 r1; layout(location=5) in vec4 r2;
uniform mat4 VP; uniform float hull; uniform vec4 clipY;   // y, side, on
out vec3 P, N, O; out vec2 U; flat out float seed; out float gl_ClipDistance[1];
void main() {
  mat3 M = transpose(mat3(r0.xyz, r1.xyz, r2.xyz)); vec3 t = vec3(r0.w, r1.w, r2.w); P = M * aP + t; vec3 s2 = vec3(dot(M[0], M[0]), dot(M[1], M[1]), dot(M[2], M[2])); N = M * (aN / max(s2, vec3(1e-12))); N = N / max(length(N), 1e-9);
  O = aP * sqrt(s2); U = aU; seed = fract(dot(t, vec3(0.713, 0.317, 0.531)) * 3.7);
  if (hull > 0) P += N * hull * clamp(distance(P, eye) * 0.40, 0.75, 3.2);
  gl_Position = VP * vec4(P, 1); gl_ClipDistance[0] = clipY.z > 0 ? (P.y - clipY.x) * clipY.y : 1;
}
)";
inline const char* WORLD_FS = R"(
in vec3 P, N, O; in vec2 U; flat in float seed; out vec4 o;
uniform vec4 mCol, mEmit, mA, mB, mC, mSheen;   // rgb a | rgb pattern | w h rough metal | grime ink env bump | bumpScale toon unlit fog | rgb on
uniform vec3 faceCast, faceShade; uniform vec4 mirrorOpt;    // y, on, 1/w, 1/h
uniform sampler2D map, mirror; uniform int hasMap; uniform float hull;
uniform sampler2DShadow shN, shF; uniform mat4 mN, mF; uniform int nLamp; uniform vec4 lampP[24]; uniform vec3 lampC[24]; uniform int nWake; uniform vec4 wake[8]; uniform float wakeK[8];
float tap(sampler2DShadow s, vec3 q, float r) { vec2 px = r / vec2(textureSize(s, 0)); float a = hash(gl_FragCoord.xy) * 6.283, k = 0; mat2 R = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 D[8] = vec2[](vec2(0.1, 0.35), vec2(-0.55, 0.12), vec2(0.42, -0.5), vec2(0.78, 0.38), vec2(-0.3, -0.82), vec2(-0.75, 0.62), vec2(0.2, 0.95), vec2(-0.95, -0.35)); for (int i = 0; i < 8; i++) k += texture(s, vec3(q.xy + R * D[i] * px, q.z)); return k / 8; }
float shade(vec3 p, vec3 n) {
  float nl = clamp(dot(n, sunDir), 0, 1); vec3 q = (mN * vec4(p + n * (0.012 + 0.03 * (1 - nl)), 1)).xyz * 0.5 + 0.5; vec3 e = abs(q - 0.5); float in1 = smoothstep(0.5, 0.42, max(e.x, e.y)) * step(e.z, 0.5);
  float a = in1 > 0 ? tap(shN, q - vec3(0, 0, 0.0006), 2.6) : 1; if (in1 >= 1) return a;
  vec3 f = (mF * vec4(p + n * (0.05 + 0.18 * (1 - nl)), 1)).xyz * 0.5 + 0.5; e = abs(f - 0.5); float b = max(max(e.x, e.y), e.z) < 0.5 ? tap(shF, f - vec3(0, 0, 0.0008), 2.0) : 1; return mix(b, a, in1);
}
// ---- patterns: x = tint -1..1, y = joint 0..1, z = height
float joint(float d, float w, float fw) { return (1 - smoothstep(w, w + max(fw, 0.0001) * 1.5, d)) * clamp(w * 3 / max(fw, 0.0001), 0, 1); }
vec3 bricks(vec2 p, vec2 s, float gap, float shift) { vec2 q = p / s; float row = floor(q.y); q.x += shift * row; vec2 id = floor(q), f = fract(q); vec2 d = min(f, 1 - f) * s; vec2 fw = fwidth(p); float fade = clamp(1.4 - 1.6 * max(fw.x / s.x, fw.y / s.y), 0, 1); float j = max(joint(d.x, gap, fw.x), joint(d.y, gap, fw.y)) * fade; float edge = smoothstep(gap, gap * 4 + 0.004, min(d.x, d.y)); return vec3((hash(id + 3.7) * 2 - 1) * fade, j, edge * 0.5 * fade); }
vec3 pattern(int k, vec2 p, vec2 sz, float ink) {
  float fw = max(fwidth(p.x), fwidth(p.y)), fine = clamp(1 - fw * 14, 0, 1), mid = clamp(1 - fw * 3.5, 0, 1);
  if (k == 0) return vec3((fbm(p * 1.7) - 0.48) * 0.75 + (noise(p * 60) - 0.5) * 0.12 * fine, 0, 0);
  if (k == 2) return vec3((noise(p * 90) - 0.5) * 0.9 * fine + (fbm(p * 0.7) - 0.5) * 1.1, 0, noise(p * 70) * 0.10 * fine);
  if (k == 3) { vec3 b = bricks(p, sz.x > 0 ? sz : vec2(1.6, 0.8), 0.012, 0.0); b.x = b.x * 0.35 + (fbm(p * 2) - 0.5) * 0.7; return b; }
  if (k == 4) { vec3 b = bricks(p, sz.x > 0 ? sz : vec2(0.42, 0.15), 0.009, 0.5); b.x = b.x * 0.9 + (noise(p * 40) - 0.5) * 0.4 * fine; return b; }
  if (k == 5) { float n = fbm(p * 1.3); return vec3((n - 0.5) * 1.5 + (noise(p * 38) - 0.5) * 0.45 * fine, smoothstep(0.80, 0.9, noise(p * 9)) * 0.35 * mid, fbm(p * 5) * 0.5 * mid + noise(p * 40) * 0.12 * fine); }
  if (k == 6) { float n = fbm(p * 0.55), b = noise(p * vec2(34, 13)) * 0.6 + noise(p * vec2(70, 30) + 9) * 0.4; return vec3((n - 0.48) * 1.8 + (b - 0.5) * 0.85 * mid, 0, b * 0.45 * mid); }
  if (k == 7) { vec2 q = p * 13, i = floor(q), best = vec2(9); float id = 0; for (int x = -1; x < 2; x++) for (int y = -1; y < 2; y++) { vec2 g = i + vec2(x, y), c = g + 0.2 + 0.6 * vec2(hash(g), hash(g + 5)); float d = distance(q, c); if (d < best.x) { best = vec2(d, best.x); id = hash(g + 9); } else best.y = min(best.y, d); } float e = best.y - best.x; return vec3((id * 2 - 1) * 1.1 * mid, (1 - smoothstep(0.03, 0.16, e)) * mid, smoothstep(0.0, 0.5, e) * 0.5 * mid); }
  if (k == 8) return vec3((fbm(p * 1.1) - 0.5) * 0.9, smoothstep(0.76, 0.84, fbm(p * 5)) * 0.25, 0);
  if (k == 9) { vec3 b = bricks(p, sz.x > 0 ? sz : vec2(0.8, 0.8), 0.010, sz.x > 0 && sz.x != sz.y ? 0.5 : 0.0); b.x = b.x * 0.55 + (fbm(p * 3) - 0.5) * 0.7; return b; }
  if (k == 10) { vec2 s = sz.x > 0 || sz.y > 0 ? vec2(sz.x > 0 ? sz.x : 2.4, sz.y > 0 ? sz.y : 0.2) : vec2(2.4, 0.2); float row = floor(p.y / s.y); vec3 b = bricks(p + vec2(hash(vec2(row, 3)) * s.x, 0), s, 0.006, 0.0); float g = noise(vec2(p.x * 2.2 + 17 * hash(vec2(row, 1)), p.y * 34)) * 0.6 + noise(vec2(p.x * 6, p.y * 90)) * 0.4; b.x = b.x * 0.75 + (g - 0.5) * 1.1 * mid; b.z += g * 0.12 * mid; return b; }
  if (k == 11) { vec2 w = p + 0.35 * vec2(fbm(p * 0.8), fbm(p * 0.8 + 9)); float n = fbm(w * 0.9), l = 1 - abs(2 * fbm(w * 1.3 + 5) - 1); return vec3((n - 0.48) * 1.9 + (noise(p * 24) - 0.5) * 0.35 * fine, smoothstep(0.955, 0.995, l) * 0.55 * mid, n * 1.1 + (1 - l) * 0.6 + noise(p * 12) * 0.12 * mid); }
  if (k == 12) { vec2 s = sz.x > 0 ? sz : vec2(0.4, 0.22); vec2 q = p / s; float row = floor(q.y); q.x += 0.5 * row; vec2 f = fract(q); float fade = clamp(1.4 - 1.8 * max(fwidth(p.x) / s.x, fwidth(p.y) / s.y), 0, 1), cut = f.y - 0.20 * (1 - pow(abs(2 * f.x - 1), 2.0)) ; float lip = smoothstep(0.02, 0.16, f.y); return vec3((hash(vec2(floor(q.x), row)) * 2 - 1) * 0.6 * fade + (f.y - 0.5) * 0.4 * fade, (1 - lip) * 0.9 * fade, (0.4 * f.y + 0.2 * (1 - pow(abs(2 * f.x - 1), 3.0))) * fade); }
  if (k == 13) { float n = noise(p * 46), m = noise(p * 19 + 4); return vec3((fbm(p * 1.2) - 0.5) * 1.0 + (step(0.80, n) - step(0.83, m)) * 0.55 * fine, 0, n * 0.10 * fine); }
  return vec3(0);
}
vec3 waterNormal(vec2 p, float t, float s) { vec2 e = vec2(0.05, 0); float fw = max(fwidth(p.x), fwidth(p.y)), a1 = clamp(1.3 - fw * 2.2, 0, 1), a2 = clamp(1.2 - fw * 5, 0, 1), a3 = clamp(1.1 - fw * 12, 0, 1);
  #define W(q) (0.62 * noise((q) * vec2(0.55, 0.95) + vec2(0.22, 0.33) * t) + 0.30 * a1 * noise((q) * vec2(1.2, 2.1) - vec2(0.40, -0.31) * t) + 0.13 * a2 * noise((q) * vec2(2.9, 4.6) + vec2(0.7, 0.6) * t) + 0.05 * a3 * noise((q) * vec2(7, 10) + vec2(-1.1, 0.9) * t))
  float h = W(p); return normalize(vec3((h - W(p + e.xy)) * s, 0.05 * 5, (h - W(p + e.yx)) * s)); }
vec3 water(vec3 base, vec3 sheen, vec3 V, float rip) {
  float d = distance(P, eye), t = skyOpt.w; vec3 n = waterNormal(P.xz, t, 1.55 * rip); n = normalize(mix(n, vec3(0, 1, 0), clamp(d / 170, 0, 0.75)));
  for (int i = 0; i < nWake; i++) { vec2 q = P.xz - wake[i].xy, f = wake[i].zw; float back = -dot(q, f), side = abs(dot(q, vec2(-f.y, f.x))); if (back > -2.6 && back < 13) { float w = 0.55 + 0.34 * max(0, back), k = wakeK[i] * exp(-abs(side - w) * 2.6) * exp(-max(0, back) * 0.16); n.xz += 0.30 * k * sin(side * 9 - 3.5 * t) * vec2(-f.y, f.x); } }
  n = normalize(n); float fr = 0.04 + 0.96 * pow(1 - clamp(dot(n, V), 0, 1), 5); fr = clamp(fr * 1.1 + 0.05, 0, 0.9); vec3 R = reflect(-V, n); R.y = abs(R.y);
  vec3 ref = skyFlat(R); if (mirrorOpt.y > 0 && abs(P.y - mirrorOpt.x) < 0.15) { vec2 q = gl_FragCoord.xy * mirrorOpt.zw + n.xz * vec2(0.10, 0.22) * clamp(6 / d + 0.25, 0, 1); ref = texture(mirror, clamp(q, 0.002, 0.998)).rgb; }
  float sh = shade(P, vec3(0, 1, 0)); vec3 deep = base * (ambCol * 0.95 + sunCol * 0.36 * (0.4 + 0.6 * sh)); float crest = smoothstep(0.60, 0.95, fbm(P.xz * 1.1 + 0.2 * t)); deep = mix(deep, deep * 0.6 + sheen * (0.35 * ambCol + 0.10 * sunCol), 0.35 * crest);
  vec3 c = mix(deep, ref, fr); vec3 H = normalize(V + normalize(vec3(sunDir.x, max(0.1, sunDir.y * 0.45), -abs(sunDir.z)))); c += sunCol * pow(max(dot(n, H), 0), 260) * 1.6; 
  for (int i = 0; i < nLamp; i++) { vec3 L = lampP[i].xyz - P; float q = length(L); vec3 h = normalize(V + L / q); c += lampC[i] * pow(max(dot(n, h), 0), 90) * 0.8 / (1 + q * q * 0.12); }
  return c;
}
void main() {
  if (hull > 0) { vec3 c = mCol.rgb * mix(vec3(0.075), faceShade * 0.10, 0.5); o = vec4(fogged(c, P), 1); return; }
  vec3 V = normalize(eye - P), g = normalize(cross(dFdx(P), dFdy(P))); if (dot(g, V) < 0) g = -g; vec3 n = normalize(N); if (dot(n, g) < 0) n = -n;
  vec4 tx = hasMap > 0 ? texture(map, vec2(U.x, 1 - U.y)) : vec4(1); if (hasMap > 0) tx.rgb = pow(tx.rgb, vec3(2.2)); vec3 alb = mCol.rgb * tx.rgb; float a = mCol.a * tx.a;
  int pat = int(mEmit.w + 0.5); vec3 em = mEmit.rgb * tx.rgb;
  if (mC.z > 0.5) { vec3 c = alb + em; if (mC.z > 1.5) c *= smoothstep(0.0, 0.9, abs(dot(normalize(N), V))); if (mC.w > 0.5) c = fogged(c, P); o = vec4(c * a, a); return; }
  if (mSheen.w > 0.5) { o = vec4(fogged(water(alb, mSheen.rgb, V, mB.w > 0 ? mB.w * 1.5 : 1), P), 1); return; }
  float joints = 0;
  if (pat != 1) {
    vec3 an = abs(inverse(mat3(dFdx(P), dFdy(P), cross(dFdx(P), dFdy(P)))) [0]); vec3 on = normalize(cross(dFdx(O), dFdy(O))); an = abs(on); vec2 q = an.y > max(an.x, an.z) * 0.9 ? O.xz : an.x > an.z ? O.zy : O.xy; q += seed * vec2(3.1, 1.7) * (pat == 3 || pat == 4 || pat == 9 || pat == 10 || pat == 12 ? 0 : 1);
    vec3 k = pattern(pat, q * (mC.x == 0 ? 1 : mC.x), mA.xy, mB.y); float amp = pat == 0 ? 0.10 : pat == 10 ? 0.17 : pat == 11 || pat == 6 ? 0.20 : pat == 7 ? 0.20 : 0.14; alb *= 1 + amp * k.x; alb = mix(alb, alb * mix(vec3(1), vec3(0.42, 0.36, 0.44), 0.5 + mB.y), clamp(k.y, 0, 1)); joints = k.y;
    float bs = 0.030 * (pat == 11 ? 2.2 : pat == 12 ? 1.6 : 1) * (1 + 2 * mB.w); float h = (k.z - 0.4 * k.y) * bs; vec3 dx = dFdx(P), dy = dFdy(P), r1 = cross(dy, n), r2 = cross(n, dx); float det = dot(dx, r1); vec3 gr = sign(det) * (dFdx(h) * r1 + dFdy(h) * r2); n = normalize(mix(n, normalize(abs(det) * n - gr), clamp(1.2 - distance(P, eye) / 40, 0, 1)));
    em *= pat == 11 && mB.w > 0 ? 0.35 + 2.1 * smoothstep(0.42, 0.75, fbm(q * 0.6 + 2)) : 1;
  }
  if (mB.x > 0) alb *= 1 - mB.x * 0.45 * smoothstep(0.45, 0.75, fbm(O.xz * 0.8 + O.y * 0.6)) ;
  float ndl = dot(n, sunDir), sh = ndl > -0.25 ? shade(P, n) : 0, rough = clamp(mA.z, 0.05, 1), metal = mA.w, ndv = clamp(dot(n, V), 0, 1); vec3 c, H = normalize(V + sunDir);
  if (mC.y > 0) {   // a figure: clear light side, coloured dark side, readable in every place
    float lit = smoothstep(-0.10, 0.42, ndl) * mix(0.25, 1, sh), sl = max(max(sunCol.r, sunCol.g), max(sunCol.b, 0.001)); vec3 key = mix(vec3(1), sunCol / sl, 0.45), amb = ambCol / max(max(ambCol.r, ambCol.g), max(ambCol.b, 0.001)); vec3 dark = faceShade * mix(vec3(1), amb, 0.35) * 0.80, light = faceCast * key * (1.02 + 0.20 * clamp(ndl, 0, 1));
    c = alb * mix(dark, light, lit); c += alb * vec3(0.55, 0.16, 0.10) * mC.y * 0.30 * smoothstep(0.0, 0.5, lit) * smoothstep(1.0, 0.5, lit); c += alb * bounceCol * 0.30 * clamp(-n.y, 0, 1);
    float rim = pow(1 - ndv, 3.0) * (0.35 + 0.65 * clamp(n.y * 0.6 + 0.5, 0, 1)); c += (skyB * 0.45 + sunCol * 0.06) * rim * (0.35 + 0.65 * sh) * (alb * 0.7 + 0.3) * (0.7 + cineOpt.x * 0.6); float sp = pow(max(dot(n, H), 0), mix(160, 10, rough)) * (1 - rough); c += key * sp * 0.9 * sh;
    for (int i = 0; i < nLamp; i++) { vec3 L = lampP[i].xyz - P; float d = length(L), w = clamp(1 - pow(d / lampP[i].w, 4.0), 0, 1); c += alb * lampC[i] * 0.42 * w * w / (0.6 + d * d) * smoothstep(-0.15, 0.7, dot(n, L / d)); }
  } else {
    float wrap = 0.16 + 0.3 * cineOpt.y, lit = clamp((ndl + wrap) / (1 + wrap), 0, 1); vec3 sun = sunCol * lit * mix(sh, 1, 0.0); vec3 hemi = mix(bounceCol, ambCol, 0.5 + 0.5 * n.y); vec3 side = sideCol * pow(clamp(dot(n, normalize(vec3(-sunDir.x, 0.25, 0.55))), 0, 1), 1.5);
    vec3 dif = sun * 0.40 + hemi * 0.52 + side * 0.40; float f = pow(1 - ndv, 5); vec3 F = mix(vec3(0.04), alb, metal); float e = mix(400, 6, sqrt(rough)); vec3 spec = sunCol * pow(max(dot(n, H), 0), e) * (e + 8) / 60 * F * sh * 0.5;
    for (int i = 0; i < nLamp; i++) { vec3 L = lampP[i].xyz - P; float d = length(L), w = clamp(1 - pow(d / lampP[i].w, 4.0), 0, 1); vec3 l = L / d; vec3 q = lampC[i] * w * w / (0.35 + d * d); dif += q * clamp((dot(n, l) + 0.25) / 1.25, 0, 1) * 0.62; spec += q * F * pow(max(dot(n, normalize(V + l)), 0), e) * (e + 8) / 70; }
    vec3 R = reflect(-V, n); vec3 env = skyFlat(vec3(R.x, abs(R.y) * 0.8 + 0.05, R.z)); env = mix(env, ambCol * 0.6, rough); c = alb * dif * (1 - 0.6 * metal) + spec + env * mix(F, vec3(1), f * (1 - rough)) * (mB.z * 1.1 + metal * 1.5) ; c += alb * sunCol * 0.05 * pow(1 - ndv, 3) * (0.4 + cineOpt.x) * (0.3 + 0.7 * sh); c *= 1 - 0.3 * joints * mB.y;
  }
  c += em; if (mC.w > 0.5) c = fogged(c, P); o = vec4(c * a, a);
}
)";
inline const char* DEPTH_VS = R"(#version 410 core
layout(location=0) in vec3 aP; layout(location=3) in vec4 r0; layout(location=4) in vec4 r1; layout(location=5) in vec4 r2; uniform mat4 VP; void main() { vec4 p = vec4(aP, 1); gl_Position = VP * vec4(dot(r0, p), dot(r1, p), dot(r2, p), 1); gl_Position.z = max(gl_Position.z, -gl_Position.w); }
)";
inline const char* DEPTH_FS = "#version 410 core\nvoid main() {}\n";
inline const char* FULL_VS = "#version 410 core\nout vec2 q; void main() { q = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); gl_Position = vec4(q * 2 - 1, 1, 1); }\n";
inline const char* SKY_FS = "in vec2 q; out vec4 o; uniform mat4 invVP; void main() { vec4 a = invVP * vec4(q * 2 - 1, 1, 1); vec3 d = normalize(a.xyz / a.w - eye); vec3 c = d.y > -0.02 ? skyFull(d) : skyFlat(d); float f = haze.x * exp(-max(d.y, 0) * 9) * 0.75; o = vec4(mix(c, fogCol, f), 1); }\n";
inline const char* AO_FS = R"(#version 410 core
in vec2 q; out vec4 o; uniform sampler2D depth; uniform vec4 proj;   // near far tanx tany
float z(vec2 u) { float d = texture(depth, u).r; return proj.x * proj.y / (proj.y - d * (proj.y - proj.x)); }
vec3 at(vec2 u) { float d = z(u); return vec3((u * 2 - 1) * proj.zw * d, -d); }
void main() {
  vec3 p = at(q); if (-p.z > proj.y * 0.9) { o = vec4(1); return; } vec2 e = 1.0 / vec2(textureSize(depth, 0)); vec3 a = at(q + vec2(e.x, 0)) - p, b = p - at(q - vec2(e.x, 0)), c = at(q + vec2(0, e.y)) - p, d = p - at(q - vec2(0, e.y)); vec3 n = normalize(cross(abs(a.z) < abs(b.z) ? a : b, abs(c.z) < abs(d.z) ? c : d));
  float s = 0, r0 = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) * 6.283; float R = 0.42 + 0.02 * -p.z;
  for (int i = 0; i < 14; i++) { float r = sqrt((i + 0.5) / 14), t = r0 + i * 2.39996; vec2 u = q + vec2(cos(t), sin(t)) * r * R / (-p.z) / proj.zw * 0.5; vec3 v = at(u) - p; float l = length(v); s += clamp(dot(v / max(l, 1e-4), n) - 0.08, 0, 1) * smoothstep(1, 0, l / R); }
  o = vec4(clamp(1 - s / 14 * 2.7, 0, 1)); }
)";
inline const char* BLUR_FS = "#version 410 core\nin vec2 q; out vec4 o; uniform sampler2D a; void main() { vec2 e = 1.0 / vec2(textureSize(a, 0)); float s = 0; for (int x = -2; x < 2; x++) for (int y = -2; y < 2; y++) s += texture(a, q + (vec2(x, y) + 0.5) * e).r; o = vec4(s / 16); }\n";
inline const char* DOWN_FS = "#version 410 core\nin vec2 q; out vec4 o; uniform sampler2D a; uniform float cut; void main() { vec2 e = 1.0 / vec2(textureSize(a, 0)); vec3 s = texture(a, q).rgb * 4; for (int k = 0; k < 4; k++) s += texture(a, q + e * vec2(k < 2 ? -1 : 1, k % 2 == 0 ? -1 : 1)).rgb; s /= 8; if (cut > 0) { s = min(s, vec3(12)); float l = max(s.r, max(s.g, s.b)); s *= smoothstep(cut * 0.75, cut * 1.9, l); } o = vec4(s, 1); }\n";
inline const char* UP_FS = "#version 410 core\nin vec2 q; out vec4 o; uniform sampler2D a; uniform float k; void main() { vec2 e = 1.0 / vec2(textureSize(a, 0)); vec3 s = texture(a, q).rgb * 4; for (int i = 0; i < 4; i++) { s += texture(a, q + e * vec2(i < 2 ? -1 : 1, i % 2 == 0 ? -1 : 1)).rgb; vec2 d = i < 2 ? vec2(i * 2 - 1, 0) : vec2(0, i * 2 - 5); s += texture(a, q + e * d).rgb * 2; } o = vec4(s / 16 * k, 1); }\n";
inline const char* FINAL_FS = R"(#version 410 core
in vec2 q; out vec4 o; uniform sampler2D img, depth, ao, glow; uniform vec4 proj, tone, more, lens; uniform vec3 fogCol; uniform float time;   // tone: exposure saturation vignette bloom | more: lift grade veil fade | lens: focus blur ao wide
float z(vec2 u) { float d = texture(depth, u).r; return proj.x * proj.y / (proj.y - d * (proj.y - proj.x)); }
vec3 pic(vec2 u) { float d = z(u), k = mix(1, texture(ao, u).r, lens.z * exp(-d * 0.028)); vec3 c = texture(img, u).rgb; float l = dot(c, vec3(0.3, 0.6, 0.1)); return c * mix(vec3(1), pow(vec3(k), vec3(0.9, 1.05, 0.95)), 1 - smoothstep(1.0, 2.2, l)); }
void main() {
  vec2 u = vec2(q.x, 1 - q.y); float d = z(u); vec3 c = pic(u);
  if (lens.y > 0) { float coc = clamp(abs(1 / lens.x - 1 / d) * 2.0 - 0.10, 0, 1) * step(lens.x, d) * lens.y * 0.0060; if (coc > 0.0006) { vec3 s = c; float w = 1; float a = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) * 6.283; for (int i = 1; i < 30; i++) { float r = sqrt(i / 30.0), t = a + i * 2.39996; vec2 v = u + vec2(cos(t), sin(t) * 0.5625) * r * coc; float e = z(v), k = e > d - 0.6 ? 1 : 0.0; vec3 p = min(pic(v), vec3(6)); s += p * k; w += k; } c = s / w; } }
  vec3 g = texture(glow, u).rgb; c += g * tone.w * lens.w; c = mix(c, fogCol, more.z * 0.35);
  c *= tone.x * 1.42; c = c * (1 + c / 6.0) / (1 + c * 0.66); c = pow(max(c, 0), vec3(1 / 2.2)); float l = dot(c, vec3(0.27, 0.62, 0.11)); c = mix(vec3(l), c, tone.y); c = mix(c, c * c * (3 - 2 * clamp(c, 0, 1)), 0.36 + 0.25 * more.y); c = mix(c, c * mix(vec3(0.92, 0.98, 1.10), vec3(1.07, 1.01, 0.92), smoothstep(0.15, 0.8, l)), more.y * 0.6);
  vec2 v = (q - 0.5) * vec2(0.85, 1); c *= 1 - tone.z * smoothstep(0.22, 0.75, length(v)); c = c + more.x * (1 - c); c += (fract(sin(dot(gl_FragCoord.xy + time * 61, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255 * 1.6; o = vec4(c * (1 - more.w), 1); }
)";
}  // namespace rk::glsl
