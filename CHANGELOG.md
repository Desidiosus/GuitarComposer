# Changelog

All notable changes to GuitarComposer are listed in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/2.0.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Releases have a download for Macs with Apple Silicon and macOS 26 or newer. macOS blocks it at first because it isn't notarized; the README in the download explains how to install it.
- Releases have a download for 64-bit Windows. It is untested; the README in the download explains how to install it.
- Press Escape while dragging a chord's edge to put the chord back to its old length.
- Choose how a recording's chords are detected: open Recording settings from the gear in the Record panel's header. Simple makes chords only from notes played together. Complex also finds chords in arpeggios, melodies and riffs.
- In Edit chord, mark the shapes you know with the star in the popup with all shapes. Turn on Known only to see just the shapes you know.

### Changed

- Recordings use Simple detection unless you choose Complex, so the notes of an arpeggio are now listed as single notes.
- Play as guitar chords is now in Recording settings.
- In MIDI import and Complex detection, a melody played above a strummed or held chord is left out of the chord.
- In MIDI import and Complex detection, passing tones in an arpeggio are left out of its chord. C E G A G E comes in as C, not C6.
- In MIDI import and Complex detection, arpeggios that change chord on every beat come in as one chord per beat.
- In MIDI import and Complex detection, a bar of single notes that is repeated right away comes in as one chord per bar.
- In the chord library, a shape stays in the list when you click its star, also when Known only or Not yet is selected. It is filtered again when you change a filter or leave the library.
- Edit chord also lists shapes that are almost the same as an open shape of the chord, after the first 24. A now has 002220 and xx2220.
- In the dark theme, the selected chord, the playhead and the line under the open view tab are a muted orange.
- In the light theme, the Break, Solo and Interlude colors are easier to tell apart.
- In the light theme, every second row of the Scales list is a little darker.
- The line at the section's end is gone. The shaded bars show where the section ends.
- Chords from a MIDI file dropped into the chord row are selected, like pasted chords.
- Dragging a copy of a chord into a full section says that the section is full. So does a move that doesn't go in.
- The message about a section longer than 64 bars comes once per section, not each time you open its tab.

### Fixed

- On macOS, a section can be dragged into the DAW as a MIDI clip.
- Undo and redo no longer cancel the chord shape you are trying in Edit chord, unless they change or remove that chord or open another section.
- Choosing the tuning or capo that is already set no longer cancels the chord shape you are trying in Edit chord.
- The same chord stays selected after undo and redo, also when chords before it are added, removed or moved.
- A chord dragged from the scale bar no longer leaves a half-highlighted card behind.
- A section that is too long to fit in the view scrolls to follow the playhead while it plays. When you scroll away from the playhead, the view stays there until the playhead is back in view. The view doesn't follow while you drag something or type a chord name. Afterwards it goes back to the playhead, unless you had scrolled away before.
- Dropping all chords of a repeat or an ending right beside where they were no longer removes the repeat or adds a rest.
- While you drag a repeat sign, the red mark on a bar goes away when dropping the sign there would fix the bar.
- When nothing you paste fits in the section, the message says that nothing was added.
- When you make the last chord shorter with the view scrolled all the way to the right, the chord follows the mouse and no longer shrinks to its smallest length.
- A full section no longer has an empty bar 65 after it.
- The view scrolls to the chords you paste, unless the section is playing.
- The row under the mouse in the Scales list is highlighted.
- The chord library lists common inversions such as C/G, G/B and D/A with the other chords on that root. Before, only a search for the inversion found them.
- Shapes you have marked as known are always in the chord library when they match the filters. Some were missing, also when Known only is selected.

## [0.3.0] - 2026-12-28

You can now record what you play and build sections from the chords, and try different shapes for a chord.

### Added

#### Recording

- Record what you play on a MIDI keyboard or guitar, or what the DAW sends to the track. Open Record from the menu in the Scales panel's header.
- Chords, strums and arpeggios are listed as chords while you play, and other notes as single notes.
- While the DAW plays, the recording follows its bar lines.
- Click a recorded chord to hear it, and drag one or several into a section.
- Play as guitar chords fills three-note chords out to full guitar shapes. Turn it off to hear and use the notes you played.
- Select recorded chords and right-click them to detect the scale.
- The recording is saved with the project. Clear removes it, also while you record, and can't be undone.

#### Chord shapes

- Choose Edit chord from a chord's right-click menu to step through up to 24 shapes for it, or see them all at once. The section plays the shape you are trying, and nothing changes until you press Keep.
- Edit chord also lists other chord types on the same root that fit the scale or have one note outside it. Click one to hear it, or drag it onto a chord to replace it.
- Point at a chord in the section, the scale bar or Ideas to see its shape on the fretboard.

#### Chord library

- The library shows the tuning and capo its shapes use.
- With a capo, each card has the name of the shape you play first and the chord that sounds in brackets, such as E (F♯).

#### Editing

- Drag a rectangle to select chords in a section or a recording.
- Change the number of times a repeat plays, and the fret numbers in the guitar settings, with the mouse wheel.

### Changed

- In MIDI import, a chord that one hand can play keeps the notes it has in the file. Other chords get a full guitar shape close to where they were played.
- In MIDI import, notes played one after another in a bar come in as one chord when they make a triad, a sus chord or a 7th chord.

### Fixed

- In MIDI import, chords that overlap slightly, or start slightly before a bar line, are no longer mixed up with the chords next to them.
- The top bar, the status bar and the fret range slider follow the font size.
- Searching the chord library for names with # or b, such as maj7#11, finds them.
- The playhead stays on the bar lines while you drag a chord during playback.
- When a chord can't be dropped, the chords around the red line move apart as they do for other drops.
- The status bar updates when the chord under the mouse changes, for example after an undo.

## [0.2.0] - 2026-12-25

Sections can now repeat, with a different ending on the last pass, and you can edit several chords at once.

### Added

#### Repeats

- Repeat part of a section, or all of it, from the section toolbar or a chord's right-click menu. The repeat gets repeat signs, as in sheet music.
- Click the end sign to set how many times the repeat plays, from 2 to 16.
- Drag a repeat sign to another bar line to change which bars repeat.
- Add alternate endings from a chord's right-click menu, and drag the end sign to change how long the first ending is.
- Drop chords just inside or just outside a repeat.
- A bar is marked in red when a repeat sign or the start of the first ending is inside it, not on a bar line.
- Playing the section and dragging it into the DAW both play the repeats and endings in full.

#### Editing chords

- Select several chords with Ctrl+click, Shift+click or Ctrl+A.
- Cut, copy, paste and delete the selected chords, double or halve their lengths, or copy their names as text. The commands are in the right-click menu, with their shortcuts.
- Drag the selected chords to move them together, or drag the end of one to resize them all.

#### MIDI import

- When a MIDI file has several tracks, choose which one the chords come from, or use all of them.

### Changed

- **Breaking:** Projects saved with 0.1.0 open without their sections, chords and scale. The tuning, capo and tempo are kept.
- A section holds up to 64 bars, however many chords are in them. Before, it held up to 64 chords.
- The Sketch view is now called Chords, and a song is called a session in menus and dialogs.
- The fretboard is at the bottom of the Chords view, below the section, with its settings button at the top of its side panel.
- Chord diagrams have taller frets, as in a printed chord chart.

### Fixed

- A slow click on a chord, a section tab or the scale bar's chord type is no longer taken for a drag.
- A dragged chord stays under the mouse while the chord row scrolls.
- Dragging the start of a chord no longer moves it the wrong way when the chord before it is very short.
- Changing a section's moods and then editing a chord are now separate undo steps.

## [0.1.0] - 2026-12-12

The first release. GuitarComposer runs on 64-bit Linux as a standalone app and as CLAP, VST3 and LV2 plugins.

### Added

#### Sketch

- Write a song's chords section by section. Add, rename, duplicate, clear and delete sections, and give each one a role and moods.
- Type chord names into a section's chord row, or drop chords onto it from the scale bar.
- Move, resize, copy and replace chords with the mouse, on a grid you choose.
- Undo and redo every change to the sketch, or start a new sketch from the top bar menu.
- The sketch is saved with the DAW project, together with its tuning, capo and tempo.

#### Scales

- Detect the song's scale from all of its chords or from the sections you pick.
- Browse scales ranked by how well they fit the song's notes and chords. Search them by name, or filter them by root and family.
- The scale bar shows the scale's chords as triads or other chord types.
- Chords show their Roman numeral in the song's scale and are coloured by how well they fit it.

#### Chord ideas

- Ideas suggests chords that could come next in the section, taken from the song's scale.

#### Fretboard

- See the selected chord on the fretboard, and Ctrl+click a string to change its notes.
- Pick the tuning and capo for each project, from common six-string guitar tunings.
- Settings for a left-handed guitar, the number of frets, fret spacing, the capo's look and the note colours.

#### Chord shapes

- Chords are played with guitar shapes. Shapes you mark as ones you know come first.
- The chord library shows shapes as chord diagrams, filtered by chord type and difficulty. Star the shapes you can play.
- Settings for the highest fret, a preferred fret region, the shape difficulties and shapes on only three strings.

#### Playback and the DAW

- Play or loop the open section as block chords, and hear a chord when you click it. The preview sound can be turned off.
- With Follow host on, the plugin takes the DAW's tempo and time signature and plays the open section along with the DAW. With it off, it plays at its own tempo.
- Drag the open section into the DAW as a MIDI clip.
- Drop a MIDI file onto the section tabs or the chord row to bring in its chords.

#### Display

- Chord names in pop, jazz or long style, with optional secondary numerals such as V7/V.
- Dark and light themes, font sizes from 90 % to 150 % and a status bar with hints.
- Window size presets, or resize the window from its corner or the host's window edge.

[Unreleased]: https://github.com/Desidiosus/GuitarComposer/compare/v0.3.0...HEAD
[0.3.0]: https://github.com/Desidiosus/GuitarComposer/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/Desidiosus/GuitarComposer/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Desidiosus/GuitarComposer/releases/tag/v0.1.0
