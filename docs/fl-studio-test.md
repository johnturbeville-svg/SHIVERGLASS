# Testing Shiverglass in FL Studio

Version 0.1.0, plain controls. The final look comes later.

## 1. Download

1. Open the repository on GitHub and click **Actions**.
2. Click the newest green **build** run for the branch you were told to test.
3. Scroll to **Artifacts** and download **Shiverglass-windows-vst3** (a zip).
4. Unzip it. Inside is a folder called `Shiverglass.vst3` (it is a folder, not a single file).

## 2. Install

1. Copy the whole `Shiverglass.vst3` folder into `C:\Program Files\Common Files\VST3\`.
   Windows will ask for administrator permission; allow it.
2. If an older Shiverglass is already there, close FL Studio first and replace it.

## 3. Let FL Studio find it

1. FL Studio: **Options → Manage plugins**.
2. Click **Find more plugins** (or **Find installed plugins**).
3. Shiverglass should appear under the manufacturer **VR.FX**. Star it so it shows in the plugin list.

## 4. Things to check

Put Shiverglass on a mixer insert and play a guitar, vocal or synth sample through it.

| # | Check | What you should see or hear |
|---|-------|-----------------------------|
| 1 | Open the plugin window | A dark panel with 15 knobs and buttons, Freeze top right, and a strip along the bottom. Nothing cut off. |
| 2 | Default sound | Reverse echoes an octave up that build into a shimmer, half wet. |
| 3 | Move every control | Each one changes the sound, with no clicks or crackles while turning. |
| 4 | Automation | Right-click a knob → **Create automation clip**. The clip moves the knob when played. |
| 5 | Sync | Set Splice Sync to 1/4. At 90 BPM the echoes are slower than at 140 BPM. |
| 6 | Freeze | Turn Freeze on while playing, then stop the sample: the sound keeps going. Turn it off: it fades away. |
| 7 | Bypass | Bypass and un-bypass the insert while playing. No loud click or pop. |
| 8 | CPU | FL's CPU meter goes up only a little (a few percent). |
| 9 | Mono | Try it on a mono sample too. Sound comes out both sides. |
| 10 | Save and reopen | Change several knobs, save the project, close and reopen it. Every knob is where you left it. |

**Known gap (item 10):** if Freeze was on when you saved, it comes back on but holding
nothing (silent wet sound). Turn Freeze off and on again. This gets fixed with the presets work.

## 5. Reporting a problem

Send me:

- what you did (which knob, which setting, playing or stopped),
- what you heard or saw, and what you expected,
- a screenshot of any FL Studio error box,
- if it is a sound problem, a short render (File → Export → WAV) if you can.

Results go in `docs/listening-notes.md` under "Plugin — FL Studio".
