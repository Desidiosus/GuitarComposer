# Changelog

## 0.2.0

Sections can now repeat, with a different ending on the last pass, and you can edit several chords at once.

### Breaking changes

- Projects saved with 0.1.0 open without their sections, chords and scale. The tuning, capo and tempo are kept.

### Repeats

- Repeat part of a section, or all of it, from the section toolbar or a chord's right-click menu. The repeat gets repeat signs, as in sheet music.
- Click the end sign to set how many times the repeat plays, from 2 to 16.
- Drag a repeat sign to another bar line to change which bars repeat.
- Add alternate endings from a chord's right-click menu, and drag the end sign to change how long the first ending is.
- Drop chords just inside or just outside a repeat.
- A bar is marked in red when a repeat sign or the start of the first ending is inside it, not on a bar line.
- Playing the section and dragging it into the DAW both play the repeats and endings in full.

### Editing chords

- Select several chords with Ctrl+click, Shift+click or Ctrl+A.
- Cut, copy, paste and delete the selected chords, double or halve their lengths, or copy their names as text. The commands are in the right-click menu, with their shortcuts.
- Drag the selected chords to move them together, or drag the end of one to resize them all.
- A section holds up to 64 bars, however many chords are in them. Before, it held up to 64 chords.

### MIDI import

- When a MIDI file has several tracks, choose which one the chords come from, or use all of them.

### Display

- The Sketch view is now called Chords, and a song is called a session in menus and dialogs.
- The fretboard is at the bottom of the Chords view, below the section, with its settings button at the top of its side panel.
- Chord diagrams have taller frets, as in a printed chord chart.

### Fixes

- A slow click on a chord, a section tab or the scale bar's chord type is no longer taken for a drag.
- A dragged chord stays under the mouse while the chord row scrolls.
- Dragging the start of a chord no longer moves it the wrong way when the chord before it is very short.
- Changing a section's moods and then editing a chord are now separate undo steps.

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
