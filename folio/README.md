<!-- Folio modification: file added by Folio on 2026-12-05. Not part of upstream Verovio. -->

# Verovio for Folio

This `folio` branch of [hawat1/verovio](https://github.com/hawat1/verovio) is the build of
[Verovio](https://github.com/rism-digital/verovio) that Folio's Composer runs. It starts at the upstream
release tag `version-6.4.1` (commit `fbe8f4695ab0a123cb096e0cf92354b44f7a2fb8`) and adds this `folio/`
directory. Everything outside `folio/` is upstream Verovio, except for the changes listed in the change log
below.

Folio installs the npm package this branch builds, attached to a GitHub release on this fork. Folio's app
build never compiles C++.

### Percussion on one line

With `markFixes`, a MusicXML unpitched B4 appears on the line of a
one-line staff. Adjacent steps remain a half-space apart, including
when a note crosses onto a staff of another size. A hit without display
coordinates uses the middle of the staff. The instrument still supplies
the playback pitch.

With `svgLayoutData`, the staff group reports `data-base-space` on a
scaled or one-line staff. A one-line staff also reports `data-staff-space`
for use where no adjacent pair of lines can be measured. Both values are
in the same coordinates as the staff paths.

### Matching paint order on screen and on paper

With `markFixes`, the stroke that continues a line is drawn behind its label in
an export as well as on screen. This keeps the label legible when a trill,
pedal or text line overlaps it. The result is independent of whether the SVG
carries the editor's bounding boxes.

### Checking internal searches

The native test compares the order, results and visited nodes of all three
optimized searches with the general traversal. It covers forward and reverse
searches, depth limits, hidden staves, editorial elements, ossias and changes
to existing filter values. From the root of this repository, run

```sh
cmake -S folio/tests -B /tmp/folio-checks -DCMAKE_BUILD_TYPE=Release -DNO_HUMDRUM_SUPPORT=ON
cmake --build /tmp/folio-checks --target search-check
(cd /tmp/folio-checks && ctest --output-on-failure)
```

### Lines across multi-measure rests

A crescendo, bracket, trill or text line can span a multi-measure rest and continue
onto the next page. The importer measures the distance between the endpoints in
drawn measures, counting each collapsed rest once. It keeps the source measure
numbers for playback and editing. Text and dynamic extenders also use the same
staff at both ends when MusicXML omits the staff number in a later part.

### Written beam ends

Place either end of a primary beam with `<stem default-y="…">` in MusicXML.
The height is in tenths above the top line of the staff at that end.
See [beam positions](beam-positions.md) for chords, cross-staff beams and resets.

### Nested tuplets and after-graces

The MusicXML importer reads two levels of tuplets, including two starts on one
note. Use `<grace steal-time-previous="0"/>` on each unslashed grace note to
place a group after its host. See [rhythm and playback](nested-rhythm.md) for
the ratio, attachment and timing rules.

### Instrument displays and compact SVG coordinates

Set `instrumentChanges: true` to follow MusicXML part names and abbreviations in `print`
elements. Set `svgBoundingBoxes: true` and `svgCompactBoxes: true` to receive a single
`data-folio-box` attribute per measured graphic. See [the options and test cases](score-display.md)
for the details. Both options default to false.

### Page layout during editing

The default `pageRangeAfter: true` lays out every page reached by a span crossing the requested page.
Setting it to `false` keeps the preceding pages needed by incoming spans and defers the later pages until
they are requested. This lets an editor redraw the visible page of a long slur without preparing the
rest of the score after every keystroke. The setting leaves the score, line breaks and page count intact.

With `svgLayoutData`, the bounding box at the start of a line or curve comes from the starting
system. The importer and renderer share one object for all segments. Layout previously left the
last segment's box on the first system when the other pages had already been prepared.
Temporary text in an ending and the box of a lyric continuation have ids derived from their
parent and staff. Laying out another page no longer changes those ids.

### Written keys

With `partKeys` the MusicXML importer reads the written key of each staff at changes, as it already did
at the beginning of the score. A transposing player can have a different written key from the
concert part. A numbered key affects only its own staff. When the parts agree the existing common
key is retained. A simultaneous meter or divisions change still applies across the score.
The option defaults to false. Without it the first part's changes apply throughout the score.

### Multi-measure rests

For each combined rest, the MusicXML importer places one rest on every staff of the part. The same
rule applies when a part inherits a rest from an earlier part. The number of voices and time-cursor
backups no longer determines how many staves get the rest.

## License

Verovio is licensed under the GNU Lesser General Public License, version 3 only (LGPL-3.0-only). This branch
does not change the license. `COPYING` and `COPYING.LESSER` at the repository root are the license texts.

Every file Folio adds lives under `folio/`, except glyph files in `data/` (see "Extra notehead shapes"
and "Mark corrections (`markFixes`)"). Each starts with a note naming Folio's addition and its date where its format allows a comment;
`folio/emsdk.version` (one line, read by the build) and `folio/npm-package-lock.json` (JSON) cannot hold one and
are covered by this paragraph: both were added by Folio on 2026-12-05. Every upstream file Folio changes gets a
modification note in the file and a line in the change log below.

### Excerpt layout

`layoutMap()` returns a JSON string containing the pages of the current layout, in order.
Each page has a `systems` array of inclusive, zero-based `first` and `last` source measure
ordinals. A multi-measure rest covers its full MusicXML interval. A call before loading
returns `{"pages":[]}`. Reading the map leaves the selected drawing page untouched.

`pageNumberStart` defaults to 1. An excerpt starting on score page 3 shows numbers 3, 4 and
so on when numbering is enabled. `pageNumbersFirst` suppresses only the score's first page
number when off.

With `systemHeaders` enabled, the two layouts of a large score and a partial view of it use the
clef and key in force at the start of each system. The first line uses the full
instrument names, later lines their abbreviations. The meter still occupies space only where
printed. The option defaults to off. Ordinary loads leave the existing breaks intact. A caller
using it for a partial view must set it on the entire score as well. The [test record](page-layout.md) includes the measured
widths, automatic break correction and encoded control.

### Extra notehead shapes

`noteheadShapes: true` resolves a MusicXML notehead's `smufl` name in the loaded font and its
fallback. An unavailable name uses the written shape. A square, a triangle in either direction,
a circled head and a cluster choose their black, half or whole glyph by written duration. The
two open squares share the white square. A cluster uses the two-note second. An explicit
`filled` overrides the usual fill. The importer stores the code on the MEI head, as it does for
circle-x. The option defaults to false.

The SVG paths, bounding boxes, advances and anchors come from `fonts/generate.py extract`
on the existing font sources in this tree. `fonts/generate.py smufl` generates the code list
from `fonts/supported.xml`. Keep the hand-added breath rows described below when regenerating.
These are score symbols, so the text CSS fonts are unchanged.

| Bundled font | Licence | Additional native shapes |
| --- | --- | --- |
| Bravura | SIL Open Font License | Both triangles, circled and cluster |
| Gootville | SIL Open Font License | Both triangles |
| Leland | SIL Open Font License | Black upward triangle |
| Petaluma | SIL Open Font License | Both triangles and circled |
| Leipzig | SIL Open Font License | None |

The existing square is unchanged. Leipzig uses Bravura's paths and metrics for the twelve
missing symbols. A font missing one of them uses its standard fallback (Leipzig or Bravura).
This keeps both fallback fonts complete without copying outlines into other font files.
See [the font credits](../fonts/README.md).

### Staff groups

`staffGroups: true` draws the MusicXML part symbol of a multi-staff instrument even under an
outer bracket. An omitted part symbol defaults to a brace. An explicit `none` suppresses it.
Under `condense: "auto"`, both hands of a piano stay together even if there is no MIDI definition.
Use `condense: "always"` to hide silent parts regardless of the number of group symbols.
The first system and systems with tempo markings follow the existing condense switches.

## Change log

One line per change to upstream files, newest first, with its date. From `folio-6.4.1.8` on, a release line names
each release, above the changes new in it.

- 2026-12-19 — Release `folio-6.4.1.19` builds with `bash folio/build.sh 19` from the
  commit that adds this entry. Earlier changes shipped in folio-6.4.1.18.
- 2026-12-19 — `src/iomusxml.cpp` centres unpitched hits on a one-line staff with
  `markFixes` and `src/view_page.cpp` reports staff spacing with `svgLayoutData`.
- 2026-12-19 — Release `folio-6.4.1.18` builds with `bash folio/build.sh 18` from the
  commit that adds this entry. Earlier changes shipped in folio-6.4.1.17.
- 2026-12-19 — `include/vrv/object.h` and `src/object.cpp` use a direct traversal for
  the three internal descendant searches that dispatch to VisitObject. They
  keep the same visibility, depth, direction and early-stop behavior.
  Regression coverage lives in `folio/tests`.
- 2026-12-19 — `include/vrv/comparison.h` checks the kind of each comparison once
  when adding it to a filter. Each object still sees the current criterion.
- 2026-12-19 — `include/vrv/svgdevicecontext.h`, `src/svgdevicecontext.cpp` and
  `src/toolkit.cpp` keep a resumed graphic's insertion point with `markFixes`
  when an export omits the bounding boxes.
- 2026-12-19 — Release `folio-6.4.1.17` builds with `bash folio/build.sh 17` from the
  commit that adds this entry. Earlier changes shipped in folio-6.4.1.16.
- 2026-12-19 — `src/iomusxml.cpp` pairs words, dynamics and detached dashes with
  their stops using the part's staff offset once.
- 2026-12-19 — `include/vrv/iomusxml.h` and `src/iomusxml.cpp` translate the MusicXML
  distance between line endpoints into the MEI measure offset after rests collapse.
  This covers hairpins, text, brackets, principal voices, figured bass and trill lines.
- 2026-12-19: release `folio-6.4.1.16`, built with `bash folio/build.sh 16` from the commit that
  adds this line. This build positions the ends of primary beams. Earlier changes shipped in
  folio-6.4.1.15.
- 2026-12-19: `src/beam.cpp` places written ends on their own staves and interpolates the inner stems.
- 2026-12-19: `include/vrv/drawinginterface.h` and `src/drawinginterface.cpp` retain an optional endpoint
  on a note or chord when a layout is recomputed.
- 2026-12-19: `src/iomusxml.cpp` reads a beam tip from a primary beam's first or last note or chord.
- 2026-12-19: release `folio-6.4.1.15`, built with `bash folio/build.sh 15` from the commit that
  adds this line. This build covers nested tuplets and after-graces. Earlier changes shipped in
  folio-6.4.1.14.
- 2026-12-19: `include/vrv/midifunctor.h` and `src/midifunctor.cpp` time after-graces, reserve time
  for adjacent pickups and release the preceding chord together.
- 2026-12-19: `include/vrv/adjustgracexposfunctor.h`, `src/adjustgracexposfunctor.cpp`,
  `include/vrv/horizontalaligner.h`, `src/horizontalaligner.cpp` and `src/alignfunctor.cpp`
  keep an after-grace group beside its host when the system stretches.
- 2026-12-19: `include/vrv/gracegrp.h` and `src/gracegrp.cpp` track the preceding alignment and
  the group's offset for the current layout pass.
- 2026-12-19: `src/adjusttupletsxfunctor.cpp`, `include/vrv/adjusttupletsyfunctor.h` and
  `src/adjusttupletsyfunctor.cpp` position both levels of nested tuplets.
- 2026-12-19: `src/layerelement.cpp` combines the durations of nested tuplets.
- 2026-12-19: `src/iomusxml.cpp` reads simultaneous tuplet boundaries, per-level ratios and
  unslashed after-graces in the same voice.
- 2026-12-19: release `folio-6.4.1.14`, built with `bash folio/build.sh 14` from the commit that
  adds this line. This build covers instrument changes, clefs on held notes, nested staff groups
  and compact SVG coordinates. Earlier changes shipped in folio-6.4.1.13.
- 2026-12-19: `include/vrv/svgdevicecontext.h` and `src/svgdevicecontext.cpp` remember the insertion
  point when adding a line to an existing graphic, preserving the paint order of the original SVG.
- 2026-12-18: `include/vrv/view.h` and `src/view_page.cpp` place a group's bracket outside
  its visible subgroups and leave space for the labels on the left.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp`, `src/toolkit.cpp`,
  `include/vrv/svgdevicecontext.h` and `src/svgdevicecontext.cpp` add the opt-in `svgCompactBoxes`.
- 2026-12-18: `include/vrv/iomusxml.h`, `src/iomusxml.cpp`, `include/vrv/measure.h`, `src/measure.cpp`
  and `src/setscoredeffunctor.cpp` preserve part display changes across systems. `include/vrv/system.h`,
  `src/system.cpp`, `src/view_page.cpp` and `src/castofffunctor.cpp` measure the active labels.
  `include/vrv/options.h` and `src/options.cpp` add the opt-in `instrumentChanges`.
- 2026-12-18: `include/vrv/clef.h`, `src/clef.cpp`, `src/iomusxml.cpp` and `src/alignfunctor.cpp`
  preserve a mid-measure clef's location when a held note spans the change.
- 2026-12-18: release `folio-6.4.1.13`, built with `bash folio/build.sh 13` from the commit that
  adds this line. This build adds the page map, excerpt numbers, system header correction and
  large-score performance changes. Earlier changes shipped in folio-6.4.1.12.
- 2026-12-18: `src/adjustxposfunctor.cpp` reads ties and cross-staff membership once per measure
  during horizontal spacing. `src/iomusxml.cpp` and `include/vrv/iomusxml.h` reuse staff and
  measure lookups, and skip unnecessary notation and beam searches on ordinary notes.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/castofffunctor.h` and
  `src/castofffunctor.cpp` calculate the active system header when `systemHeaders` is on.
  `include/vrv/clef.h` and `src/clef.cpp` let detached clefs use the score's font.
  `include/vrv/measure.h` and `src/measure.cpp` keep those widths with the horizontal layout.
- 2026-12-18: `src/measure.cpp`, `include/vrv/measure.h` and `src/iomusxml.cpp` preserve multi-rest
  intervals for `LayoutMap` in `src/toolkit.cpp` and `include/vrv/toolkit.h`. `tools/c_wrapper.cpp`,
  `tools/c_wrapper.h`, `emscripten/exports.txt` (a symbol list without comment syntax) and the npm
  `src/emscripten-proxy.js`, `src/verovio-toolkit.js` and `src/types/verovio-toolkit.d.ts` expose it.
  `src/options.cpp`, `include/vrv/options.h`, `src/doc.cpp` and `src/runningelement.cpp` implement
  `pageNumberStart`.
- 2026-12-18: release `folio-6.4.1.12`, built with `bash folio/build.sh 12` from the commit that
  adds this line. This build includes the new noteheads, part grouping and figured-bass changes
  below. Earlier changes shipped in folio-6.4.1.11.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp` and `src/iomusxml.cpp` add
  `noteheadShapes`. `fonts/supported.xml` and `include/vrv/smufl.h` add twelve glyphs.
  The Bravura, Gootville, Leland and Petaluma bounding-box XML files and 28 glyph files
  under `data/` include the shapes available in each font. `src/resources.cpp` supplies
  missing Leipzig shapes at load time from Bravura.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp` and `src/scoreorpartelement.cpp` add
  `staffGroups` and `condense: "always"`. `src/iomusxml.cpp` reads part symbols and identifies parts.
  `include/vrv/staffgrp.h`, `src/staffgrp.cpp` and `src/setscoredeffunctor.cpp` keep a multi-staff
  part together even without a MIDI definition.
- 2026-12-18: `src/iomusxml.cpp` and `include/vrv/iomusxml.h` pair figured-bass extenders by
  part, staff, voice and row. The line reaches the matching stop, falling back to the figure's
  duration or the end of its note. `src/view_control.cpp` moves the line with the figure.
  Each figure records its own starting beat so the line can cross barlines. These changes apply with `markFixes`.
- 2026-12-18: release `folio-6.4.1.11`, built with `bash folio/build.sh 11` from the commit that
  adds this line. This release includes the changes dated December 12 and 18 below. Changes below
  the `folio-6.4.1.10` release line shipped in earlier builds.
- 2026-12-18: `src/view_control.cpp` resolves the starting system's selection box for curves and
  lines and uses stable ids for ending labels and syllable connectors with `svgLayoutData`.
- 2026-12-18: `src/iomusxml.cpp` gives each staff one multi-measure rest, including shared rests
  in piano and other multi-staff parts.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/iomusxml.h` and `src/iomusxml.cpp`
  add the `partKeys` option to preserve each staff's written key
  when a change differs between transposing and concert parts or names a specific staff.
- 2026-12-18: `include/vrv/options.h`, `src/options.cpp` and `src/pages.cpp` add the `pageRangeAfter`
  option. An editor can defer laying out later pages when a span crosses the displayed page.

- 2026-12-12: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/doc.h`, `src/doc.cpp`,
  `include/vrv/textelement.h`, `src/view_control.cpp`, `src/view_element.cpp`, `src/view_text.cpp`,
  `src/view_page.cpp`, `src/view_tab.cpp`: the fork option `textSize` sizes every text that is not a lyric
  (`Doc::GetDrawingTextFont`): words, dynamics, rehearsal marks, tempo, chord symbols, figured bass, ending labels and
  fingering, and staff labels, measure numbers, the header and footer text with no size of its own, a guitar
  tablature's fret numbers and the editor cursor's label. `lyricSize` then sizes the lyrics alone. A music glyph in
  text is sized from its text (`Doc::GetMusicToTextFontSizeRatio`, or the lyric ratio in a syllable or a verse's
  label: `TextDrawingParams::m_lyric`). At 0, the default, `textSize` follows `lyricSize`, which upstream sizes all of
  them from, so nothing changes without it. See "Text size (`textSize`)" below.
- 2026-12-12: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: with `markFixes`, an `<octave-shift>` displaces the notes
  of its time, not those read between its start and its stop. The MusicXML importer keeps each note with a `<pitch>`
  with the staff it is drawn on and where it is in time (its measure, and its position there in quarter notes), and
  each octave shift's start and stop with theirs; once every part is read, `DisplaceOctavesByTime` displaces the notes
  of the staff whose onsets lie from the start's position to before the stop's, in any voice, and, when they lie in two
  or more voices, gives the line the first and last of them in time as its `startid` and `endid` (a line over one voice
  keeps the ends it is read with). Upstream, and the fork without `markFixes`, displace the notes read between the
  start and the stop, in document order, and end the line at the last note read, so under an octave line over two
  voices notes are drawn at the wrong octave and the line ends early. See "Mark corrections (`markFixes`)" below.
- 2026-12-12: `include/vrv/bracketspan.h`, `src/bracketspan.cpp`, `src/iomei.cpp`, `src/floatingobject.cpp`,
  `src/iomusxml.cpp`, `src/view_control.cpp`: a `bracketSpan` has `place` (`AttPlacementRelStaff`), read and written
  in MEI, and `FloatingPositioner` places it by its `place` when it has one, else above; upstream places every
  `bracketSpan` above. With `markFixes`, the MusicXML importer gives the `bracketSpan` of a `<bracket>` or
  `<principal-voice>` its direction's `placement` as `place`, and a `<bracket>` with no `line-type` `lform="solid"`,
  MusicXML's default; and `View::DrawBracketSpan` draws each end by its symbol: `angleup` a hook up, `angledown` a hook
  down, `arrow` a filled arrowhead one staff space long and one wide whose tip is the line's end, and no hook. Upstream,
  and the fork without `markFixes`, draw every bracket above with its hooks down, an arrow end as a hook, and a
  bracket with no `line-type` as its hooks and no line. On by default: an MEI `bracketSpan` with `place="below"` is
  drawn below. See "Mark corrections (`markFixes`)" below.
- 2026-12-12: `include/vrv/pedal.h`, `src/pedal.cpp`, `include/vrv/preparedatafunctor.h`,
  `src/preparedatafunctor.cpp`, `src/view_control.cpp`: with `markFixes`, `PreparePedalsFunctor` lets a pedal
  `change` that ends a line start the next piece, ended by the next change or the stop on its staff before the next
  start there (`Pedal::EndsAtNotch`, `Pedal::StartsAtNotch`); `View::DrawPedalLine` joins the two pieces in a notch
  one staff space wide and one high, in place of their hooks, and `View::DrawPedal` draws no sign for a `pedline`
  change that starts a piece. Upstream, and the fork without `markFixes`, end the line at its first change and draw
  nothing after it. And with no option, `View::DrawPedalLine` starts a `pedline` (or `pedstar`) line after the width
  of the sign it draws, where upstream always takes Ped.'s width. See "Mark corrections (`markFixes`)" below.
- 2026-12-12: `src/iomusxml.cpp`, `src/preparedatafunctor.cpp`, `src/view_control.cpp`: the MusicXML importer reads
  the `relative-x` of a `<pedal line="yes">` that starts a line (`type="start"` or `"sostenuto"`) as the line's
  `startho` (`SetLineStartOffsets`, which reads its `relative-y` as `vo`, as before), and that of a stop or change as
  that pedal's own `ho`; `PreparePedalsFunctor` gives a line the `ho` of the pedal that ends it as its `endho`, with
  and without `markFixes`; and `View::DrawPedal` moves a `pedline`'s sign by its `startho`, with the start of its
  line. A stop's or change's `relative-y` is still not read. Upstream's importer reads no `relative-x` on a pedal
  line, and upstream draws nothing with the `ho` of an MEI line `pedal` that is not a start. On by default: a pedal
  line with `relative-x` on its start or stop, and an MEI line `pedal` ended by a pedal with `ho`, draw moved by it.
  See "MusicXML offsets" below.
- 2026-12-12: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, `src/view_control.cpp`: the MusicXML importer reads a
  `<tied type="start">`'s `relative-x`/`relative-y` as its `tie`'s `startho`/`startvo`, and a `<tied type="stop">`'s
  as the `endho`/`endvo` of the tie it closes; a stop matched only at the end of its measure keeps its node until then
  (`musicxml::CloseTie`). A `<tied type="let-ring">` reads none. `View::DrawTie` moves a tie's start by `startvo` and
  its end by `endvo`, and its control points with them as a slur's that is not shaped by hand
  (`View::CalcOffsetBezier`), then all four by `vo` as before; `startho` and `endho` were drawn already. Upstream
  reads no tie offset from MusicXML and draws no tie's `startvo` or `endvo`. On by default: an MEI `tie` or `lv` with
  `startvo` or `endvo` draws its ends moved by them. See "MusicXML offsets" below.
- 2026-12-12: `src/iomusxml.cpp`, `src/view_control.cpp`: the MusicXML importer reads a start `<glissando>`'s or
  `<slide>`'s `relative-x`/`relative-y` as its `gliss`'s `startho`/`startvo`, and a stop's as the `endho`/`endvo` of
  the `gliss` it closes, so each end moves alone. `folio-6.4.1.10` read the start's `relative-y` as `vo`, which moves
  both ends, and read nothing else. `View::DrawGliss` places the line as upstream does, its angle and each end's
  clearance from its note and from an accidental coming from the ends as laid out, and then moves each end by its own
  offsets, then both by `vo`. The change that gave a `gliss` the four (below) drew `startho`/`endho` from ends already
  moved, so the angle followed them, and an end placed before an accidental lost its `endho`. Upstream reads none of
  the four on a `gliss`. On by default: an MEI `gliss` with any of the four draws each end moved by its own. A `gliss`
  is drawn as stored: nothing holds its end after its start. See "MusicXML offsets" below.
- 2026-12-12: `src/iomusxml.cpp`, `src/view_control.cpp`: the MusicXML importer reads a `<trill-mark>`'s
  `relative-x` as its `trill`'s `ho` on a note that also starts a `<wavy-line>`, as it does on one that does not, and
  `View::DrawTrillExtension` starts the line, on the system where it starts, at the mark moved by that `ho`, so the
  mark and its line move together. A start `<wavy-line>`'s `relative-x` becomes its `trill`'s `startho`, with or
  without a trill mark, and a stop `<wavy-line>`'s the `endho` of each trill line it closes; a wavy line is drawn in
  whole glyphs from its start, so its length changes in whole glyphs. `folio-6.4.1.10` read none of these three.
  Upstream reads none of them, and draws a `trill`'s line from where its mark would be without its `ho`. On by
  default: an MEI `trill` with `ho` and an extender draws its line from the moved mark. The view change could be
  offered upstream, with the owner's yes. See "MusicXML offsets" below.
- 2026-12-12: `src/iomusxml.cpp`: a `<principal-voice type="stop">` with no open bracket or principal-voice line (none
  started, or the one started already closed by a bracket stop) is dropped, with a warning. Upstream reads the front
  of the empty list, which is undefined behaviour (in the WebAssembly build, a runtime error that fails the load). The
  guard could be offered upstream, with the owner's yes.
- 2026-12-12: `src/view_control.cpp`: `View::DrawControlElementConnector` starts a `dir`'s, `dynam`'s or `tempo`'s
  dashes where its text is drawn, moved by its `ho`. Upstream starts them at the right edge of the text as laid out,
  before its `ho`, so the dashes of moved words started away from them or under them. Not gated: it changes only an
  element with both `ho` and dashes, which upstream's importer never makes; on by default for MEI. The fix could be
  offered upstream, with the owner's yes.
- 2026-12-12: `src/iomusxml.cpp`: the MusicXML importer reads the `relative-x` of a stop that closes a word's or
  dynamic's dashes, a `<dashes type="stop">` or a `<bracket type="stop">`, as the `endho` of every `dir` or `dynam`
  it closes, which moves the end of its dashes; the stop's `relative-y` is not read. Upstream reads neither. Not
  gated: a file without them draws as before. See "MusicXML offsets" below.
- 2026-12-12: `src/iomusxml.cpp`: the MusicXML importer reads `relative-x` on both ends of an `<octave-shift>`, a
  `<bracket>` and a `<principal-voice>`. A start's becomes the line's `startho`, which moves its start (its
  `relative-y` is still the line's `vo`); a stop's becomes the `endho` of every line the stop closes, which moves that
  line's end: each octave still open on its staff or with its `number`, or the earliest bracket or principal-voice line
  still open. A stop's `relative-y` is not read. Upstream reads none of them. Not gated: a file without them draws as
  before. See "MusicXML offsets" below.
- 2026-12-12: `include/vrv/octave.h`, `include/vrv/pedal.h`, `include/vrv/bracketspan.h`, `include/vrv/gliss.h`,
  `include/vrv/trill.h`, `include/vrv/dir.h`, `include/vrv/dynam.h`, `src/octave.cpp`, `src/pedal.cpp`,
  `src/bracketspan.cpp`, `src/gliss.cpp`, `src/trill.cpp`, `src/dir.cpp`, `src/dynam.cpp`, `src/iomei.cpp`,
  `src/view_control.cpp`, `include/vrv/iomusxml.h`, `src/iomusxml.cpp`: an `octave`, `pedal`, `bracketSpan`, `gliss`,
  `trill`, `dir` and `dynam` have `startho`, `endho`, `startvo` and `endvo` (`OffsetSpanningInterface`, as a
  `hairpin` has them), read and written in MEI, and are drawn with their start moved by `startho` and their end by
  `endho`. `View::DrawBracketSpan` and `View::DrawPedalLine` draw an end that these move before its start one staff
  space after the start. Upstream reads none of the four on these elements: it keeps them as attributes it does not
  know and writes them back. On by default: an MEI line with `startho` or `endho` draws moved by it. The MusicXML
  importer gains `SetLineStartOffsets`, `SetLineEndOffsets`, `SetSpanStartOffsets` and `SetSpanEndOffsets`, which
  nothing calls yet. See "MusicXML offsets" below.
- 2026-12-11: release `folio-6.4.1.10`, built with `bash folio/build.sh 10` from the commit that adds this line. New
  in it: the changes dated 2026-12-11 and 2026-12-10 below; those dated 2026-12-09 and earlier shipped in
  `folio-6.4.1.9` and earlier releases.
- 2026-12-11: `src/iomusxml.cpp`: the MusicXML importer reads a line start's `relative-y` as the `vo` of the line it
  makes: an `<octave-shift>`, a `<bracket>`, a `<principal-voice>`, a `<pedal line="yes">` that starts a line, a
  `<glissando>` or `<slide>`, and a `<wavy-line>` on a note with no trill mark. It reads no line's `relative-x`, and
  no stop's offsets. Upstream reads none of them. See "MusicXML offsets" below.
- 2026-12-11: `src/view_control.cpp`: `View::DrawGliss` adds a glissando's `vo` to both of its ends once they are
  placed, so the line moves whole and keeps its angle. Upstream added it to a y that every branch then replaced, so
  a `gliss` was drawn without its `vo`. Nothing changes for a `gliss` without one. On by default: an MEI `gliss`
  with `vo` draws moved by it.
- 2026-12-11: `src/iomusxml.cpp`: the MusicXML importer reads `relative-x`/`relative-y` as the `ho`/`vo` of the
  element it makes for a mark drawn at a point: an articulation, a technical mark drawn as one, a fermata, a breath
  mark, a caesura, a trill mark (with a line, `relative-y` only), a mordent, a turn, a fingering, a string number
  (made only with `markFixes`), a chord symbol, a figured bass, a pedal drawn as a sign, a segno or coda, and a lyric
  (each of its syllables); with `markFixes`, an `<arpeggiate>` too. A `<non-arpeggiate>` bracket reads none, with or
  without it. Upstream reads none of them. See "MusicXML offsets" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, the MusicXML importer makes a `<technical><string>` on a staff
  that is not tablature, with no `<fret>` in the same `<technical>`, a `fing` holding its number in a circled `rend`,
  drawn as a fingering is. Upstream, and the fork without `markFixes`, drop it there. See "Mark corrections
  (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: with `markFixes`, the MusicXML importer gives the `harm`
  of a `<harmony>` with `<staff>` that staff of its part when it reads it, so the next note read does not change it,
  and a `<degree print-object="no">` adds no text to a chord symbol. Upstream, and the fork without `markFixes`, give
  every `harm` the staff of the next note read, and draw every `<degree>`. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/preparedatafunctor.cpp`, `src/iomusxml.cpp`: with `markFixes`, `PreparePedalsFunctor` ends a
  pedal line only at a pedal that is not a start and is no earlier in the score, and drops a stop that no start took
  at the end of its measure, so the stop a change leaves ends no later line; and the MusicXML importer reads a
  `<pedal>` from any of its direction's `<direction-type>`s, so a pedal written after `<words>` makes a `pedal`.
  Upstream, and the fork without `markFixes`, let such a stop end the next line on its staff before that line starts,
  and read a `<pedal>` from the first `<direction-type>` only: either way every later pedal line on that staff is
  lost. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, a `<pedal>` with `line="yes"` and `sign="yes"` makes a `pedal`
  of the form `pedline`, drawn as its sign (Ped., or P. or Sost.) and then its line, without the opening hook.
  Upstream does not read `sign`, and draws such a pedal as the line alone, with its opening hook; without
  `markFixes`, so does the fork. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, the MusicXML importer gives the `turn` of a
  `<delayed-inverted-turn>` the lower form, so it draws inverted (E568), still delayed; without it, the upper form, as
  upstream does. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, the `<accidental-mark>`s in the `<notations>` a mordent is read
  from are that mordent's only, and are not also added to the note as accidentals. Upstream adds every
  `<accidental-mark>` in `<notations>` to the note, which draws it and takes it for its pitch. See "Mark corrections
  (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, a mordent also takes the `<accidental-mark>`s directly after it
  in `<ornaments>`, up to the next element that is not one, as its `accidupper` or `accidlower`. Upstream reads a
  mordent's accidental marks from `<notations>` only. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`: with `markFixes`, the MusicXML importer makes a `fermata` from every `<fermata>` in
  the `<notations>` it reads of a note or rest, each with its id, shape and form; without it, from the first only, as
  upstream does. See "Mark corrections (`markFixes`)" below.
- 2026-12-11: `src/iomusxml.cpp`, `src/artic.cpp`: with `markFixes`, the MusicXML importer makes an `artic` from each
  `<stress>` and `<unstress>` (`artic` `stress` or `unstress`); without it, it drops them, as upstream does.
  `Artic::GetArticGlyph` draws `stress` as E4B6 above and E4B7 below, and `unstress` as E4B8 above and E4B9 below, and
  both are placed outside the staff, as the accent is (`Artic::s_outStaffArtic`). Upstream drew no glyph for either.
  On by default: an MEI `<artic artic="stress|unstress">` draws, outside the staff (one that names its glyph moves
  there from inside it). See "Mark corrections (`markFixes`)" below.
- 2026-12-10: `data/Bravura.xml`, `data/Petaluma.xml`, `data/Gootville.xml`, and in each of those fonts' folders
  the new files `E4CF.xml` and `E4D0.xml`: the glyphs `breathMarkTick` (E4CF) and `breathMarkUpbow` (E4D0), added by
  hand. Upstream's font data has neither. On by default: a file that names either glyph draws it. See "Mark
  corrections (`markFixes`)" below.
- 2026-12-10: `include/vrv/options.h`, `src/options.cpp`, `src/iomusxml.cpp`: new option `markFixes` (default
  false). With it, the MusicXML importer gives a `breath` the `glyph.num` its `<breath-mark>`'s value names, and a
  `caesura` the one its `<caesura>`'s value names, and each is drawn with that glyph. Without it, the importer does
  as upstream does; a file that names the tick or up-bow glyph directly still draws it (the glyph-data line above).
  See "Mark corrections (`markFixes`)" below.
- 2026-12-10: `include/vrv/breath.h`, `src/breath.cpp`, `src/iomei.cpp`, `src/view_control.cpp`: a `breath` has
  `glyph.auth`, `glyph.uri`, `glyph.name` and `glyph.num` (`AttExtSymAuth`, `AttExtSymNames`), read and written in
  MEI, and `View::DrawBreath` draws `Breath::GetBreathGlyph`: the glyph of `glyph.num`, else of `glyph.name`, when
  the font has it, else the comma, as `Caesura::GetCaesuraGlyph` does for a caesura. Upstream always drew the comma.
  This is on by default: an MEI `<breath>` with either attribute draws that glyph.
- 2026-12-10: `src/iomusxml.cpp`: the MusicXML importer gives the `harm` it makes from a `<harmony>` or a
  `<figured-bass>`, the `octave` from an `<octave-shift>`, each `pedal` from its `<pedal>` (a stop's included) and
  the `bracketSpan` from a `<bracket>` or a `<principal-voice>` that element's `id` (`SetIDFromNode`, through the
  duplicate check of "MusicXML ids"); none is derived. Upstream gave them generated ids. The stop of an octave
  shift, a bracket or a principal-voice line makes no element, and its id is not used. See "Mark ids" below.
- 2026-12-10: `src/iomusxml.cpp`: the MusicXML importer gives each `arpeg`, `tuplet` and `verse` it makes the `id`
  of the element that makes it, or when it has none an id derived from its `<note>`'s, as for the marks in the lines
  below: an `arpeg`'s from the `<arpeggiate>` or `<non-arpeggiate>` that makes it (one that joins an arpeggio already
  made, on a later note of the chord or on another staff, gives none); a `tuplet`'s from its `<tuplet type="start">`;
  a `verse`'s from its `<lyric>` (its `syl`s keep generated ids). Upstream gave them generated ids. See "Mark ids"
  below.
- 2026-12-10: `src/iomusxml.cpp`: the MusicXML importer gives each `trill`, `mordent`, `turn`, `breath`, `caesura`,
  `bTrem` and `fTrem` it makes the `id` of its mark element, or when it has none an id derived from its `<note>`'s,
  as for articulations (the line below): a trill's from its `<trill-mark>`, or from its start `<wavy-line>` when it
  has no trill mark (MusicXML 4.0 allows no `id` on `<wavy-line>`, so that id is derived); a mordent's from its
  `<mordent>`, `<inverted-mordent>`, `<schleifer>` or `<haydn>`; a turn's from its turn element; a `breath`'s from
  its `<breath-mark>` and a `caesura`'s from its `<caesura>`; a `bTrem`'s or `fTrem`'s from its `<tremolo>` (the
  start, for an `fTrem`). Upstream gave them generated ids. See "Mark ids" below.
- 2026-12-10: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer gives each `artic` it makes from
  `<articulations>` or `<technical>`, and each `fing` it makes from `<fingering>`, the mark element's `id`, or when
  it has none an id derived from its `<note>`'s: `<note id>.<element name>`, with `.<n>` for the n-th element of that
  name in the note and `.tenuto` on the tenuto half of a `detached-legato` (`MusicXmlInput::SetMarkID`, through the
  duplicate check of "MusicXML ids"). Upstream gave them generated ids. The marks of a note without an id keep
  generated ids. See "Mark ids" below.
- 2026-12-10: release `folio-6.4.1.9`, built with `bash folio/build.sh 9` from the commit that adds this line. New
  in it: the changes dated 2026-12-09 below; those dated 2026-12-08 and 2026-12-06 shipped in `folio-6.4.1.8` and
  earlier releases.
- 2026-12-09: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/doc.h`, `src/doc.cpp`, `src/toolkit.cpp`,
  `include/vrv/runningelement.h`, `src/runningelement.cpp`: new options `pageNumbers` (default `none`),
  `pageNumbersFirst` (default false) and `runningHead` (default empty). `Doc::GenerateFolioRunningElements`, called
  by `Toolkit::LoadData` after `GenerateHeader`, adds to the score's encoded header or footer the page number, at one
  of six places, from page 2 on (and on page 1 too with `pageNumbersFirst`), drawn by upstream's
  `RunningElement::AddPageNum`, which now returns the `rend` it adds; and the running head (the new
  `RunningElement::AddRunningHead`) at the top center of the header from page 2 on. Each gets a fixed id, and an area
  it adds to gets an empty `first` element when it has none, so that page 1 does not draw them. Upstream numbered
  pages only under `header` `auto`, in a score with no header of its own, and had no running head. With the defaults
  nothing is added. See "Page numbers and running head (`pageNumbers`, `pageNumbersFirst`, `runningHead`)" below.
- 2026-12-09: `src/iomusxml.cpp`: the MusicXML importer gives the `rend` it makes from a page-1 `<credit-words>` that
  element's `font-size` as its size in points when it is a decimal number above 0, and its `id` (through the
  duplicate check of "MusicXML ids"); it splits the text at line breaks into lines with an `lb` between them, dropping
  a carriage return that ends a line; and it gives the page footer made from credits `func="first"`, so page 1 draws
  it. Upstream ignored `font-size` and the id, drew the text as one line, and made the footer with no `func`, which no
  page draws unless `usePgFooterForAll` is set (and then every page does). See "Credits (`<credit>`)" below.
- 2026-12-08: release `folio-6.4.1.8`, built with `bash folio/build.sh 8` from the commit that adds this line. New
  in it: the changes dated 2026-12-08 below; those dated 2026-12-06 shipped in `folio-6.4.1.7` and earlier releases.
- 2026-12-08: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/measure.h`, `src/measure.cpp`,
  `include/vrv/system.h`, `src/system.cpp`, `src/alignfunctor.cpp`, `src/calcalignmentxposfunctor.cpp`,
  `src/justifyfunctor.cpp`, `src/view_page.cpp`: new option `svgLayoutData` (default false). With it on, the SVG
  gives each measure its natural, layout, spaced, fixed and header widths, and each system its justification ratio,
  whether it was justified, and the estimated ratio applied to its duration spaces with the room and limit it was
  estimated from, as `data-*` attributes. `AlignMeasuresFunctor` records the measure's widths before justification,
  `Measure::CacheXRel` keeps the natural width of the layout the cast-off fills systems from (reset with the cached
  width), `CalcAlignmentXPosFunctor` records the estimate it applies, `JustifyXFunctor` the ratio it applies, and
  `DrawMeasure` and `DrawSystem` write them; upstream recorded and wrote none of these. Nothing changes the layout:
  with the option off, the SVG is as upstream. See "SVG layout data (`svgLayoutData`)" below.
- 2026-12-08: `include/vrv/castofffunctor.h`, `src/castofffunctor.cpp`: comments only. The comment on
  `CastOffSystemsFunctor::m_runFirstElement` names the pending elements a run's first element can be, and the comment
  on the moved run says that its `m_leftoverSystem = NULL` is defensive: every path reaches it with no leftover
  system.
- 2026-12-08: `include/vrv/castofffunctor.h`, `src/castofffunctor.cpp`: with `breaks` `smart`,
  `CastOffSystemsFunctor` starts no system inside a run of kept measures: a run that would overflow its system moves,
  whole, to a new system, and a run that already starts a system stays on it and is compressed; upstream had no
  kept measures. No change for a score without them, or with another `breaks`. See "Keep together
  (`new-system="no"`)" below.
- 2026-12-08: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, `include/vrv/measure.h`, `src/measure.cpp`: the
  MusicXML importer reads a `<print>`'s `new-system`, `new-page` and `measure-numbering` from the first part it
  reads (the first in the part list), and `<print new-system="no">` without `new-page="yes"` keeps the measure on
  the same system as the measure before it (`Measure::IsKeptWithPrevious`, not an MEI attribute); upstream read
  `<print>` from the first `<part>` in the document and ignored `new-system="no"`. See "Keep together
  (`new-system="no"`)" below.
- 2026-12-06: `include/vrv/slur.h`, `src/slur.cpp`, `src/adjustslursfunctor.cpp`, `src/resetfunctor.cpp`: a slur
  parses its `@bezier` once and keeps the result until its data is reset (`Slur::ResetBezierControls`, from
  `Slur::Reset` and `ResetDataFunctor`), or `@bezier` changes, so a malformed `@bezier` is reported once per load,
  not on every layout. `Slur::GetBezierControls` reports it; `AdjustSlurFromBezier` no longer does. See
  "MusicXML slur shape" below.
- 2026-12-06: `include/vrv/verticalaligner.h`, `src/verticalaligner.cpp`, `src/justifyfunctor.cpp`: a staff distance
  set for one system (`System::GetEncodedStaffDistance`) is that staff's spacing in that system, in place of the
  score's `staffDef@spacing` and the `spacingStaff` option; content that needs more room still gets it. Vertical
  justification gives no share to a distance set for one system, so it stays as set. No change without one. See
  "MusicXML system and staff distances" below.
- 2026-12-06: `include/vrv/system.h`, `src/system.cpp`, `include/vrv/alignfunctor.h`, `src/alignfunctor.cpp`:
  `AlignSystemsFunctor` places a system that has a system distance (`scoreDef@spacing.system` in the system, else
  the score's, unless the `spacingSystem` option is set) so that the bottom line of the previous system's last
  staff and the top line of its first staff are that far apart, or further where content would overlap. Upstream
  never read `scoreDef@spacing.system` in the layout (`System::GetMinimumSystemSpacing`, which reads it, has no
  caller): it spaced systems by the `spacingSystem` option alone. So the fork gives `spacing.system` a meaning; it
  does not change an existing one. No change for a score without `spacing.system`. See "MusicXML system and staff
  distances" below.
- 2026-12-06: `include/vrv/scoredef.h`, `src/scoredef.cpp`, `src/castofffunctor.cpp`: a scoreDef that sets only
  system and staff distances (`ScoreDef::SetsDistancesOnly`) leaves the width the cast-off keeps for the next
  system's header as it was. No change for other scoreDefs.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer reads `<system-distance>` and
  `<staff-distance>` (tenths): from `<defaults>` as the score's `scoreDef@spacing.system` and `staffDef@spacing`,
  and from a measure's `<print>`, in every part, as a `scoreDef` holding only those values just before the
  measure (vu, tenths / 5); upstream ignored them. See "MusicXML system and staff distances" below.
- 2026-12-06: `src/alignfunctor.cpp`: comment only. The comment on the encoded width in
  `AlignMeasuresFunctor::VisitMeasure` says what the code does: it runs on every alignment pass, scaling
  alignments laid out afresh and leaving those it already scaled; it said that setting the width again changes
  nothing.
- 2026-12-06: `src/view_control.cpp`: `View::DrawHairpin` moves a hairpin end that it placed at a linked dynamic
  or hairpin (`p < f`) by the hairpin's `startho` or `endho`. Upstream placed the end at the linked element's edge
  after the offset was added, so the offset did not move that end. No change without `startho`/`endho`. See
  "MusicXML offsets" below.
- 2026-12-06: `include/vrv/options.h`, `src/options.cpp`, `include/vrv/castofffunctor.h`,
  `src/castofffunctor.cpp`, `src/doc.cpp`: new option `breaksSmartPb` (default false). With `breaks` `smart` and
  the option on, every encoded `pb` ends its system and starts a new page; between them the cast-off breaks pages
  as before. With the option off, smart breaks are as upstream. See "Smart page breaks (breaksSmartPb)" below.
- 2026-12-06: `include/vrv/slur.h`, `src/slur.cpp`, `include/vrv/adjustslursfunctor.h`,
  `src/adjustslursfunctor.cpp`, `include/vrv/view.h`, `src/view.cpp`, `src/view_slur.cpp`: a slur with
  `@bezier` ("c1x c1y c2x c2y", vu) takes those control points, relative to its end points, once its end points
  are placed, and skips the engine's later slur adjustments; its control points move with its end points when its
  `startho`/`startvo`/`endho`/`endvo` move them. Upstream did not use `@bezier`. No change without it. See
  "MusicXML slur shape" below.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer reads `bezier-x` and
  `bezier-y` (tenths) on a slur's start and stop as MEI `slur@bezier` (vu, tenths / 5); upstream ignored them.
  See "MusicXML slur shape" below.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/measure.h`, `src/measure.cpp`, `include/vrv/horizontalaligner.h`,
  `src/horizontalaligner.cpp`, `src/alignfunctor.cpp`, `src/iomei.cpp`: the MusicXML importer reads
  `<measure width>` (tenths) as MEI `measure@width` (vu, tenths / 5), from the first part that has one, and the
  layout gives the measure that width between its barlines (its justifiable width); upstream ignored it. The MEI
  reader and writer read and write `measure@width` (upstream kept it as an attribute it does not use), so an MEI
  measure with a width is laid out at it too. See "MusicXML measure width" below.
- 2026-12-06: `src/iomusxml.cpp`: a beamed chord gets no stem length from its `default-y` values. The beam sets
  its stems, and with a `stem.len` Verovio skipped the chord's tremolo-slash adjustment (`Stem::AdjustSlashes`),
  so the beam of beamed chords with tremolo slashes was drawn too close to the heads. See "MusicXML stem length"
  below.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer gives a chord the stem length
  set by its notes' `default-y` and its `<stem default-y>` (`stem.len`, measured from the chord's tip note) when
  the chord is complete; upstream read a stem length for a single note only, so a chord kept the engraver's
  length. See "MusicXML stem length" below.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: when Verovio draws one `<words>` in two elements (a
  `dynam` and a `tempo`), the first takes its id and the importer logs that the second keeps a generated id as
  information; it logged a warning that the id was "already used", as for MusicXML that repeats an id, which
  still gets the warning.
- 2026-12-06: `src/iomusxml.cpp`: the vertical grouping key `vgrp` the MusicXML importer gives a `dir`, `dynam`,
  `hairpin` or `pedal` comes from `default-y` alone; upstream added `relative-y`, so an element moved by hand left
  the group it is lined up with. The moved element is still lined up with its group and then drawn moved by its
  `vo`. No change without `relative-y`.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer reads `relative-x` and
  `relative-y` (tenths) as MEI offsets (vu, tenths / 5): `ho`/`vo` on the `dir`, `dynam`, `reh` and `tempo` made
  from words, dynamics (in a direction or in notations), rehearsal and metronome marks; `startho` and `vo` from a
  start wedge and `endho` from a stop wedge; `startho`/`startvo` and `endho`/`endvo` from slur starts and stops,
  including a stop that comes before its start; `ho` from a note's `relative-x`. Upstream ignored them. See
  "MusicXML offsets" below.
- 2026-12-06: `src/iomusxml.cpp`: multimetric MusicXML (a measure with `non-controlling="yes"`) fails the
  import with the same logged error, so `loadData` returns false; upstream called `exit(1)`, which ended the
  process, or in WebAssembly threw out of the module in the middle of the import.
- 2026-12-06: `src/iomusxml.cpp`, `include/vrv/iomusxml.h`: the MusicXML importer gives the `dir`, `dynam`,
  `reh` and `tempo` it makes from a `<direction>` the `id` of the `<words>`, `<dynamics>`, `<rehearsal>` or
  `<metronome>` they come from (upstream dropped those ids), and never gives one id to two elements; see
  "MusicXML ids" below.
- 2026-12-06: `src/view_control.cpp`: `View::DrawTextEnclosure` moves a text enclosure (the box or circle around
  a rehearsal mark, dynamic, tempo, direction, fingering or harmony) by its element's `ho`/`vo`, as the text
  already was; upstream drew the enclosure at the un-moved position. No change without an offset.

## Files

| File | Purpose |
|---|---|
| `folio/build.sh` | Builds the npm package in Docker. |
| `folio/emsdk.version` | The Emscripten Docker image, pinned by version tag and digest. |
| `folio/npm-package-lock.json` | Exact versions of the npm build tools (rollup, TypeScript) for `emscripten/npm`. |
| `folio/.gitattributes` | Keeps `*.sh` files LF on every checkout. |
| `folio/.gitignore` | Ignores `folio/dist/`, the build output. |

## MusicXML ids

Folio finds what it drew by id, so the importer keeps the ids MusicXML 4.0 puts on direction children. How the
fork's importer (`MusicXmlInput::SetIDFromNode(s)` in `src/iomusxml.cpp`) assigns them:

- **Which children keep their ids.** Exactly these direction children: `<words id>` becomes the `dir`'s id,
  `<dynamics id>` the `dynam`'s, `<rehearsal id>` the `reh`'s, `<metronome id>` the `tempo`'s, the `id` of a
  start `<wedge>` (`crescendo` or `diminuendo`) the `hairpin`'s, `<coda id>` or `<segno id>` the `repeatMark`'s
  (when the direction has no words), and the `id` of an `<octave-shift>`, `<pedal>`, `<bracket>` or
  `<principal-voice>` the line's or pedal's, as "Mark ids" below lists (a stop's is not used, but a pedal stop's).
  A `<symbol>`, `<coda>` or `<segno>` drawn in a `dir` together with words can give the `dir` its id under the
  merged-children rule below. Outside directions, `<notations><dynamics id>` becomes its `dynam`'s id, and
  `<harmony id>` and `<figured-bass id>` their `harm`'s. Wedge, coda, segno and notation dynamics ids were already
  kept upstream; they now go through the same duplicate check. (Notes, rests, fermatas, slurs, ties, glissandi,
  accidentals, measures, beams, clefs, key signatures, time signatures and parts keep their ids as upstream, outside
  the duplicate check: see rule 6 of "Mark ids". The marks written in a note keep theirs, or take one derived from the
  note's, as "Mark ids" below says.)
- **Other direction children that make no element.** `<dashes>` and a `<bracket>` read as an extender (an extender
  line on a `dir` or `dynam`; such a bracket is the first child of the `<direction-type>` after the words or
  dynamics), a stop or `continue` `<wedge>`, and a `<pedal type="continue">` make no element of their own, so their
  ids are not used. Every other direction child is either not imported or drawn without its id.
- **Merged children: the first child wins.** Verovio draws some directions with several `<direction-type>`
  children as one element: words and dynamics become one `dynam` (and words starting "cresc", "dim" or "decresc"
  become a `dynam` too); words and a metronome become one `tempo`. That element takes the id of the first of
  those children, in document order, that has an id. The other children's ids are not used, so nothing in the
  drawing carries them. Children that Verovio draws as separate elements (words and a wedge, for example) each
  keep their own id.
- **No direction-child id twice.** Among the elements made from direction children, an id is given to one element
  only. Credits and the elements of "Mark ids" (marks, chord symbols, figured bass) share the check, so no two of all
  these elements are given one id. The check does not compare against ids on notes, slurs, measures or other
  elements, so invalid MusicXML that repeats one of those ids on a direction child or a mark still gives two
  elements that id; Folio's own files never repeat an id. When a child's id is already taken, the next child with an
  unused id gives the id; if there is none, the element keeps a generated id. If the id was taken by another child
  (invalid MusicXML that repeats an id), the importer logs a warning. If it was taken by the same child, drawn in two
  elements (words with dynamics and a metronome, which Verovio puts both in a `dynam` and in a `tempo`), the input is
  valid: the `dynam`, made first, has the id, and the importer only logs it as information.
- **The `<direction>`'s own id is not used.** One direction can produce several elements, so its id would be
  ambiguous. Put the id on the child.
- **Only the first `<direction-type>` is read for rehearsal, pedal, coda, segno and octave shift.** Upstream
  reads these (and brackets and principal-voice lines) from the direction's first `<direction-type>` only; one in
  a later `<direction-type>` is not imported at all, so neither it nor its id appears. Words, dynamics, metronome
  and wedge are read from every `<direction-type>`. The fork does not change this, but for one case: with
  `markFixes`, a `<pedal>` is read from any `<direction-type>` (see "Mark corrections (`markFixes`)"), so the pedal
  of a worded pedal line, which Folio's reader writes after the line's `<words>` in one `<direction>`, is imported.
  Otherwise Folio writes one `<direction>` per drawn object, with the object's id on its child.

## Mark ids

Folio finds the marks it drew by id too, but MusicXML 4.0 allows no `id` on most of the elements that write a note's
marks: every child of `<articulations>` and `<technical>`, and every child of `<ornaments>` but `<accidental-mark>`.
So the importer (`MusicXmlInput::SetMarkID` in `src/iomusxml.cpp`) gives the element it makes for such a mark the
mark element's `id` when it has one, and otherwise an id derived from its note's. It does the same for the arpeggios,
tuplets and lyrics written in a note, whose elements MusicXML 4.0 does allow an `id`. Folio's Composer will find a
mark by computing the same string, so the rule is exact:

1. A mark element with an `id` attribute keeps it (through the duplicate check of "MusicXML ids"). Otherwise:
2. its id is `<base>.<element>`, where `<base>` is the `id` of the `<note>` the mark is written in (a rest's `<note>`
   too) and `<element>` the mark element's name (`staccato`, `up-bow`, `fingering`, `tuplet`, `lyric`, …). Verovio
   draws the marks of a chord's first note on the `chord`, and a later note's on that note; either way, the base is
   the `<note>` the mark is written in;
3. then `.<n>` when it is the n-th element of that name, n ≥ 2, among that `<note>`'s descendants in document order
   (every `<notations>`, hidden ones included, and its `<lyric>`s): `n12.fingering`, `n12.fingering.2`. Stops count
   too: a `<wavy-line type="stop">` or `<tuplet type="stop">` written before a start on the same note shifts the
   start's ordinal;
4. the tenuto half of a `detached-legato` adds `.tenuto` after any ordinal: `n12.detached-legato.2.tenuto`. A kept
   id takes the suffix too (`x`, `x.tenuto`);
5. a `<note>` without an `id` gives no derived id: its marks keep generated ids;
6. a derived id already given through the importer's duplicate check (direction children, credits, marks, chord
   symbols and figured bass share it) keeps a generated id, and the importer logs a warning that the id "is already
   used". The check does not cover the ids the importer keeps outside it, which are exactly these: notes, rests,
   fermatas, slurs, ties, glissandi and accidentals (see "MusicXML ids"); measures (`iomusxml.cpp:2157`), beams
   (`:5041`), clefs (`:5109`), key signatures (`:5158`) and time signatures (`:2031`, `:2048`); and parts, whose id
   goes to the part's `staffGrp`, or to its `staffDef` when it has one staff (`:1407`, `:1853`).

`.` is valid in an XML id and never appears in the ids Folio generates (`folio-note-…`, `folio-mark-…` and others)
or in those Verovio generates (a letter and base-36 digits), so a derived id cannot equal a generated one.

Chord symbols (`<harmony>`), figured bass (`<figured-bass>`) and the lines and pedals written in a `<direction>`
(`<octave-shift>`, `<pedal>`, `<bracket>`, `<principal-voice>`) are not marks of a note, and MusicXML 4.0 allows an
`id` on each. The importer keeps it (`SetIDFromNode`, through the same duplicate check) and never derives one:
without an `id`, or with one already given, the element keeps a generated id. A line's stop makes no element, so its
id is not used; a pedal's stop is a `pedal` of its own and keeps its id.

| MusicXML element | Drawn as | Its id |
|---|---|---|
| A child of `<articulations>` that Verovio draws as an articulation: `accent`, `strong-accent`, `soft-accent`, `staccato`, `staccatissimo`, `spiccato`, `tenuto`, `doit`, `falloff`, `plop`, `scoop`, and with `markFixes` `stress` and `unstress` (see "Mark corrections (`markFixes`)") | `artic`, in the note or rest (or the chord, for a chord's first note) | Kept or derived |
| `<detached-legato>` | Two `artic`s, a staccato and a tenuto | The staccato's kept or derived; the tenuto's the same plus `.tenuto` |
| A child of `<technical>` but `<fingering>`, `<string>`, `<fret>` and `<thumb-position>`: `up-bow`, `down-bow`, `harmonic`, `open-string`, `stopped`, `snap-pizzicato`, … | `artic` with `type="technical"`, as for articulations | Kept or derived |
| `<fingering>` | `fing`, one per element | Kept or derived |
| `<string>`, with `markFixes`, on a staff that is not tablature (see "Mark corrections (`markFixes`)") | `fing` holding the number in a circled `rend`, one per element | Kept or derived: `n12.string`. Without `markFixes`, on a tablature staff, with no number, or beside a `<fret>` in its `<technical>`, it makes no element and gives none |
| `<trill-mark>` | `trill`, with its line when the note also starts a `<wavy-line>` | Kept or derived |
| A start `<wavy-line>` on a note with no `<trill-mark>` | `trill` drawn as its line alone | Kept or derived: `n12.wavy-line`. MusicXML 4.0 allows no `id` on `<wavy-line>`, so in valid MusicXML it is derived. A stop `<wavy-line>`, and a start on a note with a trill mark, give none |
| `<mordent>`, `<inverted-mordent>` | `mordent` | Kept or derived |
| `<schleifer>`, `<haydn>` | `mordent` drawing that ornament's glyph | Kept or derived |
| `<turn>`, `<inverted-turn>`, `<delayed-turn>`, `<delayed-inverted-turn>`, `<vertical-turn>`, `<inverted-vertical-turn>` | `turn` | Kept or derived |
| `<breath-mark>` | `breath` | Kept or derived |
| `<caesura>` | `caesura` | Kept or derived |
| `<tremolo>` of type `single` (the default) or `unmeasured` | `bTrem` holding the note, or the chord, for a chord's first note | Kept or derived; a later chord note's gives none |
| `<tremolo type="start">` | `fTrem` holding this note (or chord) and the next | Kept or derived; a later chord note's, and the stop's, give none |
| `<arpeggiate>`, `<non-arpeggiate>` | `arpeg` (with `order="nonarp"`, drawn as a bracket, for `<non-arpeggiate>`), on the note, or the chord for a chord's first note; the notes and chords of the part's measure with an `<arpeggiate>` or `<non-arpeggiate>` of the same `number` at the same onset (a grace note takes its main note's onset), on any staff, join it | Kept or derived, from the first of them read, which makes the `arpeg`. The ids of the later ones, on a chord's later notes or on another staff's notes (a cross-staff arpeggio), are not used |
| `<tuplet type="start">` | `tuplet` holding the notes from this one to the note whose `<tuplet type="stop">` closes it. The next stop of any `number` closes it, unless a tuplet that started later is still open: a note's stop closes the last tuplet still open in its layer | Kept or derived: `n12.tuplet`. Of two starts on one note (nested tuplets that begin together), only the first makes a `tuplet`, and the second gives none. A later chord note's, and the stop's, give none |
| `<lyric>` with a `<text>` | `verse` of the note, or of the chord for a chord's first note (where a chord's lyrics are written: they go on the chord's `verse`, as upstream); its `syl`s keep generated ids | Kept or derived: `n12.lyric`, then `n12.lyric.2` for the note's second `<lyric>`. A `<lyric>` without `<text>`, or on a rest, makes no `verse` and gives none, though it counts for the ordinal. The empty `verse` the importer adds to the next note to end an extender (`<extend type="stop">`) keeps a generated id |
| `<harmony>` | `harm` holding the chord symbol's text | Kept |
| `<figured-bass>` | `harm` holding an `fb`; one with `print-object="no"`, or with no figure with text, makes none, such as one that only continues an extender. A figure's text is its number and the prefix and suffix Verovio draws, in parentheses when the `<figured-bass>` has `parentheses="yes"` | Kept |
| An `<octave-shift>` that is not a stop (`up`, `down`; upstream also makes one from `continue`) | `octave` | Kept; the stop's gives none |
| A `<pedal>` that is not `continue` (`start`, `stop`, `change`, `sostenuto`, …) | `pedal`, one per element: a sign, or with `line="yes"` the line (with `markFixes` and `sign="yes"`, Ped. and the line), drawn by the start (its stop draws nothing) | Kept, each its own: a stop's too |
| A `<bracket>` that is not a stop (`start`; upstream also makes one from `continue`) | `bracketSpan` | Kept; the stop's gives none |
| A `<principal-voice>` that is not a stop | `bracketSpan` with `type="principal-voice"`. No Hauptstimme or Nebenstimme sign is drawn: at most a bare hook at each end, and no line | Kept; the stop's gives none |

**What the importer reads of a note's marks** (upstream; the fork changes it only with `markFixes`, where noted). A
note's marks are read from the note's first `<notations>` that does not have `print-object="no"`, but for the reads of
tuplets, tremolo starts, accidental marks, slurs and ties below; marks in any other `<notations>` are not imported,
though they count for ordinals (rule 3). Of that `<notations>`, only the first breath mark, caesura, mordent
(`<mordent>` or `<inverted-mordent>`), turn and trill mark are read, and likewise only the first `<schleifer>` or
`<haydn>`, the first start and the first stop `<wavy-line>`, the first `<tremolo>`, and the first `<arpeggiate>` or
`<non-arpeggiate>`. Six reads look at every `<notations>` of the note, hidden ones included: the first
`<tuplet type="start">`; the first `<tuplet type="stop">` (a tuplet whose start is in a hidden `<notations>` is
imported, with its number and bracket hidden, and that start gives its id); `<tremolo type="start">`, which keeps its
note from starting a beam even when it is not the `<tremolo>` read above, though only that one makes an `fTrem`; every
`<accidental-mark>`, each added to the note as an accidental (`iomusxml.cpp:3518`; with `markFixes`, but for those of
the `<notations>` a mordent is read from, which are the mordent's only: see "Mark corrections (`markFixes`)"); every
`<slur>` (`:3925`); and every `<tied>` (`:5049`). Lyrics are not in `<notations>`: each `<lyric>` with a `<text>` on a
note (not a rest) makes a `verse`, a hidden one (`print-object="no"`) too, which draws no text but takes its id. Folio
writes a note's marks in one `<notations>`, with at most one breath mark, caesura, mordent, turn and trill mark.

## MusicXML offsets

Folio stores a hand adjustment as MusicXML `relative-x`/`relative-y`: a distance in tenths (10 tenths = 1 staff
space) from where the engraver would put the object. The fork's importer reads them as the MEI offsets Verovio
already draws, in vu (half a staff space, so vu = tenths / 5); y is up in both. The helpers are
`MusicXmlInput::ReadTenths`, `SetOffsetsFromNode(s)`, `SetSlurStartOffsets`/`SetSlurEndOffsets` and
`SetHairpinStartOffsets`/`SetHairpinEndOffsets` in `src/iomusxml.cpp`.

| MusicXML | MEI element | relative-x | relative-y |
|---|---|---|---|
| `<words>` (a direction drawn as a `dir`) | `dir` | `ho` | `vo` |
| `<dynamics>`, in a `<direction>` or in `<notations>` | `dynam` | `ho` | `vo` |
| A `<dashes type="stop">`, or a `<bracket type="stop">`, that closes a word's or dynamic's dashes | the `dir` or `dynam` the words make | `endho` of every one it closes (the end of its dashes moves; see "How a stop is paired with its start", Dashes) | not read |
| `<rehearsal>` | `reh` | `ho` | `vo` (its box or circle moves with it) |
| `<metronome>` (and words drawn in the same `tempo`) | `tempo` | `ho` | `vo` |
| `<wedge>` that starts a hairpin | `hairpin` | `startho` (the start end moves) | `vo` (the whole hairpin moves) |
| `<wedge type="stop">` | the same `hairpin` | `endho` (the stop end moves) | not read |
| `<slur type="start">` | `slur` | `startho` | `startvo` |
| `<slur type="stop">` | the same `slur` | `endho` | `endvo` |
| `<tied type="start">` | `tie` | `startho` | `startvo` (the control points follow, as a slur's) |
| `<tied type="stop">`, matched at once or at the end of its measure | the `tie` it closes | `endho` | `endvo` |
| `<tied type="let-ring">` | `lv` | not read | not read |
| `<note>` (not a rest) | `note` | `ho` (head, stem and accidentals move) | not read |
| A child of `<articulations>` drawn as an articulation, and a child of `<technical>` drawn as one (`up-bow`, …; see "Mark ids") | `artic`; both of a `<detached-legato>`'s | `ho` | `vo` |
| `<fermata>`, of a note, a rest or a barline | `fermata` | `ho` | `vo` |
| `<breath-mark>`, `<caesura>` | `breath`, `caesura` | `ho` | `vo` |
| `<trill-mark>` | `trill` | `ho` (its line, if any, starts at the moved mark: see below) | `vo` (its line moves with it) |
| `<mordent>`, `<inverted-mordent>`, `<schleifer>`, `<haydn>` | `mordent` | `ho` | `vo` |
| `<turn>`, `<inverted-turn>`, `<delayed-turn>`, `<delayed-inverted-turn>`, `<vertical-turn>`, `<inverted-vertical-turn>` | `turn` | `ho` | `vo` |
| `<fingering>`; `<string>`, which makes a `fing` only with `markFixes` (see "Mark corrections (`markFixes`)") | `fing` | `ho` | `vo` |
| `<arpeggiate>`, **with `markFixes` only** (see "Mark corrections (`markFixes`)"): the one that makes the `arpeg`, the first read (see "Mark ids"); those that join it give none | `arpeg` | `ho` | `vo` |
| `<non-arpeggiate>`, with or without `markFixes` (see "Mark corrections (`markFixes`)") | `arpeg` drawn as a bracket | not read | not read |
| `<harmony>` | `harm` | `ho` | `vo` |
| `<figured-bass>` | `harm` holding its `fb` | `ho` | `vo` (its extender: see below) |
| `<pedal>` without `line="yes"`, drawn as a sign (Ped., a star) | `pedal` | `ho` | `vo` |
| `<segno>`, `<coda>`, in a `<direction>` without `<words>` (with words, they are drawn in the words' `dir`) | `repeatMark` | `ho` | `vo` |
| `<lyric>` | each `syl` of its `verse` | `ho` (not its hyphen or extender: see below) | `vo` |
| `<octave-shift>`: a start (not `stop`), and a stop | `octave` | start: `startho` (its number and the line's start move); stop: `endho` (the line's end and its hook move), given to every line the stop closes (each octave still open on its staff, or with its `number`) | start: `vo` (its number, line and hook move together); stop: not read |
| `<bracket>`: a start (not `stop`), and a stop | `bracketSpan` | start: `startho` (its start hook and the line's start move); stop: `endho` (its end hook and the line's end move), given to every line the stop closes (the earliest bracket or principal-voice line still open) | start: `vo` (its line and hooks); stop: not read |
| `<principal-voice>`: a start (not `stop`), and a stop (no sign is drawn: see "Mark ids") | `bracketSpan` | start: `startho` (its start hook moves); stop: `endho` (its end hook moves), given to every line the stop closes (the earliest bracket or principal-voice line still open) | start: `vo` (its hooks); stop: not read |
| `<pedal line="yes">` that starts a line (`type="start"` or `"sostenuto"`) | `pedal` | `startho` (the line's start, and a `pedline`'s sign with it) | `vo` (the line, and a `pedline`'s sign with it) |
| `<pedal line="yes">` that does not start one (`type="stop"` or `"change"`) | its own `pedal`, which draws no line | `ho`, which the line it ends takes as its `endho`, so that line's end moves (see "How a stop is paired with its start", Pedal lines); with `markFixes`, a change that starts the next piece also takes it as that piece's `startho`, so its notch moves whole, and a change written `sign="yes"` that starts none draws its star and Ped. moved by it | not read |
| `<glissando type="start">`, `<slide type="start">` | `gliss` | `startho` (the start end alone; the angle, and each end's clearance from its note and from an accidental, come from the ends as laid out, before the offsets: see "Start and end offsets in MEI") | `startvo` (the start end alone) |
| `<glissando type="stop">`, `<slide type="stop">` | the `gliss` it closes | `endho` (the stop end alone) | `endvo` (the stop end alone) |
| `<wavy-line type="start">` | `trill` | `startho` (the line's start), with or without a `<trill-mark>` | `vo` on a note with no `<trill-mark>` (with one, the mark's `relative-y` places both) |
| `<wavy-line type="stop">` | each `trill` whose line it closes | `endho` (the line's end) | not read |

- **Only `relative-x`/`relative-y`.** `default-x`/`default-y` are positions from the measure or staff, not
  offsets from the engraver's position, so they are not read as offsets. `default-y` only feeds the key `vgrp`
  that lines directions up vertically, and since `relative-y` no longer feeds it (see the change log), moving a
  direction by hand keeps it in its group: Verovio lines the group up, then draws the moved element by its `vo`.
- **Hairpins.** Verovio does not draw a hairpin's `ho`, and `startvo`/`endvo` would tilt it, so a start wedge's
  `relative-y` becomes `vo` and moves the whole hairpin; a stop wedge's `relative-y` is ignored. A hairpin end
  attached to a dynamic (Verovio links a hairpin end to a dynamic that starts at the same time on the same staff,
  as in `p < f`, or to another hairpin that ends or starts there) is placed at that element's edge by
  `View::DrawHairpin` (`src/view_control.cpp`). That replaces the end's x after `startho` or `endho` was added to
  it, so the fork adds the offset again to an end placed that way: `startho` and `endho` move a linked end from
  the linked element's edge, as they move an end that is not linked. (When the placed hairpin would be shorter than
  2 vu, Verovio does not place its ends, and they keep the offsets already added.) `vo` still moves the whole
  hairpin.
- **Offsets are drawn, not laid out.** Verovio adds them when it draws: nothing makes room for a moved object and
  its bounding box (`ElementBox`, `getElementsAtTime`) stays where the engraver put it. Beams, ties and slurs do not
  follow a moved note. A note in a chord moves alone (a chord has no offsets).
- **Merged directions: for each attribute, the first child that has it wins.** When Verovio draws several
  `<direction-type>` children as one element (words and dynamics as one `dynam`, words and a metronome as one
  `tempo`; see "MusicXML ids"), the element takes its `relative-x` from the first of those children, in document
  order, that has a `relative-x`, and its `relative-y` from the first that has a `relative-y`. The two can come from
  different children. Words drawn in both a `dynam` and a `tempo` give their offsets to both. Children drawn as
  separate elements (words and a wedge) each give their own.
- **A trill mark gives both offsets, and its line starts at the moved mark.** A `<trill-mark>`'s `relative-x` and
  `relative-y` become its `trill`'s `ho` and `vo`, with or without a line. `View::DrawTrill` draws the mark moved by
  both, and `View::DrawTrillExtension` starts the line at the moved mark (on the system where the line starts) and
  draws it moved by `vo`, so the mark and its line move together. A wavy line's start gives `relative-x` to the line's
  start (`startho`), with or without a trill mark, so with one the line's start moves by both; its `relative-y` becomes
  the `vo` only on a note with no trill mark (with one, the mark's `relative-y` places both). Its stop gives
  `relative-x` to the line's end (`endho`) of each trill line it closes; its `relative-y` is not read. A line's length
  changes in whole glyphs: Verovio draws a wavy line as whole glyphs from its start (`View::DrawSmuflLine`), so its
  end is the nearest whole glyph to where the offsets put it, and a line whose end is moved before its start draws no
  glyph.
- **Offsets on lines.** The table above gives the horizontal offset at each end. A normal line takes
  its vertical position from its start. Glissandi, slides and ties have independent vertical offsets.
  A change in a line pedal moves its notch as a whole when `markFixes` is enabled.
- **Offsets that leave a connector behind.** A lyric's `relative-x` moves its syllable but not its hyphen or
  extender, which Verovio moves by the syllable's `vo` only (`View::DrawSylConnector`, `view_control.cpp:1400`); its
  `relative-y` moves both. A lyric's verse label, a verse number at the start of its `<text>` that the importer makes
  a `label` of the `verse` (`iomusxml.cpp:3817-3848`), follows neither offset: `View::DrawLyricElement` draws it where
  the verse is, with no offset (`view_element.cpp:2034-2079`), so a moved syllable leaves its number behind. A
  figured bass's extender (`View::DrawFConnector`, `view_control.cpp:1342`) follows neither offset: the offsets are
  the `harm`'s, and the extender is drawn for the figure, which has none.
- **Other offsets.** Rests, tuplets, tremolos and other elements absent from the table ignore
  `relative-x` and `relative-y`. A pedal's `vgrp` grouping uses only `default-y`, so its vertical
  offset moves the drawing without changing its group.

**Start and end offsets in MEI.** An `octave`, `bracketSpan`, `pedal`, `gliss`, `trill`, `dir` and `dynam` read and
write `startho`, `endho`, `startvo` and `endvo` in MEI, as a `hairpin` does, and draw `startho` and `endho`:
`View::DrawTimeSpanningElement` moves a line's start by `startho` and its end by `endho`, on the system where that end
is drawn. An octave's number moves with its start and its hook with its end, and each hook of a bracket or pedal line
with the end it is drawn at; a wavy line (a `trill`'s) is drawn in whole glyphs from its start, so it gains or loses
glyphs at its end. A `dir`'s or `dynam`'s dashes start where its text ends (`View::DrawControlElementConnector`), so
its `startho` draws nothing differently and its `endho` moves the end of its dashes, not its text. No level line draws
`startvo` or `endvo` (each is drawn level, moved by `vo`): they are kept and written back. A `gliss` draws all four,
each end by its own: `View::DrawGliss` places the line as upstream does, its angle and each end's clearance from its
note and from an accidental coming from the ends as laid out, and then moves its start by `startho` and `startvo` and
its end by `endho` and `endvo`. Where the line is broken, an end at a break moves by no `ho`: on the first and last
systems it moves by the mean of `startvo` and `endvo`, and on a system between two breaks the piece's start moves by
`startvo` and its end by `endvo` (`View::CalcOffsetSpanningStartY`, `CalcOffsetSpanningEndY`). `vo` then moves both
ends. The
MusicXML importer sets none of the four on these elements yet (see the table above). Not all four are in MEI 5's schema
for every one of these elements: `att.pedal.vis` holds none of them, and `att.octave.vis`, `att.trill.vis`,
`att.dir.vis` and `att.dynam.vis` hold `startho` and `endho` only, so every spanning offset on a `pedal`, and `startvo`
and `endvo` on an `octave`, `trill`, `dir` or `dynam`, are outside it; `att.bracketSpan.vis` and `att.gliss.vis` hold
all four. Verovio reads and writes them all the same, and Folio does not load MEI. A level line's end moved before its
start is drawn at its shortest, never backwards: when a `bracketSpan` or `pedal` has `startho` or `endho`,
`View::DrawBracketSpan` and `View::DrawPedalLine` draw its end at least one staff space after its start.
`View::DrawOctave` already draws a line shorter than half a staff space as its number and hook alone, a wavy line with
no length draws no glyph (`View::DrawSmuflLine`), and dashes with no room draw none. A `gliss` is free at both ends, as
a slur is, and is drawn as stored: nothing holds its end after its start, so an end moved before its start draws the
line back to it, and the start stays where its own offsets put it. On a broken line a piece's end at the break stays
where it is, so a short piece can draw back past it: the last piece, whose `endho` moves its end left by more than the
piece is long, runs back from the break over the clef at its system's start, and the first, whose `startho` moves its
start right past the break end, runs back to that end from beyond it. A wavy `gliss` drawn back is turned over, its
glyphs upside down.

### How a stop is paired with its start

A stop's offsets go to the slur or hairpin its start made, and a stop ends the line its start opened, so the stop
must be paired with the right start. The importer reads parts one after another, each part's measures in order, and
each measure in document order (voices after `<backup>` come later). It pairs them as upstream does:

- **Slurs**, keyed by `number` alone (a missing `number`, or one below 1, is 1); neither the staff nor the voice
  counts. The open and waiting lists are kept for the whole score, not reset per part (valid MusicXML closes every
  slur in its own part).
  - A `<slur type="stop">` closes the **most recently opened** slur with that number that is still open (LIFO),
    whatever its measure. If none is open, the stop **waits**.
  - A `<slur type="start">` first takes the **earliest waiting** stop (FIFO) with that number **in the same
    measure** (the measure at the same position, counted from the start of the part). If there is none, the slur
    opens.
  - A stop that comes before its start is therefore paired only within one measure; its `relative-x`/`relative-y`
    are kept with it and become the slur's `endho`/`endvo` when the start takes it. A stop still waiting at the
    end of the score is dropped with a warning. A slur still open at the end of the score is kept without an end,
    with a warning.
- **Hairpins (wedges)**, keyed by part and `number` (a missing `number`, or one below 1, is 1); neither the staff
  nor the voice counts.
  - A `<wedge type="stop">` closes the **earliest opened** hairpin of its part with that number that is still open
    (FIFO), whatever its measure. If none is open, the stop **waits** until the end of its measure.
  - Every `<wedge>` that is not a stop is read as a start. A `crescendo` or `diminuendo` start first takes the
    **earliest waiting** stop (FIFO) with that number in the same measure of the same part. If there is none, the
    hairpin opens. Any other start (`type="continue"`, or a missing type) makes no hairpin and pairs with nothing,
    and the importer stops reading that `<direction>` there (upstream returns from `ReadMusicXmlDirection`), so its
    later wedges and its octave shift, pedal, principal voice, rehearsal, tempo and sound are not imported.
  - A stop that comes before its start is therefore paired only within its measure; its `relative-x` is kept with
    it and becomes the hairpin's `endho` when the start takes it. A stop that no start takes by the end of its
    measure is dropped without a warning; a hairpin still open at the end of its part is left without an end, with
    a warning.
- **Octave shifts.** The importer reads the first direction type and opens the line on the staff
  of the next note read. A stop takes every open octave line on its staff and any other open line with
  the same number, including in parts already read. The last note read supplies the end. With
  `markFixes`, a span over multiple voices uses its first and last notes in musical time, as described
  in “Octave shifts by time” below.
- **Brackets and principal-voice lines.** A stop of either kind closes the earliest open line of those
  kinds in its part, regardless of number and staff. Open lines are cleared at each part boundary.
- **Dashes** (`iomusxml.cpp:2609-2675`, `:2724-2740`, `:2803-2821`; per part, cleared at `:2129-2135`). Keyed by
  `number` (missing or below 1 is 1) and a staff key; neither the voice nor the placement counts.
  - A direction containing words together with a metronome or a tempo sound produces a `tempo` and
    opens no extender. With dynamics or a dynamics sound the words can also make a `dynam` with
    an extender.
  - A `<dashes>` or `<bracket>` that is the first child of the `<direction-type>` right after the words' or
    dynamics' opens an extender on the `dir` or `dynam` made from them. Its staff key is the direction's `<staff>`
    plus the staves of earlier parts, or, without `<staff>`, the staves of earlier parts (1 in the first part).
  - A `<dashes type="stop">`, or a `<bracket type="stop">`, in a direction's **first** `<direction-type>` closes
    **every** open extender of its part with its number and staff key, ending it at the stop. Its key is its
    `<staff>` plus the staves of earlier parts, or 1 without one. A bracket stop also closes the earliest open
    bracket (`:2573-2587`). An extender still open at the end of its part is left without an end, with a warning.
  - So in any part after the first, a start with `<staff>` and a stop without it do not pair; and once the earlier
    parts hold two or more staves in all (the third of single-staff parts, or any part after a piano), neither do a
    start and a stop both without `<staff>`. Write `<staff>` on both, as Composer does.
  - A `<dashes>` that is not a stop (`start`, `continue` or no `type`) in a direction's first `<direction-type>`, not
    after words, extends instead the latest `dir` or `dynam` of the same measure and placement whose staff is the
    dashes' `<staff>` plus the staves of earlier parts counted twice (upstream adds them twice, `:2646`, `:2657`),
    or, without `<staff>`, 1 plus the staves of earlier parts. With none, it extends nothing. The extender it opens
    takes a stop's key (`:2667`): its `<staff>` plus the staves of earlier parts, or 1 without one.
  - A stop's `relative-x` becomes the `endho` of every `dir` or `dynam` it closes, which moves the end of its dashes
    (a bracket stop's moves the bracket's end too); its `relative-y` is not read. The dashes start where the words are
    drawn, after their own `relative-x` (`View::DrawControlElementConnector`). Verovio spreads the dashes evenly
    between their start and their end, so no dash marks either end: moving an end spaces them all again, and their
    midpoint moves by half as much.
- **Pedal lines** (`preparedatafunctor.cpp:978-1068`, after import). Every `<pedal>` but `continue` in a direction's
  first `<direction-type>` (with `markFixes`, in any; see below) makes a `pedal` (`iomusxml.cpp:2974-3040`), unless
  the `<direction>` also holds a `<wedge>` that is not a stop, `crescendo` or `diminuendo` (any other `type`, such as
  `continue`, or none; see Hairpins); `number` is not read. A stop's timestamp is a tenth of a beat before its place
  (`:3031`).
  - Every pedal with `line="yes"` (start, change or stop) is listed, in score order; at the end of each measure, each
    start (`down`) still listed is ended by the first listed pedal on the same staff that is not a start, and both
    leave the list. The start takes the `ho` of the pedal that ends it (a stop's or change's `relative-x`; see
    "MusicXML offsets") as its `endho`, and the pairing with `markFixes` below copies it the same way.
  - Without `markFixes`, a `change` ends the line it meets and opens none: nothing is drawn from the change to the
    stop. With it, the change starts the next piece (see below).
  - A pedal that is not a start and that no start takes, such as the stop after a change, stays listed. It ends the
    next line that starts on its staff, before that line's start, so that line is not drawn (Verovio warns that it
    "could not be set as running"), and that line's own stop stays listed in turn, so every later line on that staff
    is lost the same way.
  - With `markFixes`, a `line="yes" sign="yes"` pedal (`pedline`; see "Mark corrections (`markFixes`)") pairs the
    same way; a `change` written that way becomes a `pedline` bounce. When it starts the next piece (below) it draws
    no sign; when it does not, it draws a star and Ped., and ends the line.
  - With `markFixes` (`preparedatafunctor.cpp:983-1027`), a pedal that is not a start ends only a start before it in
    the score: one in an earlier measure, or in its own measure with a timestamp no later than its own (when either
    has no timestamp, as MEI with `startid` may, one listed before it). So a stop on the beat a line starts (a tenth
    of a beat earlier) does not end that line. And a pedal that is not a start and that no start took leaves the list
    at the end of its measure: every start before it has been visited, so none can take it later.
  - With `markFixes`, a `change` that ends a line starts the next piece, so the line goes on through its changes to
    its stop, one piece to each start and each change. The change stays listed, as a start: the first listed pedal
    after it on its staff that is not a start (a stop, or the next change) ends its piece, as a stop ends a line, and
    that pedal's `ho` is the piece's `endho`; the change's own `ho` (its `relative-x`) is the piece's `startho`, so the
    two pieces meet at the moved change. Each piece is drawn in its own pedal's group: the first in the start's, each
    later one in its change's (`g#<id>`, or `id-<id> spanning` on a later system). They meet in a notch one staff
    space wide and one high, on the side the hooks are on, in place of the closing and opening hooks: the line before
    ends half a staff space before the change and rises to the peak at the change, and the change's piece falls from
    it and goes on half a staff space after it (`View::DrawPedalLine`). A change's piece is drawn at the height of the
    line it continues: it takes that line's `vo` (its start's `relative-y`) when it has none of its own.
  - With `markFixes`, a change is ended only by a pedal on its staff that comes before the next start there. When the
    next start comes first, or the score ends, the change starts no piece: the line before it ends at it with its
    closing hook, as without `markFixes`, and a `pedline` change draws its star and Ped. So a change with no stop
    after it never takes the stop of a later line.
  - With `markFixes`, a `<pedal>` is read from any of its direction's `<direction-type>`s, the first in document
    order (`iomusxml.cpp:2977-2979`), so one written after `<words>` in its `<direction>`, as Folio's reader writes a
    pedal line whose words are not "Ped.", makes a `pedal`, and its stop ends that line, not the next. The `<wedge>`
    exception above still applies.
- **Wavy lines** (`iomusxml.cpp:4368-4434`; score-wide, cleared at `:1565-1570`). A `<wavy-line type="start">` opens
  a trill line keyed by its `number` as written, a missing one being 0, so `number="1"` and no number do not pair.
  - The note's first `<wavy-line type="stop">` closes every open line with its number, in any part, ending it at the
    end of the stop's note (at its start when that note is followed by a chord note, `:4196`). A line still open at
    the end of the score is left without an end, with a warning.
  - A note's start is read before its stop, so a stop on the same note with the start's number, written before or
    after it, closes the line that note starts too, at the end of the note.
- **Glissandi and slides** (`iomusxml.cpp:4242-4278`; score-wide, cleared at `:1559-1564`). Keyed by element
  (`glissando` or `slide`) and `number` as written (missing is 0). Every stop closes every open one of its element
  with its number, ending it on the stop's note (a stop on a chord's first note ends on the chord's first child,
  `:4247`); a stop with none open is ignored (it does not wait for a later start, as a slur's stop does).
- Within one `<note>` or `<direction>`, slurs and wedges are read in document order.

## MusicXML stem length

Folio stores a stem length set by hand as `<note default-y="Y">` with `<stem default-y="S">`. `Y` is the
notehead's staff position in tenths from the top staff line (0 is the top line, −5 the first space below it) and
`S` is where the stem ends, on the same scale. `|S − Y| / 10` is the length in staff spaces, measured from the
centre of the head; MEI's `stem.len` takes it in vu, `|S − Y| / 5`.

- **Single notes.** Upstream already reads this in `ReadMusicXmlNote`, when the note has both `default-y` values.
- **Chords (Folio).** Every note of the chord carries its `default-y`, and the stem is on the chord's first note.
  The length is measured from the **tip note**: the highest note for stem up, the lowest for stem down, so
  `stem.len = |S − Y_tip| / 5`. Verovio adds the chord's span itself: the stem runs from the head at the other end
  of the chord to `|S − Y_tip| / 10` staff spaces beyond the tip note's head, whatever the chord's span, and is
  longer than that in total. `MusicXmlInput::SetChordStemLen` applies it when the chord is complete, at its last
  note. It sets the length only when
  - the chord's stem is `up` or `down` (the chord takes its direction from its first note's `<stem>`),
  - every note of the chord has `default-y` and all are on the same staff (`<staff>`, 1 when missing; a note's
    `default-y` is measured from the top line of its own staff, so a chord across two staves has no tip position),
    and
  - a note of the chord has `<stem default-y>`; the first such note in document order gives `S` (in Folio's files,
    the chord's first note).

  Otherwise the chord keeps the engraver's length, as upstream.
- **Length 0** (`S` equal to the head's or the tip note's `Y`) draws no flag, and Verovio draws the stem with no
  length (its two ends at the same point): for a chord, not even between its notes.
- **Beamed notes and chords are out of scope.** The beam sets their stems.
  - A beamed chord (a note of the chord with `<beam>` `begin`, `continue` or `end`) gets no `stem.len`, so it
    draws as without its `default-y` values, tremolo slashes included.
  - A beamed single note keeps the `stem.len` upstream reads. Verovio ignores it under a beam, except that a stem
    with a length skips the tremolo-slash adjustment (`Stem::AdjustSlashes`), as upstream: a beamed single note
    with a stem length and tremolo slashes is drawn as upstream draws it.
- The drawn stem starts at the notehead's stem attachment point, not at its centre (0.168 staff spaces from the
  centre in Bravura), so the stroke Verovio draws for a single note is that much shorter than the length; its end
  is where the length puts it.

## MusicXML measure width

Folio stores a measure's width as MusicXML `<measure width="W">`, in tenths. The fork's importer reads it as MEI
`measure@width` in vu, `W / 5` (`width="400"` becomes `width="80vu"`), and the layout gives the measure that width.

- **The width is the measure's justifiable width.** It is the distance from the measure's left barline to its
  right barline before the system is justified: the part of the measure that justification stretches. It leaves
  out what Verovio draws outside the barlines, which depends on where the measure lands: the system header (clef,
  key and time) when the measure starts a system, a key or time change at the start of the measure (drawn in front
  of its left barline), and the courtesy key and time at the end of a system (drawn after its right barline). So a
  width means the same in every system.
- **How the layout applies it.** `AlignMeasuresFunctor::VisitMeasure` (`src/alignfunctor.cpp`), the last step of
  the horizontal layout, gives the measure its width (`Measure::GetEncodedJustifiableWidth`) as its natural
  justifiable width, before justification: `MeasureAligner::SetJustifiableWidth` scales every alignment between
  the barlines from the left barline, as `JustifyXFunctor` does, until the right barline is `width` from the left
  one, and moves the right barline and what follows it (courtesy signatures, the measure's end) by the
  difference. The left barline and the scoreDef elements in front of it stay. The measure is then drawn
  `D = r · J + NJ` wide, where `J` is the stored width, `r` the system's justification ratio (1 with
  `noJustification`, and for a last system that is not justified) and `NJ` what lies outside the barlines.
- **Units.** vu = tenths / 5. At Verovio's default `unit` (9), 1 vu is 9 px at scale 100 (90 internal drawing
  units: Verovio multiplies by its definition factor, 10), and a staff space is 2 vu. So 10 tenths = 1 staff
  space = 2 vu = 18 px, and `width="400"` is 40 staff spaces, 720 px at scale 100. The width is converted at staff
  size 100, so it does not follow a staff's own size. An MEI width in px is taken as px at scale 100.
- **Several parts.** MusicXML has one `<measure>` per part. The measure takes the width of the first part, in
  score order, that has one; a part without a width does not remove it, and later parts' widths are not read.
- **Cast-off.** The cast-off (`breaks` `auto`) lays systems out with the same functor, so it fills systems with
  the stored widths. `redoLayout` keeps them, with or without `resetCache`. A cached redo (`redoLayout` with
  `resetCache: false`) of a score that takes more than one system is not a fresh layout: it casts off from the
  horizontal layout cached by the previous layout, so its systems can differ from a new load's or from
  `resetCache: true`. This is upstream behaviour, with or without widths.
- **A width below the natural width** compresses the measure: its notes move closer, and nothing makes room for
  glyphs that then collide. A width that is not positive, or larger than 10^8 drawing units, is ignored.
- **A clef change at the start of a measure** (MusicXML `<clef>` at the measure's start, without
  `after-barline="yes"`) is drawn at the end of the previous measure, so it counts in the previous measure's
  justifiable width. With `after-barline="yes"` it counts in this measure's.
- **A multi-measure rest** is laid out as its first measure, so it takes that measure's width.
- **MEI.** The fork's MEI reader and writer read and write `measure@width` (in vu, for example `width="80vu"`),
  so the width round-trips and an MEI measure with a width is laid out at it. Upstream kept it as an attribute it
  does not use.

## MusicXML slur shape

Folio stores a slur shaped by hand as MusicXML `bezier-x`/`bezier-y` on the slur's start and stop: in tenths, the
start's from the slur's start point and the stop's from its end point, y up. The fork's importer
(`MusicXmlInput::SetSlurBezier` in `src/iomusxml.cpp`) writes them as MEI `slur@bezier="c1x c1y c2x c2y"` in vu
(tenths / 5), and the layout uses them as the slur's two control points.

- **Import.** The slur gets `@bezier` when its start or its stop has any of `bezier-x` and `bezier-y`; a missing
  one is 0. A start with `bezier-x="20" bezier-y="30"` and a stop with `bezier-x="-20" bezier-y="30"` give
  `bezier="4 6 -4 6"`; a start with only `bezier-x="10"` and a stop with only `bezier-y="15"` give
  `bezier="2 0 0 3"`. `bezier-x2`, `bezier-y2`, `bezier-offset` and `bezier-offset2` are not read. The stop is
  paired with its start as for offsets (see "How a stop is paired with its start"), including a stop that comes
  before its start. A slur that is never closed gets no `@bezier`.
- **`@bezier` in MEI.** Four numbers in vu separated by spaces: c1 from the start point, then c2 from the end
  point, y up. Anything else (not four numbers, a number that is not finite or is larger than 10^6) is ignored
  with a warning, and the slur is drawn as upstream. The slur parses `@bezier` once and keeps the result
  (`Slur::GetBezierControls`) until its data is reset or `@bezier` changes, so the warning comes once per load
  however often the score is laid out (`redoLayout`, with or without `resetCache`). Upstream Verovio did not use
  `@bezier`; a slur without it is drawn as upstream.
- **Layout.** `AdjustSlursFunctor::AdjustSlur` (`src/adjustslursfunctor.cpp`) places the slur's end points as
  upstream (its first three steps: the initial curve, then the end points shifted clear of collisions near them),
  then `AdjustSlurFromBezier` sets the control points from `@bezier` and returns, before `@bulge` is read (so
  `@bezier` wins over `@bulge`). The slur skips
  the rest: the control points are not moved clear of the notes and other slurs under the slur, and an outer slur
  shaped this way is not moved clear of the slurs inside it. Its bounding box is recomputed from the new curve,
  so the vertical layout makes room for the slur as shaped.
- **A slur across systems.** c1 shapes the first segment (from the slur's start point) and c2 the last segment
  (from its end point). The other control point of the first and last segments is the engine's, as it was when
  the end points were placed. A middle segment keeps the engine's shape and its adjustments.
- **With offsets.** `startho`/`startvo` and `endho`/`endvo` (MusicXML `relative-x`/`relative-y` on the start and
  stop) move the end points as before, and c1 moves with the start point and c2 with the end point
  (`View::CalcOffsetBezier` in `src/view.cpp`), so the shape is kept. A slur without `@bezier` still moves its
  control points by the upstream interpolation. As every offset, this is drawn only: the bounding box stays
  where the layout put the slur.

## Smart page breaks (breaksSmartPb)

Folio keeps the page breaks set by hand (MusicXML `<print new-page="yes">`, MEI `pb`) while Verovio lays the rest
of the score out, with `breaks` `smart` and the fork's option `breaksSmartPb` (a bool, default false). For
example, `{ breaks: 'smart', breaksSmartSb: 0, breaksSmartPb: true }` keeps every encoded system and page break
and adds the others the score needs.

- **What it does.** With `breaks` `smart` and the option on, an encoded `pb` ends the system it falls in and its
  next measure starts a new page. Between the `pb`s the cast-off fills systems and pages as it does in smart
  mode, so pages that do not start at a `pb` are added where the music does not fit. The option adds no `sb`:
  `CastOffSystemsFunctor::VisitPb` (`src/castofffunctor.cpp`) ends the system, and the `pb` leads the next one;
  `CastOffPagesFunctor::VisitSystem` starts a new page at a system led by a `pb`, unless it is the first system on
  the page.
- **No empty system or page.** A `pb` before the first measure, or where a system or page would start anyway,
  starts nothing more. A run of `pb`s with no measure between them (MusicXML `blank-page`) starts one new page.
  An `sb` right after a `pb` (MusicXML `new-page` with `new-system`) waits with it. Measures that the cast-off was
  keeping back for content that overflows their right edge are placed before the `pb`, on the current system if
  the last of them fits. A system led by a `pb` is never moved back to the previous page as the last, one-measure
  system of the score can be.
- **Option off, or other modes.** Without the option smart breaks are as upstream: page breaks come only from the
  page height and `systemMaxPerPage`, and encoded `pb`s are kept but not used. `breaks` `encoded` already uses
  every `pb`, and `auto` none; the option changes neither. When it loads a score, Verovio uses smart breaks only
  if the score has encoded breaks (MusicXML with a `<print new-system>` or `<print new-page>`); for one without,
  it lays the score out as `auto` with a warning, as upstream.
- **`redoLayout`** keeps the `pb`s, with or without `resetCache`.

## Keep together (`new-system="no"`)

Folio keeps a measure on the same system as the measure before it by writing MusicXML `<print new-system="no">` at
the start of the measure. With `breaks` `smart`, the fork's cast-off never starts a system there.

- **What is kept.** The importer (`MusicXmlInput::ReadMusicXmlPrint` in `src/iomusxml.cpp`) marks a measure whose
  `<print>` has `new-system` exactly `no` as kept with the measure before it (`Measure::SetKeptWithPrevious`). The
  mark lives on the `Measure` only: it is not an MEI attribute, `getMEI` does not write it, and MEI input cannot set
  it. A `<print>` that also has `new-page="yes"` starts the new page and keeps nothing.
- **Runs.** A measure that is not kept and the kept measures after it make a run. `CastOffSystemsFunctor`
  (`src/castofffunctor.cpp`) starts no system inside a run; a run's first measure can start one as before.
- **A run that would overflow its system moves, whole.** Where a kept measure would start a new system, the system
  ends before the run's first measure instead; the run goes to the new system with what follows it, and the cast-off
  fills on from there. A measure the cast-off holds back because a direction, dynamic or tempo overflows its right
  edge (by more than 5 drawing units) is placed with the measure after it, as upstream, so it moves with that
  measure's run; a kept measure held back stays with its run, also when an encoded page break (`breaksSmartPb`)
  comes after it.
- **A run that already starts a system stays on it, compressed.** The system is overfull, and justification
  compresses it to the system's width, however much that takes (Verovio warns below a ratio of 0.8). The next
  measure that is not kept starts the next system.
- **Which part.** MusicXML has a `<print>` in each part. The importer reads `new-system`, `new-page` (with
  `blank-page`), `measure-numbering` and the keep from the first part it reads: the first in `<part-list>`, whose
  measures make the score's. A break or a keep in another part only is ignored. Upstream read them from the first
  `<part>` in the document, which is another part only when the `<part>` elements are not in part-list order; there
  upstream's breaks landed after the last measure. Two things still look at the document as upstream: a score has
  encoded layout when a `<print>` in any part has `new-system` or `new-page`, and the page break the importer puts
  before the score when the first `<part>`'s first measure has neither.
- **Repeat endings.** A measure in a repeat ending, or right after one, is never kept: an ending is not part of a
  run in this build. Each ending's measures are cast off as upstream.
- **Other modes.** `breaks` `auto` (`CastOffDoc`, never in smart mode), `encoded` and `line` (which break only at
  encoded breaks) ignore keeps. A keep is encoded layout for the importer, so a score whose only `<print>` is a keep
  is still laid out with smart breaks.
- **`breaksNoWidow`.** A moved run holds at least two measures, so it is never the one-measure last system that
  `CastOffPagesFunctor` can move back to the previous page.
- **`redoLayout`** keeps the runs, with or without `resetCache`.

## MusicXML system and staff distances

Folio stores the vertical space it sets by hand as MusicXML `<system-distance>` (in `<system-layout>`) and
`<staff-distance>` (in `<staff-layout number="n">`), in tenths: from the bottom line of the previous system's last
staff to the top line of the system's first staff, and from the bottom line of the staff above to the top line of
staff `n` of the part. The fork's importer (`ReadMusicXmlDefaultsLayout`, `ReadMusicXmlPrintLayout` and
`InsertSystemLayouts` in `src/iomusxml.cpp`) writes them as MEI `spacing.system` and `staffDef@spacing` in vu
(tenths / 5), and the layout keeps systems and staves that far apart.

- **`<defaults>`.** `<defaults><system-layout><system-distance>` becomes the score's `scoreDef@spacing.system`, and
  `<defaults><staff-layout number="n"><staff-distance>` (`n` 1 when not given) the `staffDef@spacing` of staff `n`
  of every part. They are encoded values, not the `spacingSystem`/`spacingStaff` options, and apply to every
  system. A distance for the score's first staff is not read: the system distance places it.
- **`<print>`.** A `<print>` with `<system-layout><system-distance>` or `<staff-layout><staff-distance>` at the
  start of a measure, in any part, sets those distances for the system the measure is in: the importer puts a
  `scoreDef` with only `spacing.system` and the `staffDef@spacing` values just before the measure, for example
  `<scoreDef spacing.system="30vu"/>`. When parts disagree, the first part in score order wins; a part without a
  value does not remove another part's. A staff distance for the system's first staff is not read. Measures that
  are only in later parts, or not in the section, are skipped with a warning.
- **One system only.** The distance applies to the system that holds the measure, wherever the measure falls in it,
  and never to the systems after it; if several measures of a system have one, the first wins. When the music
  re-flows, it moves with its measure. Such a `scoreDef` changes neither the current scoreDef (it has no clef, key,
  mensuration or meter) nor the width the cast-off keeps for a system's header. A system distance does nothing on
  the first system of a page, which starts at the top of the page; its staff distances still apply.
- **Layout.** A system distance replaces the upstream space between systems (`AlignSystemsFunctor::VisitSystem` in
  `src/alignfunctor.cpp`), and can be smaller; where what is drawn below the previous system's last staff and above
  this system's first staff would overlap, the system goes down as far as they need. A staff distance replaces
  `staffDef@spacing` and the `spacingStaff` option for that staff in that system
  (`StaffAlignment::GetMinimumSpacing` in `src/verticalaligner.cpp`), and content that needs more room still gets
  it. The `spacingSystem` option, when set, wins over the score's `spacing.system`, but not over a system's own.
- **Vertical justification** (`justifyVertically`) gives no share of the page's space to a distance set for one
  system (`StaffAlignment::GetJustificationFactor`, `JustifyYFunctor::VisitSystem`), so it stays as set; the
  other spaces grow as upstream. Folio does not justify vertically.
- **Without distances** a score is laid out as upstream: every new path runs only when a distance is set.
- **Known limit: a hidden top staff.** When `condense` hides a system's top staff (an empty staff in a condensed
  score), the staff below it becomes the system's first. If that staff has a staff distance from `<defaults>` (its
  `staffDef@spacing`), the layout takes it as room above the system, as upstream takes a `staffDef@spacing` on a
  system's first staff, so the system sits lower than the engraver's gap would put it. A system distance for that
  system (from `<defaults>` or a `<print>`) still places it as set. This is to be fixed in a later build, the next
  one that changes the vertical layout.

## SVG layout data (`svgLayoutData`)

Folio's Composer reads the widths the layout gave each measure, and how it spaced and justified each system, from
the drawn SVG rather than computing them. With the fork's option `svgLayoutData` (a bool, default false) on, the SVG
carries them as `data-*` attributes: five on each `g.measure` of measured music and three to five on each
`g.system`. With the option off, nothing is written and the SVG is as upstream; with it on, the SVG differs only by
these attributes. The option changes no layout.

| Attribute | On | Value |
|---|---|---|
| `data-natural-width` | `g.measure` | `b`: the justifiable width (left to right barline) of the measure in the layout the cast-off fills systems from, whose estimate is 1, before a stored width (`measure@width`) replaces it. The same in every system and whatever is stored anywhere. Where no cast-off stores a layout (`breaks` `none` or `encoded`) it is the page layout's own width, whose estimate is also 1 |
| `data-layout-width` | `g.measure` | the justifiable width the cast-off used: the stored width (`Measure::GetEncodedJustifiableWidth`) when set, else `b` |
| `data-spaced-width` | `g.measure` | `p`: the justifiable width the page layout gave the measure before justification: the stored width when set, else the width after the system's estimate scaled its duration spaces |
| `data-fixed-width` | `g.measure` | the measure's laid-out width less its justifiable width less its header width: a key, meter or clef change in front of its left barline, courtesy signatures after its right barline |
| `data-header-width` | `g.measure` | the width in front of the left barline of a system's first measure (the system header); `0` for every other measure |
| `data-justification` | `g.system` | `r`: the ratio `JustifyXFunctor` applied to the system's justifiable widths; `1` when it applied none |
| `data-justified` | `g.system` | `true` when it applied one, else `false` |
| `data-estimate` | `g.system` | `e`: the factor `CalcAlignmentXPosFunctor` multiplied the system's duration spaces by; `1` when it applied none |
| `data-estimate-room` | `g.system` | the numerator of upstream's estimate (`System::EstimateJustificationRatio`): the page's content width less the system's margins and the cast-off's non-justifiable width. Written only when the system has cast-off widths |
| `data-estimate-limit` | `g.system` | for a system that is last of its mdiv or selection, the value carried into it from the system before, which its estimate may not exceed. Written only for such a system |

- **Units.** Widths are in staff spaces at staff size 100 (drawing units / `2 · GetDrawingUnit(100)`), with three
  decimals: at the default `unit` (9) a staff space is 180 drawing units, 18 px at scale 100. `data-justification`
  has three decimals, `data-estimate` and `data-estimate-limit` four.
- **Why three widths.** Before it justifies a system, upstream's page layout already stretches or squeezes it: it
  multiplies every duration space in the system by an estimate of the justification ratio,
  `e = max(0.8, 0.95 · room / Σ layout)`, computed from the widths the cast-off filled the system with; a last
  system takes the smaller of that and the value carried from the system before (the carry starts at 1 on each
  page). A stored width is set as it is and not scaled by `e`. So a measure with no stored width is laid out wider
  or narrower depending on everything on its system, stored widths included; its natural width `b` does not move,
  its spaced width `p` does. The cast-off fills systems with `b` (or the stored width), justification scales `p`.
- **Relations.**
  - A measure is drawn (its staff lines, from its `x` to `x + width`) `drawn = header + r · spaced + fixed` wide.
    Justification scales what lies between the barlines from the left barline and moves the right barline and what
    follows it by one amount, so `header` and `fixed` stay as laid out. Justification rounds positions up to whole
    drawing units and the values are rounded to three decimals, so the relation holds to within a few hundredths of
    a staff space (the ratio's three decimals scale with the measure's width).
  - On a new load, `estimate = min(limit, max(0.8, 0.95 · estimate-room / Σ layout))`, the sum over the system's
    measures (no `min` without a limit; `1` without a room). After a cached `redoLayout` (`resetCache: false`)
    upstream computes the estimate from cast-off widths that were already justified, so this relation is stated for
    new loads only.
  - `natural` is independent of stored widths, of the system the measure lands in, and of `redoLayout`, with or
    without `resetCache`.
- **When the widths are recorded.** `AlignMeasuresFunctor::VisitMeasure` (`src/alignfunctor.cpp`) records the
  justifiable width just before it gives the measure its stored width, and the non-justifiable width just after
  (`Measure::GetSpacedJustifiableWidth`, `Measure::GetNonJustifiableWidth`), on every horizontal layout
  (`Page::LayOutHorizontally`), which lays the alignments out afresh. The cast-off's own pass
  (`StoreCastOffSystemWidths`) records nothing: in a cached `redoLayout` it sees alignments that a previous layout
  already justified. On the page, that recorded width is the spaced width. `Measure::CacheXRel`, when it stores the
  layout the cast-off fills systems from (the whole score laid out as one system, with no cast-off widths, so an
  estimate of 1), copies the recorded width to the cached natural width
  (`Measure::GetCachedNaturalJustifiableWidth`), which `ResetCachedWidth` and `Measure::Reset` clear with the cached
  width; `data-natural-width` is the cached value when the measure has a cached layout, else the recorded one.
  `Measure::Reset` clears the recorded widths. The header width is the measure's left barline position in its
  system; the fixed width is the non-justifiable width less the header width.
- **When the system's values are recorded.** `CalcAlignmentXPosFunctor::VisitSystem`
  (`src/calcalignmentxposfunctor.cpp`) records the estimate it applies, the room (`System::GetEstimateRoom`, the
  expression of `EstimateJustificationRatio`, which is not changed) when the system has cast-off widths, and the
  limit for a last system; `AlignMeasuresFunctor::VisitSystem` then sets the justification to ratio 1, not
  justified, and `JustifyXFunctor::VisitSystem` (`src/justifyfunctor.cpp`) records the ratio it applies
  (`System::GetDrawingJustificationRatio`, `System::IsDrawingJustified`). A system it leaves alone keeps 1 and
  false: with `noJustification` or `adjustPageWidth`, with `breaks` `none`, and a last system that
  `minLastJustification` leaves unjustified. A system compressed below a ratio of 1 is justified, with its ratio.
  `System::Reset` sets the estimate to 1 with no room and no limit; with `evenNoteSpacing`, which skips
  `CalcAlignmentXPosFunctor`, every system keeps those values.
- **Not written** for unmeasured music, whose measures are drawn without a `g.measure`.

## Credits (`<credit>`)

Folio's Composer stores a score's title, composer, copyright and other page-1 text as MusicXML `<credit>` elements,
and finds each drawn credit by its id. The fork's importer (the credit block of `MusicXmlInput::ReadMusicXml` in
`src/iomusxml.cpp`) reads four things from them that upstream did not.

- **What upstream does.** Each `<credit page="1">`'s `<credit-words>` becomes a `rend` in a running element: its
  `justify` gives the `rend`'s `halign` and its `valign` the `valign`; `color`, `font-style` and `font-weight` are
  kept. A credit whose `default-y` is below twice the first `<page-layout>`'s bottom margin goes to the page footer
  (`pgFoot`), every other one to the page header (`pgHead`, `func="first"`). A credit with no `default-y` reads as 0,
  so in a score whose page layout has a bottom margin it is a footer credit. A running element lays its `rend`s out in
  3 × 3 cells by `halign` (none is left) and `valign` (none is middle), and is drawn as a `g.pgHead` or `g.pgFoot`
  with each `rend` a `tspan.rend`. Upstream ignores `font-size` (the line that would read it is commented out), gives
  each `rend` a generated id, makes it one text whatever line breaks it holds, and makes the footer with no `func`.
  Credits on later pages and `<credit-image>` are not imported. The fork keeps all of this but for the four changes
  below.
- **Size.** A `font-size` that is a decimal number above 0 (MusicXML's `xs:decimal`, such as `12` or `12.5`, with no
  unit) becomes the `rend`'s `fontsize` in points, drawn at that absolute size whatever the staff size: a point is
  25.4 / 72 mm, so 14 pt is 494 drawing units at any `unit`. Any other value is ignored, and the credit is drawn at
  the running element's own size, as upstream draws every credit: a CSS keyword such as `large`, a number with a unit
  such as `12px`, an empty value, `0` and a negative number. That size ("Automatic") is the text font at staff size
  100 (see "Text size (`textSize`)": the lyric font when `textSize` is unset), which follows `unit`: 405 drawing units
  (about 11.5 pt) at the default `unit` 9 and text size 4.5, 393 at 8.75.
- **Ids.** The `credit-words` `id` becomes the `rend`'s, so the drawn `tspan.rend` carries it. It goes through the
  importer's id check (`SetIDFromNode`, see "MusicXML ids"): of two `credit-words` with one id, the first in the
  document keeps it and the other keeps a generated id, with a warning. Credits are read before the parts, so a
  direction child with a credit's id keeps a generated id; a note, rest, slur or measure is not checked, so one with a
  credit's id has it too (invalid MusicXML; Folio's own files never repeat an id). A `credit-words` with no id has a
  generated one, as upstream. With `svgBoundingBoxes`, the `tspan.rend`'s own bounding-box group is empty, as
  upstream draws it: the box is in its `tspan.text`.
- **The footer is page 1's.** The page footer made from credits gets `func="first"`. `Page::GetFooter` draws the
  `first` footer on page 1, or the `all` one when there is none, and the `all` footer on later pages, so a copyright
  line from a credit is drawn at the foot of page 1 only: under `footer` `encoded`, and also under `auto` and
  `always`, where a score with any `pgFoot` gets no generated Verovio footer (`Doc::GenerateFooter`), as upstream.
  `footer` `none` draws no footer, as upstream. Upstream's credit footer had no `func`, which `GetFooter` draws only
  under `usePgFooterForAll`, and then on every page. **With `usePgFooterForAll` the credit footer is now drawn on no
  page**: that option draws only a footer with no `func`, else the `all` one. Folio never sets it.
- **Line breaks.** The text is split at each line break into lines, with an `lb` between them, as the importer
  already splits `<words>`. The running element draws each line below the one before, in the same cell, at the same
  x and alignment. A carriage return that ends a line (a Windows line end written `&#13;`; a literal one is already
  read as a plain line break) is dropped. Other white space is kept: text that starts with a line break (an indented
  `credit-words` over several lines) has an empty first line, while a line break at the very end adds none.
- **No change without them.** A score whose credits have no numeric `font-size`, no id, no line break and no footer
  credit is drawn as upstream draws it.

## Page numbers and running head (`pageNumbers`, `pageNumbersFirst`, `runningHead`)

Folio's Composer numbers pages at the place the user picks, on page 1 or not, beside the score's credits, and can
draw a running head (a title on the later pages). Upstream numbers pages only under `header` `auto`: at the top
center from page 2, and only in a score with no header of its own, so never beside credits; it has no running head.
Three fork options add them to the score's own (encoded) header and footer. `Doc::GenerateFolioRunningElements`
(`src/doc.cpp`), called in `Toolkit::LoadData` right after `Doc::GenerateHeader`, adds them to the running elements
of each visible score.

- **`pageNumbers`** (`none`, the default, `top-left`, `top-center`, `top-right`, `bottom-left`, `bottom-center` or
  `bottom-right`): the page number, drawn from page 2 on in that cell of the page header (`top-…`) or footer
  (`bottom-…`). Upstream's `RunningElement::AddPageNum` adds it to the `pgHead` or `pgFoot` with `func="all"`: a
  `rend` at font size `small`, with the column's `halign` and `valign` `top` in the header or `bottom` in the footer,
  holding `– `, `<num label="page">#</num>` and ` –`. The `#` is replaced by the page's number when the page is drawn,
  so page 2 reads `– 2 –`. The column gives the text anchor: start, middle or end.
- **`pageNumbersFirst`** (a bool, default false): with a `pageNumbers` place, the page number is also drawn on page 1,
  added the same way to the area's `func="first"` element, after what that element holds. In a cell with credits it
  is drawn below them.
- **`runningHead`** (a string, default empty): the text, drawn from page 2 on in the top center cell of the page
  header. `RunningElement::AddRunningHead` adds it to the `func="all"` header as a `rend` at font size `small`,
  upright, like the page number beside it. It is added before the page number, so a `top-center` number is drawn
  below it. An empty string draws nothing.
- **Which element.** The options add to the score's own `pgHead` or `pgFoot` with the `func` they need: an MEI
  input's, or the credit header and footer the MusicXML importer makes, which are `first` elements (see "Credits").
  When the score has none, the generator creates it. The elements it creates are marked generated, as
  `GenerateHeader`'s are, so `getMEI` leaves them out. A `rend` added to an element of the score's own (the credits'
  `first` header or footer, under `pageNumbersFirst`) cannot be marked, so `getMEI` writes it; Folio does not read it
  back.
- **Empty `first` elements.** `Page::GetHeader` and `GetFooter` draw the `first` element on page 1, and the `all` one
  when there is none. So when the generator adds to an area's `all` element and the area has no `first` one, it adds
  an empty `first` element (under `pageNumbersFirst`, one holding the number), and page 1 draws nothing that is meant
  for the later pages. Upstream's generated header pairs its `all` element with a `first` one the same way. An empty
  running element takes no height (`PgHead::GetTotalHeight`, `PgFoot::GetTotalHeight`), so page 1 is laid out as
  without it. In an MEI input whose area has an `all` element and no `first` one, page 1 therefore stops drawing that
  `all` element when an option adds to the area. `usePgHeaderForAll` and `usePgFooterForAll`, which Folio never sets,
  draw the `all` element on every page, page 1 included, when the score has none with no `func`.
- **Ids.** The page number's `rend` is `folio-page-number` in the `all` element and `folio-page-number-first` in the
  `first` element, and the running head's is `folio-running-head`; the drawn `tspan.rend` carries it. A page draws one
  header and one footer, so its SVG holds each id at most once. The ids are not checked against the score's: Folio's
  Composer gives any element of the score that has one of them another id.
- **Only in an encoded area.** Top places and the running head act only under `header` `encoded`, and bottom places
  only under `footer` `encoded`. Under `none` the area draws nothing, as upstream. Under `header` `auto`, the header
  `Doc::GenerateHeader` makes (the title and creators of the MEI header on page 1, a top-center page number from page
  2) is unchanged, and the options add nothing to it, so a page never has two numbers there. For a score with no
  credits, title or creators, `pageNumbers` `top-center` under `encoded` draws every page as `auto` does. Under
  `footer` `auto` or `always` the options add nothing to the footer either.
- **Read at load.** The options are read when the score is loaded (`loadData`). Changing them and calling `redoLayout`
  neither adds nor removes a number or a head; load the score again.
- **No change with the defaults.** With `pageNumbers` `none` and `runningHead` empty, nothing is added
  (`pageNumbersFirst` alone adds nothing) and the SVG is as upstream.

## Mark corrections (`markFixes`)

Upstream's MusicXML importer draws some marks wrongly, or drops them. The fork option `markFixes` (a bool, default
false), which Folio's Composer sets, corrects them. Every correction in the importer, and the pedal pairing after it,
runs only with it: without it, the corrections below change nothing. A MusicXML file then draws as the fork draws it
without them, which is upstream's drawing but for the default-on changes of this release (an offset on a mark drawn
at a point or a `relative-y` on a line's start, see "MusicXML offsets"; the tick or up-bow glyph named directly, see
"On by default" below) and of earlier ones (the sections above). So Folio's parity check (`npm run parity:verovio`),
which leaves the option out, still finds its corpus identical. Folio's `npm run parity:mark-fixes` engraves that
corpus with the option on and off, and fails on any difference outside its named table. The corrections:

- **Breath-mark and caesura values.** Upstream draws every `<breath-mark>` as a comma and every `<caesura>` as the
  plain caesura, whatever its value. With `markFixes`, the importer sets the `breath`'s or `caesura`'s `glyph.num`
  (with `glyph.auth` `smufl`) from the value, and the mark is drawn with that glyph:

  | `<breath-mark>` | Glyph                    | `<caesura>` | Glyph                      |
  | --------------- | ------------------------ | ----------- | -------------------------- |
  | `comma`         | E4CE `breathMarkComma`   | `normal`    | E4D1 `caesura`             |
  | `tick`          | E4CF `breathMarkTick`    | `thick`     | E4D2 `caesuraThick`        |
  | `upbow`         | E4D0 `breathMarkUpbow`   | `short`     | E4D3 `caesuraShort`        |
  | `salzedo`       | E4D5 `breathMarkSalzedo` | `curved`    | E4D4 `caesuraCurved`       |
  |                 |                          | `single`    | E4D7 `caesuraSingleStroke` |

  An empty value, or one MusicXML does not define, sets none: the comma, or the plain caesura, is drawn. A glyph the
  font lacks is taken from the fallback font (`fontFallback`, Leipzig by default); when that lacks it too, the comma,
  or the plain caesura, is drawn (`Breath::GetBreathGlyph`, `Caesura::GetCaesuraGlyph`).
- **Very short and very long fermatas needed no correction.** Upstream already draws `double-angled` as E4C2 (E4C3
  inverted) and `double-square` as E4C8 (E4C9 inverted).
- **The tick and up-bow glyphs are added by hand, in three fonts.** Verovio's font data (`data/<Font>.xml` and
  `data/<Font>/<code>.xml`) is generated by `fonts/generate.py` from the font sources, for the glyphs
  `fonts/supported.xml` lists, and it lists neither `breathMarkTick` (E4CF) nor `breathMarkUpbow` (E4D0). Listing them
  would not work: Leipzig, a fallback font, has neither, and a fallback font must hold every listed glyph
  (`Resources::LoadFont` fails one with fewer than `SMUFL_COUNT`). So the fork adds both, outside
  `fonts/supported.xml`, to the three fonts whose sources have them: **Bravura, Petaluma and Gootville**. Leipzig and
  Leland have neither, and draw a tick or up-bow breath mark as the comma (with the default fallback font, Leipzig).
  - Each glyph file holds the path of the glyph with that `unicode` in `fonts/<Font>/<Font>.svg`, in the form
    `generate.py` writes. Each row in `data/<Font>.xml`, beside its E4CE row, takes its box from the font metadata's
    `glyphBBoxes` × 250, and its advance from `glyphAdvanceWidths` × 250 in Bravura, or from the SVG glyph's
    `horiz-adv-x` in Petaluma and Gootville, whose metadata has no advance widths. The same reading reproduces each
    font's existing salzedo row and glyph file, and its comma row where the metadata has a comma box (Bravura,
    Petaluma).
  - `include/vrv/smufl.h`, generated from `fonts/supported.xml` too, has no names for them; the importer writes their
    codes.
  - **Regenerating a font's data with `fonts/generate.py` drops them.** After a font update, add them again.
- **Stress and unstress.** Upstream's importer drops every `<stress>` and `<unstress>`, and upstream draws no glyph
  for an `artic` with either value. With `markFixes`, the importer makes an `artic` from each, with `artic` `stress`
  or `unstress`, its placement, its color and its id (kept or derived, as "Mark ids" says: `n12.stress`). It is drawn
  outside the staff, as an accent is, with the glyph for its place:

  | MusicXML     | Above                     | Below                     |
  | ------------ | ------------------------- | ------------------------- |
  | `<stress>`   | E4B6 `articStressAbove`   | E4B7 `articStressBelow`   |
  | `<unstress>` | E4B8 `articUnstressAbove` | E4B9 `articUnstressBelow` |

  Bravura, Leipzig, Leland and Petaluma have all four glyphs. Gootville has the stress glyphs only, and takes the
  unstress glyphs from the fallback font (Leipzig by default). A `<stress>` or `<unstress>` written in `<technical>`,
  which MusicXML does not allow, is read as the other children of `<technical>` are: without `markFixes`, as upstream
  reads it (an `artic` with no value, which draws nothing); with it, as that mark.
- **Every fermata on a note.** Upstream's importer reads only the first `<fermata>` in a note's or rest's
  `<notations>`, and drops the others. With `markFixes`, each one makes a `fermata`, read as the first is: its id
  (kept, as upstream keeps a fermata's), its shape and its form. So an upright and an inverted fermata on one note
  draw above and below it. They are read from the one `<notations>` the importer reads of the note, as every mark is
  (see "Mark ids"). A barline's fermatas were already all read.
- **A mordent's accidental marks inside `<ornaments>`.** MusicXML writes an ornament's `<accidental-mark>`s after it
  in `<ornaments>`. Upstream ignores them for a mordent, and reads its accidental marks only from `<notations>`
  itself. With `markFixes`, the `<accidental-mark>`s directly after a `<mordent>` or `<inverted-mordent>` in
  `<ornaments>`, up to the next element that is not one, are the mordent's too, read as those in `<notations>` are:
  `placement="above"` sets its `accidupper`, `"below"` its `accidlower`, and with no placement its form decides
  (above for an inverted mordent, below for a mordent). They are read after those in `<notations>`, so where both
  name the same place, the one in `<ornaments>` is drawn. An `<accidental-mark>` after another ornament is not the
  mordent's.
  - A note with a trill or turn **and** a mordent: upstream's trill and turn take every later `accidental-mark`, so
    one mark can be drawn by both. Not corrected.
  - Upstream draws one accidental per mordent: with both `accidupper` and `accidlower` set, the lower one only
    (`View::DrawMordent`). So with `markFixes`, a `<notations>` mark below and an `<ornaments>` mark above set both,
    and the `<ornaments>` one is not drawn. Not corrected.
- **An accidental mark beside a mordent is the mordent's only.** Upstream adds every `<accidental-mark>` in a note's
  `<notations>`, hidden ones included, to the note as an accidental, drawn above or below it. A mordent takes those in
  the `<notations>` it is read from as well (the first without `print-object="no"`; see "What the importer reads of a
  note's marks"), so each of those is drawn twice: by the note and by the mordent. As the note's accidental, it also
  sets the note's pitch in place of its `<alter>`, and later notes of that pitch in the measure, and a note tied to
  it, carry it: a B4 with a mordent's sharp, and a plain B4 after it, sound B♯4. With `markFixes`, when that
  `<notations>` holds a mordent, its `<accidental-mark>`s are the mordent's only and are not added to the note, whose
  pitch then comes from its `<alter>`, as for a note with no written accidental; a mark that an `<ornaments>` mark
  overrides (see the bullet before) is not drawn at all. A note without a mordent keeps its `<accidental-mark>`s as
  accidentals, drawn and sounded as upstream does (valid MusicXML for an editorial accidental above or below a note),
  and so does a mark in another of the note's `<notations>`, which no mordent reads.
- **Delayed inverted turns.** Upstream's importer makes a `<delayed-inverted-turn>` a delayed `turn` of the upper
  form, so it draws upright (E567 `ornamentTurn`): only a name that starts with `inverted` takes the lower form. With
  `markFixes`, it takes the lower form, as an `<inverted-turn>` does, and draws E568 `ornamentTurnInverted`, still
  delayed: it is placed as a `<delayed-turn>` is. Its id is unchanged: kept, or derived from its name
  (`n12.delayed-inverted-turn`), as "Mark ids" says. With `slash="yes"` it draws the slashed turn (E569), with or
  without the option, as an `<inverted-turn>` does.
- **A pedal with sign and line.** Upstream reads a `<pedal>`'s `line` but not its `sign`, so a pedal written
  `line="yes" sign="yes"`, as Folio's reader exports a pedal line, draws a bare line with its opening hook. With
  `markFixes`, such a pedal takes the `pedline` form (`iomusxml.cpp:3001-3007`): `View::DrawPedal` draws its sign,
  and `View::DrawPedalLine` its line from just after the sign (`view_control.cpp:1140-1146`), without the opening
  hook (`:1162-1167`), to the closing hook at its stop. So the reader's exported pedal lines now draw their sign. A
  pedal with `line="yes"` and `sign` missing or `no` keeps the `line` form, and a pedal with no line draws its signs
  as before. Pedal lines pair as "How a stop is paired with its start" says. With `markFixes`, a
  `line="yes" sign="yes"` pedal (`pedline`) pairs the same way; a `change` written that way becomes a `pedline`
  bounce, which draws the notch and no sign when it starts the next piece (see "A pedal line through its changes"
  below), and otherwise a star and Ped., and ends the line.
  - The sign is the pedal's glyph: Ped. (E650), or P. (E651) for a pedal with an `abbreviated` attribute (whatever
    its value), or Sost. (E659) for a `sostenuto` pedal (S., E65A, when it also has `abbreviated`). Its line starts
    half a staff space after the width of that sign (`View::DrawPedalLine`, with `pedal->GetPedalGlyph()`). Upstream
    starts a `pedline` after the width of Ped., whatever the sign, so its line overlaps a wider Sost. and leaves a gap
    after a narrower P. or S. This is not under `markFixes`: it reaches every `pedline`, which MusicXML makes only with
    `markFixes`, and an MEI `pedline` or `pedstar`.
  - The pedals of one staff without `default-y` share one height in a system (one `vgrp`), set by the lowest of
    them, and Ped. reaches lower than a line's hook. So with `markFixes` a Ped. sign lowers that system's pedals on
    the staff by about 1.2 staff spaces (220 units at 180 a staff space), unless another of them already draws a
    sign there.
- **Pedal lines keep their stops.** Upstream ends a pedal line at the first listed pedal on its staff that is not a
  start, wherever it is, and keeps listed a stop that no start took. So after a line with a `change`, whose stop
  then has no start, every later pedal line on that staff is lost. Upstream also reads a `<pedal>` only from a
  direction's first `<direction-type>`, so a pedal line written after `<words>` (as Folio's reader writes one whose
  words are not "Ped.") makes no `pedal`; its stop has no start, and every later line on that staff is lost the same
  way. With `markFixes`, a pedal that is not a start ends only a start before it in the score, a stop that no start
  took leaves the list at the end of its measure, and a `<pedal>` is read from any of its direction's
  `<direction-type>`s (see "How a stop is paired with its start", Pedal lines). The pairing correction runs after
  import, in `PreparePedalsFunctor` (`preparedatafunctor.cpp:983-1027`), so it also applies to MEI input loaded with
  `markFixes`; with the next correction, it is where the option is read outside the importer.
- **A pedal line through its changes.** Upstream ends a pedal line at its first `change` and draws nothing after it,
  so a line with changes stops at the first one. With `markFixes`, a change that ends a line starts the next piece,
  which runs to the next change or the stop, so the line goes on through its changes; the two pieces meet in a notch
  (an inverted V) one staff space wide and one high, on the side the hooks are on, in place of the closing and
  opening hooks (`View::DrawPedalLine`; its two slanted strokes are SVG `polygon`s of the line's thickness). Each
  piece is drawn in its own pedal's group, so a change's group holds the falling half of its notch and the piece
  after it. A change's `relative-x` moves the notch whole: it is the `endho` of the piece before and the `startho`
  of its own. On a Signs and line pedal, a change draws the notch and no sign, whether it is written `sign="yes"` or
  `"no"`. A change with no stop after it before the next line on its staff starts no piece: the line ends at it with
  its hook, and a `pedline` change draws its star and Ped., as without `markFixes`. The pairing is in
  `PreparePedalsFunctor` (see "How a stop is paired with its start", Pedal lines), and the flags it sets are
  `Pedal::EndsAtNotch` and `Pedal::StartsAtNotch`; `View::DrawPedal` draws no sign for a `pedline` change that starts
  a piece. MEI input loaded with `markFixes` is paired the same way.
- **A chord symbol on its own staff.** Upstream puts every `harm` it makes from a `<harmony>` on a list that the next
  `<note>` read empties, giving each the note's staff (`iomusxml.cpp:4604-4609`), whatever the `<harmony>`'s
  `<staff>`. Its measure and beat are set when it is read. So a chord symbol written for the bass staff before a
  treble note is drawn above the treble staff; one that no note follows in its part takes the staff of the next
  part's first note, and is drawn on that staff, in its own measure; and one that no note follows in the score has
  no staff, and is drawn on none in a measure of more than one staff. With `markFixes`, a `<harmony>` with `<staff>`
  takes that staff of its part (its `<staff>` plus the staves of earlier parts, as a direction's) when it is read,
  and is not put on the list (`iomusxml.cpp:3253-3263`), so no note changes it. The `<staff>` is not checked: one that
  is not a staff of its part (0, empty, or past the part's last staff) puts the chord symbol on no staff, or on a staff
  of another part (`:3257-3259`), without an error. Write only a staff of the part. A `<harmony>` without `<staff>`
  still takes the next note's staff. A figured bass (`<figured-bass>`, which has no `<staff>`) is not changed.
- **Hidden chord degrees.** Upstream adds every `<degree>` of a `<harmony>` to its text, in parentheses after the
  kind, whatever its `print-object`. So a chord written with its whole suffix in `<kind text>` and its degrees
  hidden, as Folio's Composer writes one, draws its alteration twice: `Cm7♭5(♭5)`. With `markFixes`, a
  `<degree print-object="no">` adds no text (`ConvertDegreeToText`, `iomusxml.cpp:5848-5851`); when every degree is
  hidden, there are no parentheses. Printed degrees draw as before.
- **String numbers on a normal staff, circled.** Upstream reads a `<technical><string>` only on a tablature staff,
  where it gives the note its course with the `<fret>`, and drops it on any other staff (`iomusxml.cpp:4018-4028`), so
  a string number, as Folio's reader exports one at the start of a string-number line, draws nothing. With
  `markFixes`, on a staff that is not tablature, it makes a `fing` as a `<fingering>` does (`:4000-4014`): on the
  note, on its staff, placed by its `placement`, with the id `<note id>.string` (see "Mark ids"). The `fing` holds its
  number in a `rend` with `rend="circle"` (`:4029-4043`). The engine needed no change to draw it: `View::DrawFing`
  draws a `fing`'s text and then its enclosure (`view_control.cpp:2149`), and `View::DrawTextEnclosure` draws a
  circled `rend` as a circle when its text is taller than wide, as a one-digit number is, and otherwise as an ellipse
  a quarter wider (`:3312-3323`); MEI input with such a `fing` already drew the circle. A string number and a
  fingering on one note are two `fing`s, stacked as two fingerings are. A tablature staff is unchanged, and a
  `<string>` with no number (invalid MusicXML) is still dropped: an empty circled `rend` has no content box, so its
  circle would be drawn far off the page. So is a `<string>` whose `<technical>` also holds a `<fret>`, on any
  staff: MusicXML defines `<fret>` for tablature, and the pair, which some guitar programs write on every note of
  a standard staff, is tablature data, not a string number meant to be printed. Folio writes no `<fret>`.
- **Arpeggio offsets.** Upstream reads no offsets on an arpeggio, and the fork reads those of every other mark drawn
  at a point without the option (see "MusicXML offsets"). An arpeggio's would change a parity score: Folio's reader
  exports a non-arpeggio bracket on the right of its chord as `<non-arpeggiate relative-x="20">` on its bottom and
  top notes, which upstream draws on the left, and `folio-export/keyboard-signs-bracket-right-score` carries one. So
  only with `markFixes` does an `<arpeggiate>` that makes an `arpeg` give it its `relative-x`/`relative-y` as
  `ho`/`vo` (`iomusxml.cpp:4509-4514`).
  - A `<non-arpeggiate>` gives none, with or without `markFixes`, so the reader's right bracket is still drawn on the
    left of its chord, as upstream draws it. Read, its `relative-x="20"` moves the bracket 2 staff spaces right, which
    does not clear the chord: `View::DrawArpeg` draws the bracket as three rects, its stroke a staff space left of the
    note heads and its hooks, half a staff space long, pointing right at them (`view_control.cpp:1565-1571`). So
    moved, its stroke lands about 0.2 staff space inside the right edge of a chord of quarter notes, and its hooks
    still point right. A bracket on the right needs an encoding of its own.
- **Brackets below, hooks up and arrowheads.** Upstream's importer gives the `bracketSpan` of a `<bracket>` or
  `<principal-voice>` no placement, and upstream places every `bracketSpan` above the staff. It draws a hook down at
  each end whose `line-end` is not `none`, whatever its value, so `up` and `arrow` draw that hook too; and it draws a
  `<bracket>` with no `line-type` (MusicXML's default is solid) as its two hooks and no line, since the importer then
  sets no `lform` and `View::DrawBracketSpan` draws a line only with one. So a bracket that Folio's reader exports
  below the staff is drawn above it, with its hooks down whatever its `line-end`, and an arrow is drawn as a hook.
  With `markFixes`:
  - the importer gives the `bracketSpan` of a `<bracket>` or `<principal-voice>` its direction's `placement` as `place`
    (`MusicXmlInput::ReadMusicXmlDirection`), and a `bracketSpan` is placed by its `place` (`FloatingPositioner`), so
    one written `placement="below"` is drawn below the staff, and still moves by its offsets as the table in "MusicXML
    offsets" says;
  - `View::DrawBracketSpan` draws each end by its `line-end`: `up` (`angleup`) a hook up, `down` (`angledown`) a hook
    down, and `arrow` a filled arrowhead (an SVG `polygon`) one staff space long and one wide, whose tip is the line's
    end, and no hook: a start's arrowhead points left, a stop's right. `none` draws nothing, and any other symbol a hook
    down, as upstream: `both`, an end with no `line-end`, and a principal-voice line's `H` or `N`;
  - the importer gives a `<bracket>` with no `line-type` `lform="solid"`, so its line is drawn. The view is unchanged:
    a `bracketSpan` with no `lform` (a principal-voice line, which has no `line-type`, or an MEI `bracketSpan` written
    without one) still draws its hooks and no line.

  Limits: a `wavy` line is drawn solid, as upstream draws it (`View::DrawBracketSpan` draws no wavy line). MusicXML has
  one arrow, drawn filled: Folio's reader exports its white arrowhead as a plain arrow, so it is drawn filled too. A
  `both` end is a hook down, not a stroke both ways. `place` on a `bracketSpan` is outside MEI's schema; Verovio reads
  and writes it, and the positioner reads it with or without `markFixes`, so an MEI `bracketSpan` with
  `place="below"` is drawn below (see the change log). Its ends are drawn by their symbol only with `markFixes`.

- **Octave shifts by time.** Upstream's importer displaces the notes it reads between an `<octave-shift>`'s start and
  its stop, in document order, and ends the line at the last note read before the stop. MusicXML writes a measure's
  voices one after another (voice 1, `<backup>`, voice 2), so under an octave line over two voices, notes of voice 2
  before the start in time are displaced and notes in its time written after the stop are not, and a stop written
  after voice 2 ends the line at voice 2's last note read. With `markFixes`, the notes displaced are those of the staff
  whose onsets lie from the start's position to before the stop's, in any voice, and the line runs from the first to
  the last of them in time. A direction's `<offset>` does not move an octave line's start or stop in time; a
  cross-staff note follows the staff it is drawn on.
  - A note's onset is its measure and its position there: the measure's time read so far, in quarter notes (over
    `<divisions>`), so a chord's notes have their chord's and a grace note goes with the note it precedes. An octave
    shift's start and stop are where their direction is written. The importer keeps them as it reads, with each note's
    voice (its layer's `n` and that layer's staff), and once every part is read (a stop in a later part can close an
    octave by its `number`), `DisplaceOctavesByTime` sets each note's `oct` and `oct.ges`. With `markFixes`, a line
    whose notes are all in one voice starts and ends where it does without it, rests included. A line over notes in
    two or more voices starts at its first note in time and ends at its last, so one written to start or end over a
    rest starts or ends at the nearest note inside it. Of notes at one position, the first read starts such a line and
    the last read ends it. A grace note is at the position of the note it precedes: one written just before the
    start's direction, at the start's position, is displaced (and can start a line over two or more voices), and one
    written after a measure's last note, before a stop at the barline, is at the stop's position and is not displaced.
  - The stop is read as without the option: it closes every octave still open on its staff or with its `number`, and
    its `relative-x` moves the end that time finds. An octave shift whose time holds no note keeps the `startid` and
    `endid` it was read with. One that no stop closes displaces the notes of its staff from its start to the end of its
    part, as upstream does, and has no `endid`. A note in the time of two octave shifts is displaced by the one that
    starts later (at one position, the one read later), as upstream's takes the later start's.

**On by default:**

- **MEI input:** an MEI `<breath>` with `glyph.num` or `glyph.name` draws that glyph (upstream: a comma), and an MEI
  stress or unstress draws (upstream: nothing): an `<artic artic="stress|unstress">`, or the same value in a
  `<note artic>` or `<chord artic>`, which makes such an `artic` too. It is placed outside the staff, as an accent is;
  one that also names a glyph (`glyph.num` or `glyph.name`) drew that glyph upstream too, but placed as a mark inside
  the staff. Two things follow, as for an accent, whether or not it names a glyph: a slur that starts on a note whose
  first `artic` it is no longer takes the portato start (`slur.cpp:1132`), and a later mark on its side of the note
  stacks beyond it (`adjustarticfunctor.cpp:64-79`). And an MEI `gliss` with `vo` is drawn moved by it (upstream:
  drawn without it; see the change log for `View::DrawGliss`).
- **Any input that names the tick or up-bow glyph:** the two glyphs added to Bravura, Petaluma and Gootville are
  found wherever a file names them: a MusicXML `<symbol>` or `smufl` attribute, or an MEI `glyph.name` or `glyph.num`
  on any element. Such a mark draws that glyph in those fonts (upstream finds none, and draws nothing or the
  element's usual glyph). Folio writes no such file, and none is in the parity corpus.

These, the offsets on marks drawn at a point and lines' `relative-y` (see "MusicXML offsets"), which move only a mark
or line that writes one, are this release's only drawing changes outside `markFixes`.

## Text size (`textSize`)

Upstream sizes all of a score's text with one option, `lyricSize` (in MEI units; 4.5 by default, from 2 to 8): its
lyrics and every other text. Folio's Composer sizes a score's lyrics and its other text apart, so the fork adds a
second option.

- **The option.** `textSize` (a double in MEI units, as `lyricSize`; from 0 to 8, default 0) is the size of every text
  that is not a lyric. 0 means unset: that text then takes `lyricSize`, as upstream, so without the option every font
  is the size it was. A size above 0 and under 2 is drawn as 2, the smallest `lyricSize` allows.
  `Doc::UpdatePageDrawingSizes` sets the text size (`unit` × `textSize`, or the lyric size when it is 0), and
  `Doc::GetDrawingTextFont` gives the font at it, as `GetDrawingLyricFont` gives the lyric font. Folio's parity check
  (`npm run parity:verovio`) never sets it.
- **What it sizes.** Every text the views drew at the lyric size but a lyric's:
  - words (`dir`), dynamics written as text, rehearsal marks, tempo, chord symbols and figured bass (with the height
    of a figured bass's lines), and ending labels;
  - fingering (`fing`), at `fingeringScale` (0.75 by default) of the text size, where upstream takes that scale of
    the lyric size;
  - staff labels (with the space between a staff's layer labels), measure numbers (with their height above the
    staff), the header and footer text with no size of its own (a credit with no `font-size`, Folio's page numbers
    and running head: see "Credits" and "Page numbers and running head"), a guitar tablature's fret numbers, and the
    editor cursor's label.

  A text with a size of its own keeps it: a `rend` or `symbol` with a numeric `fontsize` (a music glyph in it aside:
  see below), a credit with a `font-size`. A relative size (a term such as the page number's `small`, or a percentage) is taken from the text size. A dynamic
  of letters alone (`f`, `mf`) is drawn in the music font at its staff's size, by neither option.
- **What `lyricSize` still sizes.** Syllables with their hyphens, extenders and elisions, the space between verses,
  and a verse's label. Without `textSize`, it sizes every text above as well.
- **Music glyphs in text.** A music glyph drawn inside text (a metronome's note, a chord symbol's or a figured bass's
  accidental, the letter of a dynamic written with words, such as the f of "più f", or a `rend` or `symbol` with
  `glyph.auth="smufl"`) is sized from its text's size by the ratio of the music font's size to the text size
  (`Doc::GetMusicToTextFontSizeRatio`), where upstream takes the ratio to the lyric size. So under `textSize` a text
  and its glyphs are drawn as `lyricSize` alone draws them at that size, and a glyph in text with no size of its own
  keeps the music font's size. In a syllable or a verse's label, a `rend` or `symbol` takes the lyric size's ratio, as
  before (`TextDrawingParams::m_lyric`, set by `View::DrawSyl` and `View::DrawLyricElement`).
- **Measure numbers.** The engine's controls for them are the option `mnumInterval` (0, the default: a number at the
  start of each system, but not on a measure numbered 0 or 1; n: on each measure whose number is a multiple of n) and
  MusicXML's `<print><measure-numbering>none</measure-numbering>`, which hides every measure number of the score
  (`MusicXmlInput::ReadMusicXmlPrint`). The importer reads no other value: `system` and `measure` are not read. A
  number is drawn at 0.8 of the text size, or at its own `fontsize`.

## Building

Needs Docker (Linux containers) and Git; nothing else is installed on the host. From the repository root:

```sh
bash folio/build.sh <N>
```

`<N>` is the Folio build number. The script writes

- `folio/dist/verovio-<upstreamVersion>-folio.<N>.tgz`, the npm package `verovio` at version
  `<upstreamVersion>-folio.<N>`, with the same files and `exports` as the upstream npm package, and
- `folio/dist/verovio-<upstreamVersion>-folio.<N>.build.txt`, a record of the source commit, the Emscripten
  image, the version the WebAssembly reports, and the tarball's sha512 and npm `integrity` value.

It builds the **committed** source at `HEAD` and refuses to run with uncommitted changes to tracked files, so a
tarball always names exactly one commit. Commit a change before building it. A full build takes about four
minutes on a 32-core machine.

Run it from a normal clone, not from a linked worktree (`git worktree add`). The script mounts the repository's
git directory into the container and checks the commit out from a copy of it; a linked worktree's git directory
holds only that worktree's `HEAD` and index, not the objects, so the checkout inside the container fails.

### How the build works

1. On the host, the script checks the work tree is clean and reads the image from `folio/emsdk.version`.
2. It starts the pinned image with `docker run --rm --platform linux/amd64`. The repository's `.git` directory
   is mounted read-only (with `pwd -W` under Git Bash, so Docker Desktop gets a Windows path) and `folio/dist/`
   is mounted for the output.
3. Inside the container it copies `.git` to `/build` and checks out `HEAD` there with `core.autocrlf=false`.
4. It copies `folio/npm-package-lock.json` to `emscripten/npm/package-lock.json`, sets `SOURCE_DATE_EPOCH` to
   the commit time, and runs upstream's `emscripten/buildNpmPackage` unchanged.
5. It checks every expected output exists, that the build log has no failure, and that the WebAssembly loads
   in Node and reports `<upstreamVersion>-<commit>`.
6. It sets the package version with `npm pkg set version=<upstreamVersion>-folio.<N>`, runs
   `npm pack --pack-destination /out`, and prints the image reference and the tarball's sha512.

### Decisions and workarounds

No upstream file is patched for the build. Each workaround lives in `folio/build.sh`:

- **Build from a container-side checkout, not the bind mount.** Git for Windows checks files out with CRLF line
  endings by default (`core.autocrlf=true`); upstream's `buildNpmPackage` then fails in Linux, and the embedded
  resources (fonts, CSS) would carry CRLF into the library. Compiling over a Windows bind mount is also several
  times slower. Checking `HEAD` out inside the container from a copy of `.git` avoids both and keeps the
  Windows checkout untouched.
- **Build only committed source.** Follows from the point above, and it means a tarball's version string names
  the commit that produced it: the WebAssembly reports `6.4.1-<abbreviated commit>`, as upstream's reports
  `6.4.1-fbe8f46`.
- **Read the build log.** `emscripten/buildToolkit` exits with 0 even when compiling or linking fails, and each
  of its three runs overwrites `emscripten/build/verovio.js`, so a failed link would silently package another
  variant. The script fails on `Failed.` or `make: ***` lines in the log and checks the two modules differ.
- **Pin the npm build tools.** `emscripten/npm` has no lockfile upstream (it is gitignored), so `npm install`
  takes whatever rollup and TypeScript are newest. `folio/npm-package-lock.json` was resolved with
  `npm install --package-lock-only --before=2026-11-03T18:34:16Z`, the time verovio 6.4.1 was published to npm.
  With it, `dist/verovio.mjs`, `dist/verovio.cjs` and every file under `dist/types/` are byte-identical to the
  published 6.4.1 package.
- **`SOURCE_DATE_EPOCH`.** The Humdrum library prints `__DATE__`; clang reads the date from
  `SOURCE_DATE_EPOCH`, set to the commit time, so rebuilding a commit gives the same bytes.
- **`--platform linux/amd64`.** The image tag is multi-platform; the build always uses the amd64 toolchain so a
  rebuild on an ARM machine uses the same compiler binaries (under emulation).
- **The Humdrum module stays in.** Folio does not use `verovio/wasm-hum`, but upstream's `buildNpmPackage`
  builds it unconditionally and the package's `exports` name it. Leaving it out would mean patching the upstream
  script and shipping an `exports` entry that points at nothing, so the package keeps it.

### Choosing the Emscripten image

`folio/emsdk.version` holds `emscripten/emsdk:<version>@sha256:<digest>`; Docker uses the digest, and the tag
says which release it is. The digest is the multi-platform index digest from Docker Hub.

For 6.4.1 the image is **`emscripten/emsdk:6.0.9`**. How it was chosen, on 2026-12-05:

- Upstream's CI (`.github/workflows/ci_build.yml` at `version-6.4.1`) uses `EM_VERSION: latest`, which names
  no version. At the tag (2026-11-03) the latest emsdk was 6.0.13. But CI does not publish the npm package:
  the WebAssembly in `verovio@6.4.1` embeds paths from the maintainer's machine
  (`/Users/…/projects/verovio_develop/…`, `/Users/…/tools/emsdk/…`), so it was built locally with
  `buildNpmPackage`.
- So the version was found by building the modularized module with candidate images and comparing the result
  with the published `dist/verovio-module.mjs` (the JavaScript glue, and the WebAssembly unpacked from it):
  - 6.0.13 and 6.0.12: the glue differs (6.0.13 adds a JavaScript compression pass; 6.0.11 changed the
    stdin and file-system code), and most function bodies differ.
  - 6.0.10, 6.0.8 and 6.0.7: the glue nearly matches, but the function count or most function bodies differ.
  - **6.0.9**: the glue is identical apart from five `EM_ASM` addresses, all shifted by the same 80 bytes;
    the type, import and function sections are identical; 5,088 of 8,441 function bodies are byte-identical,
    3,351 differ only in data addresses, and the remaining 2 are exactly the two functions that copy the
    default resource path, whose text depends on where emsdk is installed. Every difference comes from the
    build machine's file paths.
- Folio's parity check passes with both 6.0.13 and 6.0.9; 6.0.9 is pinned because it is the toolchain the
  published package was built with.

The image's amd64 manifest is `sha256:3ba391c5b1554e06f9af0a69652ff20919dff14e771619339dba988bd62574b5`
(emcc 6.0.9, commit `4e4223852a0835923411059a3929907d7df1232e`; Node 24.19.0, npm 11.17.0). For a new
upstream release, repeat the comparison: start from the emsdk release that was current when the npm package
was published and work backwards.

## Checking a build against upstream

Folio's `npm run parity:verovio` loads every MusicXML fixture in Folio's tests, Folio's own MusicXML export
of its notation fixtures, and generated solo, piano, choir and band scores in both this build and upstream
`verovio@6.4.1`. Every SVG page and the MIDI must be identical; only the "Engraved by Verovio <version>" line
may differ, and element ids are compared after renumbering them in order of first appearance, because the fork
keeps ids that upstream replaces with generated ones (see "MusicXML ids"). It skips Folio's engraving-catalogue
fixtures (`tests/fixtures/catalogue/`), which exercise exactly what the fork changes. Run it for every build:
a score that uses none of the fork's changes must engrave as upstream does.

## Releasing

1. Add the release line at the top of the change log and commit it. Build: `bash folio/build.sh <N>` on that clean,
   pushed commit.
2. Tag the commit `folio-<upstreamVersion>.<N>` and push the tag.
3. `gh release create folio-<upstreamVersion>.<N> folio/dist/verovio-<upstreamVersion>-folio.<N>.tgz
   --repo hawat1/verovio`, with the `.build.txt` record in the notes.
4. In Folio, install the release asset URL (`npm install <url>`); `package-lock.json` then holds its
   `integrity`, so `npm ci` fails loudly if the asset ever changes or disappears.

Builds are never published to the npm registry.

**Every `folio-*` tag and release is kept forever.** Each Folio release ships a notice
(`public/vendor/verovio/NOTICE.txt`) that points at one release here, its tarball and its source commit: that is
how Folio meets the LGPL's requirement to make the corresponding source available. Never delete or move a
`folio-*` tag, its GitHub release or the release's asset, even when a later build replaces it.

## Updating to a new upstream release

1. Fetch upstream tags: `git fetch https://github.com/rism-digital/verovio.git 'refs/tags/*:refs/tags/*'`.
2. Rebase this branch onto the new release tag: `git rebase --onto version-X.Y.Z version-6.4.1 folio`.
   Resolve conflicts in any changed upstream files and keep their modification notes. Rebasing rewrites the
   branch but never deletes the existing `folio-*` tags and releases: the tags keep the commits that shipped
   reachable, and they stay published (see "Releasing").
3. Choose the Emscripten image for the new release as described above and update `folio/emsdk.version`.
4. Regenerate `folio/npm-package-lock.json` from the new `emscripten/npm/package.json` with
   `npm install --package-lock-only --before=<the release's npm publish time>`, run in the pinned image.
5. Build with `bash folio/build.sh 1`. If the release has no Folio changes yet, run Folio's parity check
   against it. Then tag and release as above.
