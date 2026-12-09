# Changelog

## 0.1.0

The first release. GuitarComposer runs on 64-bit Linux as a standalone app and as CLAP, VST3 and LV2 plugins.

### Sketch

- Write a song's chords section by section. Add, rename, duplicate, clear and delete sections, and give each one a role and moods.
- Type chord names into a section's chord row, or drop chords onto it from the scale bar.
- Move, resize, copy and replace chords with the mouse, on a grid you choose.
- Undo and redo every change to the sketch, or start a new sketch from the top bar menu.
- The sketch is saved with the DAW project, together with its tuning, capo and tempo.

### Scales

- Detect the song's scale from all of its chords or from the sections you pick.
- Browse scales ranked by how well they fit the song's notes and chords. Search them by name, or filter them by root and family.
- The scale bar shows the scale's chords as triads or other chord types.
- Chords show their Roman numeral in the song's scale and are coloured by how well they fit it.

### Chord ideas

- Ideas suggests chords that could come next in the section, taken from the song's scale.

### Fretboard

- See the selected chord on the fretboard, and Ctrl+click a string to change its notes.
- Pick the tuning and capo for each project, from common six-string guitar tunings.
- Settings for a left-handed guitar, the number of frets, fret spacing, the capo's look and the note colours.

### Chord shapes

- Chords are played with guitar shapes. Shapes you mark as ones you know come first.
- The chord library shows shapes as chord diagrams, filtered by chord type and difficulty. Star the shapes you can play.
- Settings for the highest fret, a preferred fret region, the shape difficulties and shapes on only three strings.

### Playback and the DAW

- Play or loop the open section as block chords, and hear a chord when you click it. The preview sound can be turned off.
- With Follow host on, the plugin takes the DAW's tempo and time signature and plays the open section along with the DAW. With it off, it plays at its own tempo.
- Drag the open section into the DAW as a MIDI clip.
- Drop a MIDI file onto the section tabs or the chord row to bring in its chords.

### Display

- Chord names in pop, jazz or long style, with optional secondary numerals such as V7/V.
- Dark and light themes, font sizes from 90 % to 150 % and a status bar with hints.
- Window size presets, or resize the window from its corner or the host's window edge.
