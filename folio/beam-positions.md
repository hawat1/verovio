<!-- Folio modification added 2026-12-19. -->

# Beam positions in MusicXML

In `folio-6.4.1.16` a `<stem default-y="30">up</stem>` at the start or
end of a primary beam puts that stem's visible tip three spaces above
the top staff line. Each endpoint uses its own staff, including when
the beam runs between staves. Zero is on the line. Negative numbers
are below it. Values must be finite and within 100 staff spaces of the
line. A chord uses its first specified endpoint in document order.

Either end can be set alone. Removing one value lets the engraver
choose that end while keeping the other. With no stored end, the
usual beam position and slope rules apply. Grace groups and tablature
keep their original behavior. The change needs no option.

The reader stores the height on the note or chord separately from
the generated stem. Layout and relayout keep the value. The renderer
uses the ordinary choice of stem direction and the inset at the edge
of the beam, then places the end and fits the other stems to the new
slope. Coordinates on inner stems do not steer the beam. Multiple
beams, secondary breaks, rests, and the usual clearance for tremolo
slashes still apply. Across a system break the two outer ends retain
their heights. A lone stem on a line gets a horizontal extension.

The source document is MusicXML. Like the other drawing controls in
this fork, these endpoints are intended for rendering a fresh copy of
the MusicXML. There is no corresponding private MEI extension and a
round trip through MEI cannot be used to store the heights.

## Checks

Folio's `tests/engraving-beam-positions.test.ts` measures stems and
polygons in the SVG against the actual staff lines. It covers one
and two stored ends, zero, chords, relayout, beams spanning staves
and barlines, breaks leaving one to three notes on either line,
automatic controls, and identical timing and MIDI.

For the existing catalogue score `stem-length-beamed.musicxml`,
the primary beams b1–b4, b5-e4–b6 and t1-e4–t2-f4 now follow their
explicit coordinates. The new `beam-ends.musicxml` fixture exercises
nineteen stored tips. Clearing just those endpoint attributes from
each file reproduces the preceding release's drawing.
