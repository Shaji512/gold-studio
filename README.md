# Gold Studio

**Give this link to your AI and it makes cartoon Shorts.** One JSON file in, one finished video out: 1080x1920, 60 fps, 3D places, voices, captions, sounds.

[![Slightly large: click to play the film](docs/big-cat.gif)](docs/big-cat.mp4)

[Watch it with sound](docs/big-cat.mp4). Its whole source is [one JSON file](examples/big-cat/episode.json). No C++, no drawing, no image or video AI. Rendered with the standard engine, so your copy gives the same pictures.

## Use it

Open an AI that can run commands on your computer (Claude Code, opencode, Codex, Cursor, Gemini CLI ...) and paste:

> Clone https://github.com/Shaji512/gold-studio, read AGENTS.md and follow it. Make a 40 second cartoon Short about **[your idea]**. Work until it says PROOF OK, look at the pictures, then give me the file.

The guide is written for middle-sized and small models: they only pick names from lists, and every mistake is reported together with its cure. A chat window that cannot run programs will not work.

## What you need

| | |
|---|---|
| **The engine: you have to get this yourself** | **Cartoon Shorts** by Caffeinated AI Studio, from its owner on Skool. It draws the pictures, and its licence does not allow anybody to pass it on, so it is not in here. Save `cartoon-shorts.zip` in your Downloads folder; `start.py` finds and unpacks it |
| Windows 11 | the only system this was tested on |
| Python 3.9 or newer | [python.org](https://www.python.org/downloads/), tick "Add to PATH" |
| FFmpeg and a C++ compiler | `python start.py --all` installs them with winget |

## By hand

```powershell
python start.py
```
```powershell
python tools/ep.py new my-first-film
```
```powershell
python tools/ep.py voice my-first-film
```
```powershell
python tools/ep.py draft my-first-film
```
```powershell
python tools/ep.py finish my-first-film
```

The film lies in `episodes/my-first-film/out`. Then change the words and shots in `episodes/my-first-film/episode.json`; every field is explained in [AGENTS.md](AGENTS.md).

`python tools/ep.py example big-cat` gives you the film above to take apart.

## 17 places, 6 lights

![All places, standard engine](docs/places.jpg)

Also ready: giants, ghosts, a UFO, things that fall, fly and break ([giants](docs/giants.jpg), [events](docs/events.jpg), [poses](docs/poses.jpg); these three pictures show figures of a richer engine, the standard one has four figures).

## Your own voice and sounds

- **Voice:** free computer voices in many languages are built in (`python tools/ep.py voices en-US`). They need the internet: the text goes to a Microsoft service. For your own voice put one recording per line into `episodes/<film>/my-voice/`, named after the line: `n1.wav`, `n2.mp3`.
- **Sounds and music:** 35 sounds and 4 tracks are included. They are synthetic, plain and free (CC0). Drop better ones into `assets/sounds` or `assets/music` and use the file name. Places to look: [Pixabay](https://pixabay.com/sound-effects/), [Freesound](https://freesound.org) (filter for CC0), [Mixkit](https://mixkit.co/free-sound-effects/). Check the licence of each before you publish.

## Good to know

- The score measures rhythm, light and movement. It does not know whether a joke is funny. Watch the film before you publish it.
- Stopped half way? Run the same command again, finished shots are kept.
- More control: [shots in C++](docs/cpp.md) · [all names](docs/names.md)

## Licence

MIT: use it, change it, sell what you make with it. Keep the `LICENSE` file. What is not ours is listed in [NOTICE.md](NOTICE.md).
