# HANDOFF - WINDBEUTEL (free reeds, all calculated, no samples)

**State 30.12.2026:** 1.2 is out. Branch `mine` (test version 9, labels `test` + `hold`): the player holds the chords himself and the left hand plays them (MINE), the melody gives way to the chord (FOLLOW), HOLD, LOW (right hand an octave down; the owner wanted it instead of HIGH). Waits for the owner's verdict.
**Next:** after his word labels off, `mac` on; website: manual (`tools/manuals/content.py`, picture) as a draft PR with `after-release` and `<!-- wait: WINDBEUTEL >1.2 -->`, the card's picture comes by itself. Open: verdict on the rounds and on AGE WORN / RUIN.

**Decided**
- Bandoneon only. Accordion and bass were in test version 1 and sounded bad, perhaps plugins of their own one day (their numbers: `dsp/reeds.h` in commit 756318e). INIT = accepted listening example 1, do not change its sound (`tools/render.cpp` renders it).
- Panel "Paris" (draft 2) accepted; draft 1 (close-up of the mechanism) was too tame. One must see the wood and its age.
- KEY chosen: both hands in one scale, white keys = the scale, middle C = root, as on the flutes (`dsp/scales.h`).
- MINE: technique of LAPIDAR (`dsp/follow.h`: `Grip` = the held chord, `Follow` = the melody's scale). With MINE the white keys keep their own names (both hands must mean the same tones), in the rounds middle C stays the root. A project without FOLLOW in its state gets it switched off.
- LEFT HAND that plays along by itself is a wish of the owner: for people who play with one hand. Standard progressions with a cadence, in the tempo of the DAW, in the chosen scale.
- One listening example at a time, never send the reference recordings back, never put them or the photographs here.

**Code**
- `dsp/reeds.h`: `Reeds` (tables), `Bellows` (common air, turning round, AGE with its own dice `rust`, 32 keys; `lev` and `leads=false` for the accompaniment).
- `dsp/left.h`: `LeftHand`: plays eight-bar rounds from `dsp/scales.h` (`MINORS`, `MAJORS`, `OTHERS`: per style three rounds, by scale step), one chord a bar (polka two bars), LEGATO holds them. The melody must NOT choose the chords: tried until test version 5, a new chord for every tone sounded unnatural. It only drops a chord tone that lies a half tone beside a held melody tone (`rubs`). After two beats of silence one last chord at home (`finish`). Song standing still: the song's tempo, steady, first tone = the one. Do NOT follow the player's tempo either (test versions 2 and 3, it staggered). Tango = plain marcato, every bar the same; short tones speak at once (`leads=false` in `noteOn`).
- `src/PluginProcessor.cpp`: `accompany()`, `chord()` = SPLIT, `toneOf()` = what a key of the right hand is, `goAlong()` = held tones follow a new chord, `modes()` = MINE switched. `src/PluginEditor.cpp`: Scene (room, instrument, what stands before it: one canvas), Slot (key, scale), Word, Control.
- **Movement:** `src/Fold.h`: `stand()` = how the instrument stands (the same measures and camera as `tools/design/scene.py`: change both), `Player` = ONE calm glide: heavy smoothing, both sides and all folds alike. Folds one after the other, hands on their own, a jerk per tone were test version 7: "like a caterpillar", do not bring them back. `src/Warp.h` bends the two nearest of 21 rendered places to the present posture and mixes only then: never blend unbent pictures (soft, double). In the scene the print lies on the folds through the attribute `rest`.
- `src/Keys.h` and `res/gui/` are made by `tools/design/assets.py`, do not edit.

**Test:** `cmake -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release -DWB_TOOLS=ON -DWB_FORMATS=VST3 -DSWTD_STANDARD=ON`, targets `wb_test` (`xvfb-run -a wb_test shots`, with `shots x y` only the pictures), `StandardTest` (with a fresh HOME), `paint_bench`. `wb_test OUT.wav play SOUND FILE` plays a list of notes, `wb_test DIR film SOUND FILE` films it (one row of pixels of every picture side by side shows each jerk). `paint_bench` on Windows: push a branch `paint/...`.

**Pictures:** edit `tools/design/`, put the shares into `now.txt` (`f 0..20` instrument, `r 0..5` room and foreground, `k 0..7` knobs, `b 0/1` board), push a branch `art/...`: the workflow `art` renders them (about 15 min; only the board: `b 0`, `b 1`, then `assets.py FOLDER . p`). Collect the artifacts in one folder, then `python3 tools/design/assets.py FOLDER .` (3 min; `pip install bpy opencv-python-headless shapely OpenEXR`). Layout: `place.py`. The panel is 1500 x 1012.
