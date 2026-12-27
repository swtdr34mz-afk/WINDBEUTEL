# HANDOFF - WINDBEUTEL (free reeds, all calculated, no samples)

**State 28.12.2026:** test version 5 for Windows out for judgement (PR 1, `test` + `hold`): waltz as in test version 1 again, AGE instead of TAPE. Not released.
**Next:** the MOVEMENT of the bellows, which is not good enough yet for the owner (it melts between 41 pictures; suspect that this is what looks wrong). Verdict on AGE. Before release: skill `swtdr34mz-plugin-pruefer`, website card, manual, Discord text for the postman. Release only when the owner says so.

**Decided**
- Bandoneon only. Accordion and bass were in test version 1 and sounded bad, perhaps plugins of their own one day (their numbers: `dsp/reeds.h` in commit 756318e). INIT = accepted listening example 1, do not change its sound (`tools/render.cpp` renders it).
- Panel "Paris" (draft 2) accepted; draft 1 (close-up of the mechanism) was too tame. One must see the wood and its age.
- KEY chosen: both hands in one scale, white keys = the scale, middle C = root, as on the flutes (`dsp/scales.h`, with the chords of every scale).
- LEFT HAND that plays along by itself is a wish of the owner: for people who play with one hand. LEGATO follows the melody, WALTZ / TANGO / POLKA keep time.
- One listening example at a time, never send the reference recordings back, never put them or the photographs here.

**Code**
- `dsp/reeds.h`: `Reeds` (tables), `Bellows` (common air, turning round, AGE with its own dice `rust`, 32 keys; `lev` and `leads=false` for the accompaniment).
- `dsp/left.h`: `LeftHand`: key (Krumhansl, prefers white keys at first), `choose()` (how the melody fits the chord + what the chord usually does + where it came from), `legato()`, `rhythm()` with the patterns. In a song whose bar fits it follows the bars, else the first tone is the one. Song standing still: the song's tempo, steady. Do NOT let it follow the player's tempo: tried in test versions 2 and 3, it staggered and spoiled the waltz. Test version 1: tango and polka could not keep up (reeds took 150 ms for tones of 120 ms, chords only every two beats, tango with a 3-3-2 every second bar). WALTZ and LEGATO were liked as they were in test version 1: every stroke must stay the same (`tools/wb_test.cpp` guards the time).
- `src/PluginProcessor.cpp`: `accompany()`, `chord()` = SPLIT. `src/PluginEditor.cpp`: Scene (41 places of the bellows, melting), Slot (key, scale), Word, Control.
- `src/Keys.h` and `res/gui/` are made by `tools/design/assets.py`, do not edit.

**Test:** `cmake -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release -DWB_TOOLS=ON -DWB_FORMATS=VST3 -DSWTD_STANDARD=ON`, targets `wb_test` (`xvfb-run -a wb_test shots`, with `shots x y` only the pictures), `StandardTest` (with a fresh HOME), `paint_bench`. `wb_test OUT.wav play SOUND FILE` plays a list of notes.

**Pictures:** edit `tools/design/`, put the shares into `now.txt` (`f 0..40` bellows, `k 0..7` knobs, `b 0/1` board), push a branch `art/...`: the workflow `art` renders them (about 15 min; only the board: `b 0`, `b 1`, then `assets.py FOLDER . p`). Collect the artifacts in one folder, then `python3 tools/design/assets.py FOLDER .` (3 min; `pip install bpy opencv-python-headless shapely OpenEXR`). Layout: `place.py`. The panel is 1500 x 1012.
