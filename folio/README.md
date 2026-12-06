<!-- Folio modification: file added by Folio on 2026-12-05. Not part of upstream Verovio. -->

# Verovio for Folio

This `folio` branch of [hawat1/verovio](https://github.com/hawat1/verovio) is the build of
[Verovio](https://github.com/rism-digital/verovio) that Folio's Composer runs. It starts at the upstream
release tag `version-6.4.1` (commit `fbe8f4695ab0a123cb096e0cf92354b44f7a2fb8`) and adds this `folio/`
directory. Everything outside `folio/` is upstream Verovio, except for the changes listed in the change log
below.

Folio installs the npm package this branch builds, attached to a GitHub release on this fork. Folio's app
build never compiles C++.

## License

Verovio is licensed under the GNU Lesser General Public License, version 3 only (LGPL-3.0-only). This branch
does not change the license. `COPYING` and `COPYING.LESSER` at the repository root are the license texts.

Every file Folio adds lives under `folio/` and starts with a note naming Folio's addition and its date, where
the file format allows a comment. Every upstream file Folio changes gets a modification note in the file and a
line in the change log below.

## Change log

One line per change to upstream files, newest first, with its date.

- (none yet: the source outside `folio/` is identical to upstream `version-6.4.1`)

## Building

Run `bash folio/build.sh <N>` from the repository root, where `<N>` is the Folio build number. It needs Docker
and Git only; it runs Verovio's own `emscripten/buildNpmPackage` inside a pinned Emscripten image and writes the
npm package `folio/dist/verovio-<upstreamVersion>-folio.<N>.tgz`. See "How the build works" below.

## Updating to a new upstream release

1. Fetch upstream tags: `git fetch https://github.com/rism-digital/verovio.git 'refs/tags/*:refs/tags/*'`.
2. Rebase this branch onto the new release tag: `git rebase --onto version-X.Y.Z version-6.4.1 folio`.
   Resolve conflicts in any changed upstream files and keep their modification notes.
3. Check which Emscripten version the new release was built with (see "Choosing the Emscripten image") and
   update `folio/emsdk.version` if it changed.
4. Build with `bash folio/build.sh 1`, run Folio's parity check (`npm run parity:verovio` in Folio) if the
   release has no Folio changes yet, then tag and release as described in "Releasing".
