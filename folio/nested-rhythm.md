<!-- Folio modification: file added by Folio on 2026-12-19. Not part of upstream Verovio. -->

# Nested tuplets and after-graces in Folio 6.4.1.15

## Two levels of tuplets

A tuplet can start or finish at the same note as another tuplet. Use distinct
`number` values for the two levels. Write starts from the outer level inward,
and stops from the inner level outward. Put the product of the two ratios in
the note's `time-modification`. To remove ambiguity, put each level's written
ratio in `tuplet-actual` and `tuplet-normal` on its own start.

For example, inside a triplet, a quintuplet in the time of four has
`actual-notes` 15 and `normal-notes` 8. Its own `tuplet-number` values
are 5 and 4, and the outer tuplet's values are 3 and 2. Each level contributes
its own factor to the performed time. A beam or chord can share a boundary
with a tuplet. Each visible bracket has its own space, including when both
are below the staff.

With only the product specified, the importer can recover the inner ratio
from an already open outer tuplet. For two bare starts at once, it looks
for a following note that belongs only to the outer tuplet. A square product
such as 9 in the time of 4 can also indicate matching 3 in 2 tuplets. A product
alone cannot uniquely describe every pair of ratios. Write explicit ratios
for reliable interchange.

## A grace group after the note

For each note in an unslashed group, use `<grace steal-time-previous="0"/>`
to attach it to the preceding note or chord in the same voice. A positive
percentage specifies a share of that note's duration. The first grace sets
the group's share. Use the same value for each member. An unmarked unslashed
group at the end of a voice in a measure also attaches to its last sounded
note if there is no intervening rest. In the middle of a measure unmarked
graces still lead into the following note. Slashed graces and those specifying
`steal-time-following` or `make-time` keep their existing behavior.

In [MEI](https://music-encoding.org/guidelines/v5/elements/graceGrp.html),
`<graceGrp attach="pre">` names the preceding event. The group stays near
its host when a system stretches. In the timemap and MIDI, the tones of a
chord end together when the ornament begins. Zero requests the usual short
grace duration with a cap of half the available time. An explicit share
is limited to 95 percent to leave some of the host audible. When a slashed
pickup follows, the two groups sound consecutively before the beat.

## Regression checks

The Folio application exercises these cases in
`tests/engraving-nested-rhythm.test.ts`. It checks the imported MEI,
coordinates before and after relayout, and attack and release times.
Compare existing scores against the preceding package with identical options
and stable IDs. The renderer needs no new option to accept either notation.
