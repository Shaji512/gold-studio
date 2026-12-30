# Gold Studio: guide for the AI

You make a finished cartoon Short from one file, `episode.json`: 1080x1920, 60 fps, voices, captions, sounds. You do not write C++, you do not draw. Every place, giant, camera and check is ready; you choose names from the lists below.
Answer in the language of the user. The film speaks the language the user asks for.

You need to be able to run commands on the user's computer (Windows 11). If you only have a chat window, say so and stop.

## Start

If this folder is not on the computer yet: `git clone https://github.com/Shaji512/gold-studio`, then work inside it.

```
python start.py
```

- `READY`: go on.
- It says your Python is too old: write `py -3` instead of `python` from now on.
- `NOT READY`: it prints what to do. Programs: ask the user, then `python start.py --all`.
- Nothing else is needed. The engine that draws the pictures is in `engine/` and builds itself the first time.

## The loop

| Step | Command | Go on when |
|---|---|---|
| 1 | `python tools/ep.py new <slug>` | a small working film lies in `episodes/<slug>` |
| 2 | write `episodes/<slug>/episode.json` | the story passes the 6 story questions |
| 3 | `python tools/ep.py voice <slug>` | it printed the second of every word |
| 4 | `python tools/ep.py draft <slug>` | `DRAFT OK` (score 80 or more, and `BEAUTY OK`) |
| 5 | open the picture sheet it printed | the 6 picture questions are all yes |
| 6 | `python tools/ep.py finish <slug>` | `PROOF OK`, and you opened every `proof_*.jpg` |

- Changed a word? Run `voice` again. Changed only shots? Run `draft` again; unchanged shots are kept.
- `WRONG` and `FIX` lines name the mistake and the cure. Do that, nothing else. Same line three times: replace the shot.
- `draft` takes about a minute, `finish` 2 to 10 minutes for 45 seconds of film, slower on an old computer. Run them without a short timeout. Cut off? Run the same command again, finished shots are kept.
- The lists below are complete. Do not read the code in `tools`, `include` or the engine, it costs time and changes nothing.
- Before you write, read `examples/big-cat/episode.json`: a whole film, 15 shots, made this way.

## 6 story questions, before you write

1. Is the first picture absurd, and does something hit within 1.6 seconds?
2. Is there one object or one wish that everything turns around?
3. Does it get worse three times, each time bigger and in another place?
4. Can the joke be seen with the sound off?
5. Is the ending a surprise that the beginning already explained?
6. Is it new? New plot, new places, one object built only for this story. Do not retell the examples.

Shape that works: absurd picture (shot 1), who wants what (2-3), three tries that fail bigger each time (4-11), a quiet shot, the twist (12-13), the biggest picture of the film with a line that answers the first line (14-15).

30 to 50 seconds = 350 to 750 letters, 10 to 16 lines, 12 to 17 shots. Short sentences: 4 to 8 words.

## episode.json

### Words

```json
"voices": {"N": {"voice": "en-US-ChristopherNeural", "pitch": "+0Hz", "color": "#FFFFFF"}},
"lines": [{"id": "n2", "who": "N", "text": "The ad said |{big}slightly large.", "gap": 0.95, "punch": true}]
```

| Mark | Meaning |
|---|---|
| `\|` | ends one caption. At most 20 letters each, spaces count |
| `{big}` | names the second at which the next word is spoken. Use it as `n2.big` in shots and sounds |
| `gap` | silence after the line in seconds, usually 0.35 to 0.45 |
| `"punch": true` | a punchline. Needs `gap` 0.65 to 1.10 and a sound at its `.end`. Every third line is one |

Write numbers as words. No brackets, no symbols. Line ids: `n1`, `n2`, `m1`.
Voices are free Microsoft voices: `python tools/ep.py voices en-US` lists them (`th-TH`, `ja-JP`, `es-MX` ...). Own voice: section "Voices and sounds".

**A moment** is written `n2` (start of the line), `n2.big` (a marked word), `n2.end` (end of the line), or with an offset `n2.end + 0.2`. Never type seconds.

### Shots

```json
{"id": "s02_big", "from": "n2", "place": "city golden 1",
 "cast": [{"who": "max", "face": "happy", "pose": "hipsHands", "reacts": [{"on": "n2.big", "face": "shock", "pose": "armsUp"}]}],
 "events": [{"do": "giantCat", "on": "n2.big"}],
 "camera": "flyHero", "air": ["petals"], "hits": [{"do": "shake", "on": "n2.big"}]}
```

A shot runs from its `from` to the next shot's `from`. Inside a shot use only moments of lines that are spoken in it. Good length: 1.5 to 4 seconds.
The recipe: calm before the word, everything on the word (event + reaction + shake), then hold.

| Field | Values |
|---|---|
| `place` | `"<place> <light> <number>"`. The number changes the layout: 0, 1, 2, 3 ... |
| place | `river sea peaks temple palace treasure reef village city sky lava forest moon market fair ruins floating` |
| light | `morning noon golden dusk night storm` |
| `camera` | `flyReveal` first shot of a new place, 2 s or longer · `flyHero` low, for boasting · `flyOrbit` walks around · `flyPast` something happens behind · `flyFace` for a spoken line or a reaction · `flyAway` last shot. Never the same twice in a row. Giants bring their own camera |
| `flip` | `true` mirrors the camera |
| `air` | `petals embers fireflies lanterns birdsFly` |
| `hits` | `shake`, `punchIn`, `speedLines`, each with `on` |
| `sign` | id of a board from `"signs"` |
| `bright` | 1.4 lighter, 0.7 darker. Only when `draft` asks for it |
| `look` | `cinema`: film look, soft background and glowing lamps |

At least 5 places and 3 lights in a film. `storm` at most twice.

### Cast (one or two figures)

| Field | Values |
|---|---|
| `who` | `gus` old man, moustache, bow tie · `ivy` bob, red dress · `leo` curls, striped shirt · `max` red hair, round glasses · `ken` black spikes, blue hoodie · `ton` purple cap, yellow hoodie · `som` bun, apron · `mali` girl, pigtails, pink dress · `fah` long blue hair · `yai` grandmother, glasses, apron · `delta` black curls, green jacket · `boss` suit, black moustache · `rock` bald, black beard, red suit · `dr` old, glasses, white coat · `kong` grey beard, green jacket |
| `face` | `cheerful content happy grin laugh smug wink relieved` · `nervous nervousPeak panic shock surprised terror wince` · `sad tired dazed asleep deadpan` · `angry mean stern suspicious notice glance` · strong ones for the punchline: `mindBlown rageMax crying uglyCry evilLaugh starStruck loveStruck moneyHungry knockedOut dizzySpiral villainPlot puppyEyes deadInside godAwakened` |
| `pose` | upright: `stand relaxed armsUp handOnHip hipsHands holdPhone point pockets shrug slump strut think wave wobbly crossed facepalm victory flex beg laughHard typingFury hug` · thrown over, only for a blow or a jump: `brace duck flyBack stepIn sitFloor tuck star levitate` |
| `reacts` | list of `{"on", "face", "pose"}`. Leave out `pose` to keep the hands as they are |
| `says` | line id: the mouth moves. With `mood`: `calm worried angry shout happy` |
| `at` | `left`, `center`, `right`. Two figures: first left, second right |
| `holds`, `wears` | a prop |
| `trembles` | a moment |

### Events (`do`, `on`)

| What | Names |
|---|---|
| Giants, one kind per film | `giantCat` `giantAngryCat` `giantRobot` (optional `"size"`: 0.6 to 1.7) `dragon` |
| Visitors | `ghost` `ufo` `fateHand` (a finger from the sky) `dragonPass` (behind, in the sky) |
| With a prop, `"prop": "name"` | `popUp` it jumps up and turns · `drop` falls from the sky on the word · `throw` · `smash` with a hammer |
| Boxes | `openGift` `openChest` |
| Sky and light | `lightning` `fireworks` `beam` `sparkle` |
| Bits | `burst` `confetti` `coinRain` `fightCloud` `splash` (only river, sea, reef, floating) |

Pictures: `docs/people.jpg`, `docs/faces.jpg`, `docs/poses.jpg`, `docs/places.jpg`, `docs/events.jpg`. All names: `docs/names.md`.

### Props: build one thing of your story

Ready: `durian mortar moneyBag crown mallet egg gem`. Your own, from 3 to 12 simple shapes, in metres, standing on y = 0, about 0.4 to 1.1 high:

```json
"props": {"anchor": [
  {"shape": "bar", "from": [0, 0.1, 0], "to": [0, 1.0, 0], "thick": 0.09, "color": "#5f7488"},
  {"shape": "bar", "from": [-0.3, 0.35, 0], "to": [0.3, 0.35, 0], "thick": 0.08, "color": "#5f7488"},
  {"shape": "ball", "size": [0.13, 0.13, 0.07], "at": [0, 1.08, 0], "color": "#ffd43b"}]}
```

`ball` (`size` = radius x, y, z) · `box` (`size` = width, height, depth) · `cylinder` and `cone` (`size` = radius, height) · `bar` (`from`, `to`, `thick`). All take `color` and `glow` (0 to 1). `at` is the middle. Few strong colours; make the part that says what it is too big.

### Signs, sounds, music

```json
"signs": {"ad": {"big": "CAT", "small": "slightly large", "bg": "#14181F", "edge": "#FFD43B", "bigColor": "#FFD43B", "smallColor": "#FFFFFF"}},
"sfx": [{"at": "n2.end", "sound": "scare", "len": 0.9}, {"at": "n2.big", "sound": "boom", "len": 0.9, "gain": 0.4}],
"music": [{"from": "s01_box", "track": "01"}, {"from": "s10_ghost", "track": "02"}]
```

Without signs: `"signs": {}`. A sound that plays while somebody speaks gets `"gain": 0.4`.
Sounds: `alarm blip boing bonk boom cash coin coins correct crash crickets ding drum_roll ghost glass heartbeat knock_one knock_three magic pop record_stop rimshot riser sad_trombone scare siren slide_down slide_up splash swish tada thunder typing whoosh wrong`
Music: `01` sneaky · `02` dark · `03` chase · `04` warm

## 6 picture questions

1. Is every face whole and inside the picture?
2. Does the picture alone tell what happens?
3. Do the frames before and after the word look clearly different?
4. Is the thing the story is about big enough to recognise?
5. Can the signs be read?
6. Does every shot look different from the one before?

A "no" is repaired before `finish`. If you cannot open pictures, go on, and tell the user plainly that nobody has looked at them.

## Voices and sounds

- **The user's own voice:** one recording per line, named after the line: `episodes/<slug>/my-voice/n1.wav` (or mp3, m4a, ogg). `voice` takes it instead of the computer voice. One long recording of many lines: `tools/import_voice.py`.
- **Better sounds or music:** the supplied ones are synthetic and plain. The user drops files into `assets/sounds` or `assets/music`; the file name is the sound name. Places to look: Pixabay, Freesound (filter: CC0), Mixkit. If you can search the web, find fitting ones and give the user the links and the licence of each; download only when the user agrees. No sounds ripped from videos.

## Rules

- Never print an API key. Never publish for the user.
- `PROOF OK` is measured, not seen. Do not call a film done on numbers alone.
- Report: link to `episodes/<slug>/out/<name>_final.mp4`, the story in two lines, the length, score, beauty and proof results, and what was not checked. You cannot hear: ask the user to listen before publishing.
- Want to model whole sets or characters' movements in C++? `docs/cpp.md`. Everybody else stays with the JSON.
