# Page ranges and active signatures in folio-6.4.1.13

The source branch is `feature/composer-page-layout`, based on the .12 release. The build uses
`folio13-wip` on the fork when ready. Folio consumes only the tested, tagged archive.

1. Expose `layoutMap()` through the C++, C and both JavaScript bindings. Each system has inclusive,
   zero-based XML measure indices. Count the whole source interval for a multi-measure rest. Check
   pickups and nonconsecutive printed numbers, empty input, multiple pages and repeated layout.
2. Add `pageNumberStart` with default 1. The decision to suppress the first printed number uses the
   score page. Check pages 3 and 4 of a two-page excerpt, with both values of `pageNumbersFirst`.
3. Test a 24-bar violin part in D major with Vn. as the short label and a meter-only change to 3/4
   at bar 9. Use Bravura, unit 9, page 1210 by 2330, standard margins, no running text. The only
   permitted change to a reference engraving is the automatic system breaks of `w-key-meter.musicxml`
   with `systemHeaders` enabled. The previous native build starts systems at bars 1, 3, 6, 9,
   12, 16, 20 and 24. Expect 1, 3, 6, 9, 12, 15, 18, 21 and 24. Keep the encoded twin at 1, 3, 6,
   9, 11, 14, 17, 20 and 23. Check the clef, two sharps, time and instrument name at the starts.
   Keep changes of label for the later instrument-change build.
4. Check the width independently. The old native layout gives 11100 units of usable line width,
   941 for Vn., 663 for the clef, 575 for the two sharps and 2263 for a regular bar of 3/4.
   Four bars require 11231 and three need 8968. The initial meter change adds 489. An encoded
   three-bar system should preserve the measured 1238-unit repeated signature.
5. Profile a 30-staff, 150-bar orchestra with 36,000 notes. Start with the largest repeated work
   in the native samples. Require SVG, MIDI and page boundaries to agree before accepting a speedup.
   Run the separate upstream, mark and page comparisons on the release package as well as the
   engraving catalogue. Retain prior release packages and sources.
