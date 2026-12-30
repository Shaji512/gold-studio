"""lint.py - the names and field orders the engine accepts, and the mistakes it would only find while compiling."""
import re

KEY_FIELDS_ORDER = [
    "t", "dur", "ease", "settle", "face", "pose",
    "eyes", "eyeL", "eyeR", "brows", "mouth",
    "gaze", "browL", "browR",
    "yaw", "pitch", "tilt", "lean", "sweat", "shake", "glasses",
    "handL", "handR", "gripL", "gripR",
    "talk", "at", "walk",
    "squeeze", "wind", "pop", "dart", "blink",
    "shades", "shadesInHand", "glint", "pressL", "pressR", "push", "slam"
]
VALID_PEOPLE = {"gus", "ivy", "leo", "max", "delta", "som", "ken", "mali", "boss", "dr", "ton", "fah", "kong", "rock", "yai"}
VALID_FACES = {
    "angry", "asleep", "cheerful", "content", "dazed", "deadpan", "drive", "glance",
    "grin", "happy", "laugh", "mean", "nervous", "nervousPeak", "notice", "panic",
    "relieved", "sad", "shock", "smug", "spot", "stern", "surprised", "surprisedL",
    "suspicious", "talk", "terror", "tired", "wince", "wink",
    "scheming", "mindBlown", "deadInside", "rageMax", "smugMax", "crying", "hyped", "facepalmFace", "berserk", "zen",
    "starStruck", "loveStruck", "knockedOut", "dizzySpiral", "moneyHungry", "blushShy", "gloomDepressed", "veinFury", "uglyCry", "evilLaugh", "shockJawDrop", "pokerFace", "sideEye", "sarcastic", "puppyEyes", "coffeeZombie", "brainFreeze", "smugGrin", "villainPlot", "panicSweat", "chefKiss", "godAwakened"
}
VALID_POSES = {
    "armsUp", "brace", "cling", "duck", "flyBack", "handOnHip", "hipsHands", "holdPhone",
    "hug", "hugLow", "pockets", "point", "relaxed", "seesIt", "shrug", "sitFloor",
    "slideSit", "slump", "stand", "star", "stepIn", "strut", "think", "tuck", "wave", "wobbly",
    "drive", "driveFront", "driveFrontTense", "driveL", "driveLReach", "driveLTen",
    "driveR", "driveROne", "slammed",
    "crossed", "facepalm", "victory", "typingFury", "headbang", "laughHard", "levitate", "beg", "flex", "mindBlownPose"
}
VALID_LOOKS = {
    "avenueDay", "cityDay", "cityNoon", "country", "dawn", "day", "dusk", "firelight",
    "golden", "mine", "night", "office", "roomNight", "ship", "storm", "street", "taxiDay"
}
VALID_EASES = {"inOut", "linear", "out", "in", "snap", "soft", "smoother", "back"}


def lint_cpp_text(code: str) -> tuple[list[str], list[str]]:
    errors = []
    warnings = []

    if ".captions" in code:
        errors.append("Do NOT set f.captions in C++! C++ Font::Impl lacks Thai OpenType GPOS vowel/tone stacking. Leave f.captions empty: ep.py sound burns the captions in.")

    # Check face, pose, look, Actor person literals
    for m in re.finditer(r'\.face\s*=\s*"([^"]+)"', code):
        val = m.group(1)
        if val not in VALID_FACES:
            line_no = code[: m.start()].count("\n") + 1
            errors.append(f"Line {line_no}: invalid .face = \"{val}\". Valid faces: {', '.join(sorted(VALID_FACES))}")

    for m in re.finditer(r'\.pose\s*=\s*"([^"]+)"', code):
        val = m.group(1)
        if val not in VALID_POSES:
            line_no = code[: m.start()].count("\n") + 1
            errors.append(f"Line {line_no}: invalid .pose = \"{val}\". Valid poses: {', '.join(sorted(VALID_POSES))}")

    for m in re.finditer(r'World\(\s*"([^"]+)"\s*\)', code):
        val = m.group(1)
        if val not in VALID_LOOKS:
            line_no = code[: m.start()].count("\n") + 1
            errors.append(f"Line {line_no}: invalid World(\"{val}\"). Valid looks: {', '.join(sorted(VALID_LOOKS))}")

    for m in re.finditer(r'make_shared<Actor>\(\s*"([^"]+)"', code):
        val = m.group(1)
        if val not in VALID_PEOPLE:
            line_no = code[: m.start()].count("\n") + 1
            errors.append(f"Line {line_no}: invalid Actor(\"{val}\"). Valid people: {', '.join(sorted(VALID_PEOPLE))}")

    for m in re.finditer(r'\.ease\s*=\s*"([^"]+)"', code):
        val = m.group(1)
        if val not in VALID_EASES:
            line_no = code[: m.start()].count("\n") + 1
            errors.append(f"Line {line_no}: invalid .ease = \"{val}\". Valid eases: {', '.join(sorted(VALID_EASES))}")

    # Check C++20 designated initializer order inside every ->key({ ... }) or .key({ ... })
    for m in re.finditer(r'(?:->|\.)key\(\s*\{([^{}]*(?:\{[^{}]*\}[^{}]*)*)\}\s*\)', code):
        body = m.group(1)
        line_no = code[: m.start()].count("\n") + 1
        # Strip inner {...} vectors like vec3{1, 2, 3} so we only inspect top-level .field =
        stripped = re.sub(r"\{[^{}]*\}", "{}", body)
        fields = re.findall(r"\.([A-Za-z_][A-Za-z0-9_]*)\s*=", stripped)
        indices = []
        for f in fields:
            if f not in KEY_FIELDS_ORDER:
                errors.append(f"Line {line_no}: unknown Key field '.{f}'. Valid Key fields in order: {', '.join(KEY_FIELDS_ORDER)}")
            else:
                indices.append((KEY_FIELDS_ORDER.index(f), f))
        if indices != sorted(indices, key=lambda x: x[0]):
            correct = [f".{f}" for _, f in sorted(indices, key=lambda x: x[0])]
            actual = [f".{f}" for _, f in indices]
            errors.append(
                f"Line {line_no}: C++20 Key field order mismatch! Found [{', '.join(actual)}] -> MUST be ordered [{', '.join(correct)}]"
            )

    if "face.cast" not in code and "makeGoldOffice" not in code:
        warnings.append("No face.cast lift detected. In indoor/shaded shots set w->look.face.cast = \"#f0e6d8\" (or use makeGoldOffice) so faces never look grey.")

    return errors, warnings
