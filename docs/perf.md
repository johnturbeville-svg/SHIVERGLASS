# Engine performance

`sg_bench <spliceMs>`: 60 s of stereo noise at 48 kHz, 256-sample blocks, all features on
(two voices, feedback 0.6, Smear, Swirl, Stutter, Bloom, Duck, Gate, Delay, Vintage). Release build, GCC 13,
measured in the Linux cloud container (CPU model unknown; a desktop PC is usually faster).

| Splice | % of one core |
|---|---|
| 10 ms | 2.9% |
| 250 ms | 2.3% |

Target from the spec: under ~3%. Before optimisation, 10 ms splices cost 93% (slice alignment search).
