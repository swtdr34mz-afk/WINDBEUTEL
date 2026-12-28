# HANDOFF - WINDBEUTEL (free reeds, all calculated, no samples)

**State 28.12.2026:** freed for release 1.0 by the owner. PR 1 merges by itself, the release follows, then the postman merges the website card and the manual (website PR "WINDBEUTEL", `after-release`).
**Next:** the MOVEMENT of the bellows, first update after 1.0. It is not good enough yet for the owner (it melts between 41 pictures; suspect: half-way places show double, soft folds, compare `scene.still`). Verdict on the fixed rounds and AGE WORN / RUIN still open. New look: new `play.png` for the card (`wb_test shots x y`) and the manual's pictures.

**Decided**
- Bandoneon only. Accordion and bass were in test version 1 and sounded bad, perhaps plugins of their own one day (their numbers: `dsp/reeds.h` in commit 756318e). INIT = accepted listening example 1, do not change its sound (`tools/render.cpp` renders it).
- Panel "Paris" (draft 2) accepted; draft 1 (close-up of the mechanism) was too tame. One must see the wood and its age.
- KEY chosen: both hands in one scale, white keys = the scale, middle C = root, as on the flutes (`dsp/scales.h`).
- LEFT HAND that plays along by itself is a wish of the owner: for people who play with one hand. Standard progressions with a cadence, in the tempo of the DAW, in the chosen scale.
- One listening example at a time, never send the reference recordings back, never put them or the photographs here.

**Code**
- `dsp/reeds.h`: `Reeds` (tables), `Bellows` (common air, turning round, AGE with its own dice `rust`, 32 keys; `lev` and `leads=false` for the accompaniment).
- `dsp/left.h`: `LeftHand`: plays eight-bar rounds from `dsp/scales.h` (`MINORS`, `MAJORS`, `OTHERS`: per style three rounds, by scale step), one chord a bar (polka two bars), LEGATO holds them. The melody must NOT choose the chords: tried until test version 5, a new chord for every tone sounded unnatural. It only drops a chord tone that lies a half tone beside a held melody tone (`rubs`). After two beats of silence one last chord at home (`finish`). Song standing still: the song's tempo, steady, first tone = the one. Do NOT follow the player's tempo either (test versions 2 and 3, it staggered). Tango = plain marcato, every bar the same; short tones speak at once (`leads=false` in `noteOn`).
- `src/PluginProcessor.cpp`: `accompany()`, `chord()` = SPLIT. `src/PluginEditor.cpp`: Scene (41 places of the bellows, melting), Slot (key, scale), Word, Control.
- `src/Keys.h` and `res/gui/` are made by `tools/design/assets.py`, do not edit.

**Test:** `cmake -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release -DWB_TOOLS=ON -DWB_FORMATS=VST3 -DSWTD_STANDARD=ON`, targets `wb_test` (`xvfb-run -a wb_test shots`, with `shots x y` only the pictures), `StandardTest` (with a fresh HOME), `paint_bench`. `wb_test OUT.wav play SOUND FILE` plays a list of notes.

**Pictures:** edit `tools/design/`, put the shares into `now.txt` (`f 0..40` bellows, `k 0..7` knobs, `b 0/1` board), push a branch `art/...`: the workflow `art` renders them (about 15 min; only the board: `b 0`, `b 1`, then `assets.py FOLDER . p`). Collect the artifacts in one folder, then `python3 tools/design/assets.py FOLDER .` (3 min; `pip install bpy opencv-python-headless shapely OpenEXR`). Layout: `place.py`. The panel is 1500 x 1012.
