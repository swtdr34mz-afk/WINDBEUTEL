# HANDOFF - WINDBEUTEL (free reeds, all calculated, no samples)

**State 27.12.2026:** first plugin complete, test version for Windows out for judgement (PR with `test` + `hold`). Not released.
**Next:** verdict on the test version (playing, left hand, moving panel). Then: own pictures for ACCORDION (piano keys) and BASS, all three show the bandoneon so far; perhaps clock hands in the song's tempo (offered, no answer). Before release: skill `swtdr34mz-plugin-pruefer`, website card, manual, Discord text for the postman. Release only when the owner says so.

**Decided**
- One plugin, three instruments. INIT = accepted listening example 1, do not change its sound (`tools/render.cpp` renders it).
- Panel "Paris" (draft 2) accepted; draft 1 (close-up of the mechanism) was too tame. One must see the wood and its age.
- LEFT HAND that plays along by itself is a wish of the owner: for people who play with one hand. LEGATO follows the melody, WALTZ / TANGO / POLKA keep time.
- One listening example at a time, never send the reference recordings back, never put them or the photographs here.

**Code**
- `dsp/reeds.h`: `Reeds` (tables), `Bellows` (common air, turning round, 32 keys; `lev` and `leads=false` for the accompaniment).
- `dsp/left.h`: `LeftHand`: key (Krumhansl, prefers white keys at first), `choose()` (how the melody fits the chord + what the chord usually does + where it came from), `legato()`, `rhythm()` with the patterns. In a song whose bar fits it follows the bars, else the first tone is the one.
- `src/PluginProcessor.cpp`: `accompany()`, `chord()` = SPLIT. `src/PluginEditor.cpp`: Scene (41 places of the bellows, melting), KeyBox, Word, Control.
- `src/Keys.h` and `res/gui/` are made by `tools/design/assets.py`, do not edit.

**Test:** `cmake -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release -DWB_TOOLS=ON -DWB_FORMATS=VST3 -DSWTD_STANDARD=ON`, targets `wb_test` (`xvfb-run -a wb_test shots`, with `shots x y` only the pictures), `StandardTest` (with a fresh HOME), `paint_bench`. `wb_test OUT.wav play SOUND FILE` plays a list of notes.

**Pictures:** edit `tools/design/`, put the shares into `now.txt` (`f 0..40` bellows, `k 0..7` knobs, `b 0/1` board), push a branch `art/...`: the workflow `art` renders them (about 15 min). Collect the artifacts in one folder, then `python3 tools/design/assets.py FOLDER .` (3 min; `pip install bpy opencv-python-headless shapely OpenEXR`). Layout: `place.py`. The panel is 1500 x 1012.
