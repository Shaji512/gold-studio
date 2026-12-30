"""build.py - turns the shots written in episode.json into the C++ scene. An AI that writes the JSON never has to touch C++.
Used by `ep.py check` whenever the shots in episode.json have a "place". Every name is checked here and a mistake names its fix."""
import re

PLACES = "river sea peaks temple palace treasure reef village city sky lava forest moon market fair ruins floating".split()
LIGHTS = "morning noon golden dusk night storm".split()
CAMERAS = "flyReveal flyHero flyOrbit flyPast flyFace flyAway".split()
MOODS = "calm worried angry shout happy".split()
SPOT = {"left": -0.45, "center": 0.0, "right": 0.45}
KIT = {"durian": "durian({s})", "mortar": "somtamMortar({s})", "moneyBag": "moneyBag({s})", "crown": "crown({s})", "mallet": "mallet({s})", "egg": "egg({s})", "gem": "ball({{0.16, 0.20, 0.16}}, {{0, 0.2, 0}}, surf(\"#3fd0ff\", {{.emit = 0.5, .local = true}}))"}
SIZE = {"durian": 0.8, "mortar": 1.0, "moneyBag": 0.6, "crown": 0.8, "mallet": 0.8, "egg": 2.0}
WET = "river sea reef floating".split()
# name -> (C++ line, does it stand to the right of the actor?, does it need a prop?)   T = the moment, P = the prop
EVENTS = {
    "splash": ("splash(*w, {0.5, -0.5, -6}, T, 1.4);", 0, 0),
    "burst": ("burst(*w, {0.9, 1.2, -3.5}, T, 1);", 0, 0),
    "coinRain": ("coinRain(*w, ME, T, len);", 0, 0),
    "confetti": ("confetti(*w, {0, 0.6, -0.8}, T);", 0, 0),
    "beam": ("beam(*w, ME, T);", 0, 0),
    "lightning": ("lightning(*w, {1.2, 0, -7}, T);", 0, 0),
    "fireworks": ("fireworks(*w, T);", 0, 0),
    "dragon": ("serpentRise(*w, {0.7, -0.5, -7}, T, 5.5);", 0, 0),
    "dragonPass": ("serpentPass(*w, {0, 5, -14}, 4);", 0, 0),
    "ghost": ("ghost(*w, {0.85, 0, -1.5}, T, 2.3);", 1, 0),
    "ufo": ("ufo(*w, {0, 3.6, -0.6}, T, 0.8);", 0, 0),
    "fateHand": ("fateHand(*w, {X, 1.85, -0.25}, T, 0.7);", 0, 0),
    "giantCat": ("giantCat(*w, {1.6, -0.2, -8}, T, H, \"#ff9a3c\");", 0, 0),
    "giantAngryCat": ("giantCat(*w, {1.6, -0.2, -8}, T, H, \"#8a8fa8\", true);", 0, 0),
    "giantRobot": ("giantRobot(*w, {-1.4, 0, -9}, T, H, \"#e8433f\", T + 0.9);", 0, 0),
    "openGift": ("openBox(*w, {0.55, 0, 0.1}, T, \"gift\");", 1, 0),
    "openChest": ("openBox(*w, {0.55, 0, 0.1}, T, \"chest\");", 1, 0),
    "fightCloud": ("fightCloud(*w, {0, 0, 0}, T);", 0, 0),
    "sparkle": ("sparkle(*w, {0.55, 1.0, 0.1}, T);", 1, 0),
    "popUp": ("popUp(*w, P, {0.55, 0.8, 0}, T);", 1, 1),
    "drop": ("dropIn(*w, P, {0.55, 0, 0}, T);", 1, 1),
    "throw": ("throwArc(*w, P, {0.1, 0.9, 0.1}, {2.5, 0, -8}, T, 0.9, 2.2);", 0, 1),
    "smash": ("{ N st = pedestal(); st->pos = {0.55, 0, -0.1}; w->add(st); N d = P; Node* dn = live(*w, d).get(); dn->pos = {0.55, 0.72, -0.1}; swingHit(*w, a0, mallet(0.8), T); shatter(*w, dn, {0.55, 1.05, -0.1}, T, \"C\"); }", 1, 1),
}
GIANT = {"giantCat": ("{1.6, 0, -8}", 7), "giantAngryCat": ("{1.6, 0, -8}", 7), "giantRobot": ("{-1.4, 0, -9}", 8)}
AIR = {k: f"{k}(*w);" for k in "petals embers fireflies lanterns birdsFly".split()}
HITS = {"shake": "camShake(*w, T, 0.05);", "punchIn": "punchIn(*w, T);", "speedLines": "speedLines(*w, T);"}
SHAPES = "ball box bar cone cylinder".split()


def num(v):
    return f"{float(v):.4g}"


def vec(v):
    return "{" + ", ".join(num(x) for x in v) + "}"


def ready(E):
    return any("place" in s for s in E.get("shots", []))


def scene(E, name, faces, poses, people):
    """-> C++ text, list of mistakes"""
    bad, mine, out = [], E.get("props", {}), []

    def pick(value, known, what, where):
        if value not in known:
            bad.append(f'{where}: "{value}" is not a {what}. Choose one of: {" ".join(sorted(known))}')
            return sorted(known)[0]
        return value

    def moment(s, where):
        m = re.fullmatch(r"\s*(start|[a-z][a-z0-9]*(?:\.[a-z][a-z0-9_]*)?)\s*(?:([+-])\s*([\d.]+))?\s*", str(s))
        if not m:
            bad.append(f'{where}: "{s}" is not a moment. Write a line id (n2), its end (n2.end), a marker (n2.hit) or start, and + 0.3 if you need')
            return "0.1"
        base = "0.1" if m[1] == "start" else m[1].replace(".", "_")
        return base + (f" {m[2]} {num(m[3])}" if m[3] else "")

    def prop(p, where):
        if p in mine:
            return f"{p}Prop()"
        k = pick(p, KIT.keys() | mine.keys(), "prop", where)
        return KIT[k].format(s=num(SIZE.get(k, 1))) if k in KIT else f"{k}Prop()"

    props = []
    for k, parts in mine.items():
        where = f'props "{k}"'
        if not re.fullmatch(r"[a-z][A-Za-z0-9]*", k) or k in KIT:
            bad.append(f"{where}: use a new name of English letters and digits")
            continue
        body = ["  N g = group();"]
        for p in parts:
            try:
                shape = pick(p.get("shape"), SHAPES, "shape", where)
                c = p.get("color", "#ffd23f")
                if not re.fullmatch(r"#[0-9a-fA-F]{6}", c):
                    bad.append(f'{where}: color "{c}" must look like #ff8800')
                    c = "#ffd23f"
                m = f'surf("{c}", {{.emit = {num(p.get("glow", 0))}, .local = true}})'
                at = vec(p.get("at", [0, 0, 0]))
                if shape == "bar":
                    body.append(f"  g->add(bar({vec(p['from'])}, {vec(p['to'])}, {num(p.get('thick', 0.06))}, {m}, true));")
                elif shape == "ball":
                    body.append(f"  g->add(ball({vec(p['size'])}, {at}, {m}));")
                elif shape == "box":
                    body.append(f"  g->add(box({vec(p['size'])}, {at}, {m}, {{.r = {num(min(p['size']) * 0.15)}}}));")
                else:
                    r, h = p["size"][:2]
                    geo = f"coneGeo({num(r)}, {num(h)}, 24)" if shape == "cone" else f"cylinderGeo({num(r)}, {num(r)}, {num(h)}, 28)"
                    body.append(f"  g->add(mesh({geo}, {m}, {at}));")
            except (KeyError, TypeError, ValueError, IndexError) as e:
                bad.append(f'{where}: a part is not complete ({e}). ball and box: size [x, y, z], at [x, y, z]. cone and cylinder: size [radius, height], at. bar: from, to, thick')
        props.append(f"N {k}Prop() {{\n" + "\n".join(body) + "\n  return g;\n}")

    known = "id from place cast events air camera flip hits look sign bright".split()
    for i, s in enumerate(E["shots"]):
        sid = s.get("id", "?")
        where = f"shot {sid}"
        for k in s:
            if k not in known:
                bad.append(f'{where}: there is no field "{k}". Fields: {" ".join(known)}')
        w = str(s.get("place", "")).split()
        if len(w) not in (2, 3) or (len(w) == 3 and not w[2].isdigit()):
            bad.append(f'{where}: "place" is written "<place> <light> <number>", for example "sea noon 0"')
            w = ["sea", "noon", "0"]
        kind, light, seed = pick(w[0], PLACES, "place", where), pick(w[1], LIGHTS, "light", where), w[2] if len(w) == 3 else "0"
        ev = s.get("events", [])
        giant = next((e.get("do") for e in ev if e.get("do") in GIANT), None)
        aside = any(EVENTS.get(e.get("do"), ("", 0, 0))[1] for e in ev)
        L = [f"  using namespace clk::{sid};", f'  auto w = epic("{kind}", "{light}", {seed});']
        cast = s.get("cast", [])
        if not cast:
            bad.append(f"{where}: put somebody into \"cast\"")
        if len(cast) > 2:
            bad.append(f"{where}: at most two figures, a phone screen is narrow")
            cast = cast[:2]
        xs = []
        for j, c in enumerate(cast):
            for k in c:
                if k not in "who at face pose turn reacts says mood holds wears trembles".split():
                    bad.append(f'{where}, cast: there is no field "{k}". Fields: who at face pose turn reacts says mood holds wears trembles')
            spot = c.get("at") or ("left" if len(cast) == 2 and j == 0 else "right" if len(cast) == 2 else "center")
            x = SPOT[pick(spot, SPOT, "spot", where)]
            if len(cast) == 1 and giant:
                x = 0.12 if giant == "giantRobot" else -0.12     # flyGiant looks past the actor at the giant: further out the actor is cut off
            elif len(cast) == 1 and aside:
                x = -0.4            # the prop or the ghost needs the right side
            xs.append(x)
            a = f"a{j}"
            L.append(f'  auto {a} = cast(*w, "{pick(c.get("who"), people, "figure", where)}", {{{num(x)}, 0, -0.2}});')
            turn = c.get("turn", 0.25 if x < -0.2 else -0.25 if x > 0.2 else 0.1)
            L.append(f'  start({a}, "{pick(c.get("face", "content"), faces, "face", where)}", "{pick(c.get("pose", "relaxed"), poses, "pose", where)}", {num(turn)});')
            if c.get("says"):
                for line in c["says"] if isinstance(c["says"], list) else [c["says"]]:
                    L.append(f'  say({a}, {moment(line, where)}, {moment(line + ".end", where)}, "{pick(c.get("mood", "calm"), MOODS, "mood", where)}");')
            for r in c.get("reacts", []):
                t = moment(r.get("on"), where)
                pose = r.get("pose", "")
                L.append(f'  react({a}, {t}, "{pick(r.get("face"), faces, "face", where)}", "{pick(pose, poses, "pose", where) if pose else ""}", {num(r.get("pop", 1.0))});')
            if c.get("trembles"):
                L.append(f"  tremble({a}, {moment(c['trembles'], where)});")
            if c.get("holds"):
                L.append(f"  holdIt(*w, {a}, {prop(c['holds'], where)});")
            if c.get("wears"):
                L.append(f"  wear(*w, {a}, {prop(c['wears'], where)}, {{0, 0.20, 0}});")
            L.append(f"  {a}->live(*w);")
        big = None
        for e in ev:
            for k in e:
                if k not in ("do", "on", "prop", "size"):
                    bad.append(f'{where}, events: there is no field "{k}". Fields: do on prop size')
            do = pick(e.get("do"), EVENTS, "event", where)
            if do == "splash" and kind not in WET:
                bad.append(f"{where}: splash needs water. Use it in: {' '.join(WET)}")
            text, _, needs = EVENTS[do]
            t = moment(e.get("on", "start"), where)
            if needs and not e.get("prop"):
                bad.append(f'{where}: "{do}" needs a "prop": one of {" ".join(sorted(KIT))} or one of your own from "props"')
                continue
            colour = next((q.get("color", "#ffd23f") for q in mine.get(e.get("prop"), [])), "#b7bd2f")
            text = re.sub(r"\bT\b", lambda _: t, text)
            if do in GIANT:
                try:
                    high = num(GIANT[do][1] * min(1.7, max(0.6, float(e.get("size", 1)))))
                except (TypeError, ValueError):
                    bad.append(f'{where}: "size" of a giant is a number from 0.6 to 1.7')
                    high = "7"
                text = re.sub(r"\bH\b", high, text)
                big = (GIANT[do][0], high, t)
            text = re.sub(r"\bX\b", lambda _: num(xs[0]) if xs else "0", text)
            if needs:
                text = re.sub(r"\bP\b", lambda _: prop(e["prop"], where), text).replace('"C"', f'"{colour}"')
            L.append("  " + text)
        for k in s.get("air", []):
            L.append("  " + AIR[pick(k, AIR, "air effect", where)])
        cam = s.get("camera")
        if s.get("sign"):
            pick(s["sign"], E.get("signs", {}).keys() or {"(write it into signs first)"}, "sign", where)
            L.append(f'  board(*w, "{s["sign"]}", {{{num(0.1 if cam == "flyFace" else 0.3)}, 2.42, -1.6}}, 1.2);')
        if s.get("look"):
            pick(s["look"], ["cinema"], "look", where)
            L.append("  cinema(*w);")
        if "bright" in s:
            try:
                L.append(f"  w->look.expo *= {min(2.0, max(0.4, float(s['bright']))):.4g};")
            except (TypeError, ValueError):
                bad.append(f'{where}: "bright" is a number, for example 1.35 for lighter or 0.7 for darker')
        flip = -1 if s.get("flip") else 1
        mid = "{0.1, 0, 0.7}" if aside else f"{{{num(sum(xs) / max(1, len(xs)))}, 0, -0.2}}"     # further back, so that the thing beside the actor is in the picture
        if big:
            spot, high, t = big
            L.append(f"  flyGiant(*w, ME, {spot}, {t}, len, {high});")
        elif cam == "flyAway":
            L.append(f"  flyAway(*w, {mid}, len * 0.35, len, {flip});")
        else:
            cam = pick(cam or ["flyReveal", "flyPast", "flyFace", "flyHero", "flyOrbit"][i % 5], CAMERAS, "camera", where)
            face = f"{{{num(xs[0] if xs else 0)}, 0, -0.2}}" if cam == "flyFace" and len(xs) == 1 and not aside else mid
            L.append(f"  {cam}(*w, {face}, len, {flip});")
        for h in s.get("hits", []):
            if not isinstance(h, dict) or "do" not in h or "on" not in h:
                bad.append(f'{where}: a hit is written {{"do": "shake", "on": "n2.hit"}}')
                continue
            do = pick(h["do"], HITS, "hit", where)
            do = "shake" if do == "punchIn" and (aside or big) else do     # a zoom would push the second thing out of the picture
            L.append("  " + re.sub(r"\bT\b", lambda _: moment(h["on"], where), HITS[do]))
        out.append(f"WorldP {sid}Shot() {{\n" + "\n".join(L) + "\n  return w;\n}")
    text = ("// Written by ep.py from episode.json. Change the JSON, not this file.\n// To go on in C++ by hand: take \"place\" out of every shot in episode.json, then this file is yours.\n"
            "#include \"gold_god.h\"\n#include \"clock.h\"\nusing namespace rk; using namespace gk; using namespace gw;\nnamespace {\nconstexpr vec3 ME{0, 0, -0.2};\n"
            + "\n".join(props + out) + f"\n}}  // namespace\n\nRK_SCENE({name}) {{\n  return joinShots({{\n" + "\n".join(f'    {{"{s.get("id")}", 3, {s.get("id")}Shot}},' for s in E["shots"]) + "\n  });\n}\n")
    return text, bad
