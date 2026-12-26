# Porter

**[Paczka do instalacji na MPC](release/Porter_1.1.0_MPC.zip)** · **[Paczka DAW (Windows, Linux)](release/Porter_1.1.0_DAW.zip)** · **[Instrukcja obsługi (PL)](INSTRUKCJA.md)** · MIT

Bass speaker cabinet for the Akai MPC (insert effect), with a tweeter, a DI mix and a sustain control. By Ml Dean.

![screen](screen.png)

| Control | What it does |
|---|---|
| Cab | 1x15, 4x10, 8x10, 1x18 |
| Mic Edge | microphone position: 0 = center (bright), 10 = edge (dark) |
| Distance | 0 = close to the grille (more bass) |
| Sustain | lifts the decaying part of a note; 0 = off |
| Tweeter | adds highs above the cabinet's range |
| DI Mix | blends in the signal from ahead of the cabinet, top cut at 2.5 kHz |
| Low Cut / High Cut | trim the lows and highs |
| Level | output level |
| Blend | parallel mix: 0 = untouched input, 100 = cabinet only (default) |

The cabinets are synthesized (chains of biquad filters tuned by hand). No impulse responses are used, and they are not
copies of any real cabinet. Put it after a distortion or a preamp, for example [Perry](https://github.com/kwiatekmonix/Perry-MPC).

Tried on a first generation MPC Live: it works, about 2-3% of one core.
Build with the [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk): put this folder in its `plugins/` as `Porter`, then run `tools/build.py plugins/Porter`.
