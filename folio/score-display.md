<!-- Folio modification: file added by Folio on 2026-12-19. Not part of upstream Verovio. -->

# Instrument displays and SVG coordinates in Folio 6.4.1.14

## Follow a player's instrument changes

With `instrumentChanges: true` the MusicXML importer reads `part-name-display` and
`part-abbreviation-display` inside `print`. At a system start the last value at or before
that measure applies. The two names change independently. A change between two starts
does not force a break or change the label at the beginning of the current system.

For example, the following entry in a player's measure changes later system labels to Picc.

```xml
<print>
  <part-name-display><display-text>Piccolo</display-text></part-name-display>
  <part-abbreviation-display><display-text>Picc.</display-text></part-abbreviation-display>
</print>
```

To hide either display use `print-object="no"` on it. Supply a new visible display to bring
it back. Changing the printed name leaves the sounding pitch, MIDI program and musical
content alone. The importer keeps these changes for layout. MEI export does not encode the display changes.

The label belongs to the player. A keyboard has one name across both staves. The system
margin tracks the widest active label as players change, including a switch back to a shorter
name. An outer ensemble bracket sits outside inner brackets and braces. A clef in one hand
can align with the original beat inside a long note while that note keeps its full duration.

## Request compact SVG coordinates

For a score editor set both `svgBoundingBoxes: true` and `svgCompactBoxes: true`. This
replaces the diagnostic rectangle group for a measured object with an attribute on the object.

```xml
<g id="n1" class="note" data-folio-box="140 -75 330 810">…</g>
```

The values are the rectangle's x, y, width and height in the same coordinate system.
A consumer can read them, then remove the attribute before displaying the SVG. Groups
without their own rectangle may need the union of child bounds. A graphic resumed later
keeps the most recent rectangle and the original stacking order. Requesting content boxes
retains the diagnostic format. The compact switch does nothing when bounding boxes are off.

## Verification

The Folio tests for this build cover a held note and mid-bar clef, an ensemble with nested
groups, a single staff changing instruments, a two-staff keyboard changing instruments,
and the coordinates and visible SVG returned by the two box formats. The instrument tests
repeat the layout with both cache settings. The drawing checks include lyrics, hairpins,
dynamics and pedal lines that continue in an existing graphic.

With fixed XML IDs and raw SVG, the source build rendered 104 scores on 212 pages.
The editor's SVG and coordinates matched on every page after reading the respective
box formats. The MIDI also matched. Renderer output for the pages fell from 26,533,532
bytes to 17,347,455 bytes. Both modes rejected the unsupported multimetric fixture.
