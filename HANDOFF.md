# HANDOFF - WINDBEUTEL (free reeds, all computed, no samples)

**State 27.12.2026:** no plugin yet. Listening example 1 (bandoneon) answered with "ok cool". First draft of the panel is out for judgement (`docs/draft1-*.jpg`).
**Next:** verdict on the draft, then the moving picture (bellows, buttons, levers), then the plugin; accordion and bass accordion in the engine.

**Decided:** one plugin, three instruments to switch: bandoneon, accordion, bass accordion. Sound goal: dark, melancholic, deep without mud, nothing shrill. One example at a time, single and bound notes, never send the reference recordings back. GUI: close-up of a moving bellows.

**Code**
- `dsp/reeds.h`: `Reeds` (tables per key, 4 pressures, 2 bellows directions; SK/SV = the tongue, BF/BV = the wooden box, both measured), `Bellows` (common air: pressure, load, turning round, air noise, button knocks), `Register` (which tongues a key opens).
- `dsp/room.h`, `dsp/wind.h`: the room, from HEILANDZACK / SAUNA.
- `tools/render.cpp`: the listening example. `tools/scan.cpp`: loudness and speaking time of every key.
- Build: `g++ -std=c++17 -O3 -march=native -ffast-math tools/render.cpp -o render && ./render out.f32` (48 kHz stereo float).

**Panel (draft 1)**
- Close-up of an open bandoneon at night: lid off, 35 buttons of horn and pearl, beech levers, pallets; the hole of a sounding key glows. Bellows open and close (`OPEN`). Board of mahogany, knobs = the instrument's button, large; value = small lit holes.
- Meant to move: key down = button sinks, lever tilts, hole lights; pressure and air = bellows. Accordion and bass accordion need pictures of their own (not drawn yet).
- `tools/design/`: `kit.py` materials and meshes, `scene.py OUT % SPP OPEN GLOW [crop]` (KEYS='[..]' = keys held; 100 %, 90 samples: 5 min on two cores), `front.py OUT % SPP`, `place.py` all positions, `compose.py SCENE FRONT OUT` the panel in use. Needs `pip install bpy opencv-python-headless`. The owner's photos were only looked at, never put them here.

**Measured on the recordings:** two tongues an octave apart, upper one about 5 dB louder, 0-8 cents apart; box strongest at 400-520 Hz, dip at 1.1 kHz; bellows turns: 15-20 dB down for about a quarter second.

**Not in the repo:** the three reference recordings (scale, played piece, deep piece). Ask for them again if needed.
**Before the first PR:** workflows (build, automerge, auto-release) on `main` first, template HEILANDZACK; release note with [major].
