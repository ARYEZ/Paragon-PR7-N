# Changelog

Each version's notes appear on its GitHub Release page. (PR7-N started from PR7-I 0.7.2: PR7-I's own history is in its
repository's changelog.)

## 0.2.0

PR7-I 0.9.0, the BASS page's ART STYLE and BACKGROUND, with pictures of PR7-N's own bass:

- **ART STYLE: a second look for the BASS page.** SETTINGS has a new ART STYLE section. **TRON** is the glowing
  bass on its red grid, exactly as before (the default). **COMIC** is the same bass painted like a poster:
  copper-orange metal binding, frets and hardware, two accent stripes across the body in the family's pink-to-orange
  gradient, all five strings drawn bold in their colours, a black ink outline, and the grid redrawn in comic ink with
  halftone dots and a hard drop shadow.
- **BACKGROUND: your own picture behind the bass.** CHOOSE PICTURE... takes any JPG or PNG and puts it behind the
  bass in either style. It's shown as it is, with its colours untouched, scaled to fill the window and cut at the
  edges that don't fit (a 16:9 picture, such as 3200 x 1800, fits exactly). PR7-N keeps its own copy, so the original
  can be moved or deleted. GRID switches back to the style's own grid; YOUR PICTURE switches to the picture again.
- The choices are saved on this computer, like FINISH, so every PR7-N you open uses them. They aren't part of a
  project or a preset.
- The frets and strings are in the same place in every look, so notes, the hand window and the capo line up whatever
  you choose. Nothing about the sound changed.

## 0.1.5

- **The header shows the PR7-N mark alone**, at the left where the word PARAGON was: PARAGON is off every family app's header (the owner's choice). The plug-in's name (how DAWs find it) and the pedal's badge are unchanged.

## 0.1.4

- **CHECK FOR UPDATES works when GitHub is asked too often.** GitHub answers its update address only 60 times an hour per internet connection, and every Paragon app and plug-in on the computer (and PR7-U, which asks for all of them at once) counts against the same 60, so the check stopped at "GitHub answered 403 (asked too often)". When GitHub's API says no, the newest release is now read from GitHub's web pages instead (its page, its files list, and every newer version's notes from its CHANGELOG.md), which that limit doesn't cover (`Updates.cpp`, the family's copy).

## 0.1.3

- **CHECK FOR UPDATES** (SETTINGS, in ABOUT), as the studio got in its 0.296-0.299 releases. It asks GitHub for
  PR7-N's releases and says UP TO DATE, or "x.y.z IS READY" with what's new in every version since yours, and three
  choices:
  - **UPDATE** downloads this computer's zip (with a progress bar and CANCEL), unpacks it, and installs it **when you
    close your DAW**. Windows won't let a plug-in replace itself while the DAW has it loaded, so a small black
    window opens and waits for the DAW to close, then copies the new `Paragon PR7-N.vst3` over the one you have.
    Leave that window open (it gives up after a day). It doesn't restart anything. The next time PR7-N opens, it
    says "UPDATED TO x.y.z" once.
  - **DOWNLOAD ONLY** saves the zip, to install it yourself.
  - **LATER** closes it; the key stays lit.
- **If PR7-N can't write to your VST3 folder** (`C:\Program Files\Common Files\VST3` without admin rights), it
  says so and opens the unpacked folder, so you can close the DAW and copy `Paragon PR7-N.vst3` over by hand.
- **A quiet check:** when PR7-N's window opens, at most once a day, it looks for a newer version. If there is one,
  the key reads UPDATE READY and the SETTINGS tab gets an orange dot; nothing pops up and nothing downloads. Turn it
  off with CHECK ONCE A DAY.
- Downloads go to `Documents\Paragon\Paragon PR7-N\Updates`, with `update log.txt` saying what the installer did.
  Only GitHub's public release list is asked; nothing about you or your computer is sent.

Nothing about the sound, the render lists or your presets changed. (The shared code still matches PR7-I 0.7.7.)

## 0.1.2

The fixes PR7-I got from 0.7.3 to 0.7.7 (comparisons against its guitar reference), on the bass:

- **Notes land on time, whatever how each take was cut.** Each take's pick is found when it loads and played to land
  5.4 ms after the note-on: muted notes had come in up to 17 ms late.
- **Never the same recording twice in a row on a string.**
- **RELEASE 40 ms by default** (was 80), and the release noises fade with how long a note was held.
- **Short notes ring on about 0.15 s after you let go, then stop**; notes held longer than about 1.2 s damp at once.
- **Unpitched release noises (the finger leaving the string) on every note let go 0.05 to 1.2 s after it started**,
  if you've imported them; SCRAPES is 100% by default.
- **A folder can hold up to 8 different takes of a stroke for sustain too** (more than the lists render).
- **A folder loads however its zips were unzipped:** the bass looks up to three folders down for its `Sustain`,
  `Mute`, `Release` and `Unpitched` folders.

Projects and presets at the old RELEASE / SCRAPES defaults (80 ms, 12%) move to the new ones; anything you set
yourself stays. The bass's render lists haven't changed.

## 0.1.1

- **A longer neck.** The bass was drawn with the guitar's neck length, so it looked like a guitar neck on a bass
  body. The neck is now 24% longer, as long as fits: the nut stays where it was on the right, and the neck and body
  move left, with the 24th fret on the low string at the window's left edge. The frets stay fanned, and notes light
  up on the new frets. Nothing about the sound changed.

## 0.1.0

The first Paragon PR7-N: the PR7 family's bass instrument, a 5-string in drop A played from MIDI. It starts from PR7-I
0.7.2 (the guitar instrument): the same GUITAR page, rack, engine, render lists and import, made into a bass.

- **Its own plugin.** Paragon PR7-N installs beside PR7-I, PR7-A and the rest of the family, with its own presets folder
  and settings. The logo says -N.
- **The bass.** Five strings in drop A: A0 E1 A1 D2 G2, played from the same keys as the reference bass instrument (an
  octave above where it sounds, as bass parts are written), so the parts from your studio play unchanged. Frets 0-24.
- **The picture.** Our own 3D bass: the body traced from a multiscale 5-string's outline (no maker's name or logo),
  fanned frets with the 7th square, the pickups slanted with them, its own headstock, at 85% like the guitars, all 24
  frets in the window. Notes light up between the slanted frets, where they cross each string.
- **The keyswitches: the reference bass's map.** Main alternating / up / down (C-2, C#-2, D-2) plays sustain with that
  picking; palm mute alternating / up / down (F-1, F#-1, G-1) plays palm mute, velocity setting how muted; the
  force-string keys G8 (the low A) to D#8 (the G) force their string while held. The map's other articulations (dead
  notes, slap, pop, harmonic, hammer / pull, tapping, slide, fret-hand mute, dead strum, dead palm rest) aren't rendered
  yet: they're recognised, and the rack's screen says so and what plays instead. The rack names the key latched.
- **The render lists for the bass**, played with the reference bass's own keys: sustain (three dynamics, four takes of
  each stroke, 45 minutes a string) and palm mute (five velocities, eight takes of each stroke, 53 minutes a string),
  each stroke's takes in a row; the releases (one list a string) and the unpitched noises. **A round-robin check** (12
  minutes) to render first: it measures how many takes the bass really has, so the lists can be cut down to match.
- **Gone from PR7-I** (they were the guitar's): the KEY MAP (Split / Factory), power chords, the hand-position and
  picking keys, F#0 fret noise and its knob, the power-chord and fret-noise lists, and the A/B suite (made for the
  guitar reference).
