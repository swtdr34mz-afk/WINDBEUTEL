# HANDOFF - WINDBEUTEL (free reeds, all computed, no samples)

**State 27.12.2026:** sound only, no plugin yet. Listening example 1 (bandoneon) is out for judgement.
**Next:** work in the verdict on example 1, then accordion (musette) and bass accordion, then GUI, then plugin.

**Decided:** one plugin, three instruments to switch: bandoneon, accordion, bass accordion. Sound goal: dark, melancholic, deep without mud, nothing shrill. One example at a time, single and bound notes, never send the reference recordings back. GUI: close-up of a moving bellows.

**Code**
- `dsp/reeds.h`: `Reeds` (tables per key, 4 pressures, 2 bellows directions; SK/SV = the tongue, BF/BV = the wooden box, both measured), `Bellows` (common air: pressure, load, turning round, air noise, button knocks), `Register` (which tongues a key opens).
- `dsp/room.h`, `dsp/wind.h`: the room, from HEILANDZACK / SAUNA.
- `tools/render.cpp`: the listening example. `tools/scan.cpp`: loudness and speaking time of every key.
- Build: `g++ -std=c++17 -O3 -march=native -ffast-math tools/render.cpp -o render && ./render out.f32` (48 kHz stereo float).

**Measured on the recordings:** two tongues an octave apart, upper one about 5 dB louder, 0-8 cents apart; box strongest at 400-520 Hz, dip at 1.1 kHz; bellows turns: 15-20 dB down for about a quarter second.

**Not in the repo:** the three reference recordings (scale, played piece, deep piece). Ask for them again if needed.
**Before the first PR:** workflows (build, automerge, auto-release) on `main` first, template HEILANDZACK; release note with [major].
