#!/usr/bin/env bash
# Folio modification: file added by Folio on 2026-12-05. Not part of upstream Verovio.
#
# Builds the verovio npm package for Folio from the committed source at HEAD.
#
#   bash folio/build.sh <N>
#
# Runs Verovio's own emscripten/buildNpmPackage inside the Emscripten Docker image pinned in
# folio/emsdk.version, sets the package version to <upstreamVersion>-folio.<N>, and writes
#   folio/dist/verovio-<upstreamVersion>-folio.<N>.tgz        the npm package
#   folio/dist/verovio-<upstreamVersion>-folio.<N>.build.txt  what it was built from, and its hashes
# Needs Docker and Git. See folio/README.md for why each step is done the way it is.
set -euo pipefail

die() {
  echo "folio/build.sh: $*" >&2
  exit 1
}

# ---------------------------------------------------------------------------------------------------------------
# Inside the container: build, check, pack. Started by the host part below; not meant to be run by hand.
# ---------------------------------------------------------------------------------------------------------------
if [[ ${1:-} == --inside ]]; then
  : "${FOLIO_BUILD_NUMBER:?}" "${FOLIO_COMMIT:?}" "${FOLIO_EMSDK_IMAGE:?}"
  cd /build

  # The Humdrum library prints __DATE__; clang takes it from here, so rebuilding a commit gives the same bytes.
  SOURCE_DATE_EPOCH=$(git log -1 --format=%ct)
  export SOURCE_DATE_EPOCH

  # Pinned versions of the npm build tools (rollup, typescript); upstream keeps no lockfile.
  cp folio/npm-package-lock.json emscripten/npm/package-lock.json

  echo "== Running upstream emscripten/buildNpmPackage"
  log=/tmp/buildNpmPackage.log
  (cd emscripten && ./buildNpmPackage) 2>&1 | tee "$log" || die "emscripten/buildNpmPackage failed"
  # buildToolkit exits 0 even when compiling or linking fails, so read its log as well.
  if grep -E -n '^ Failed\.|make(\[[0-9]+\])?: \*\*\*' "$log"; then
    die "the upstream build reported a failure (lines above)"
  fi

  dist=emscripten/npm/dist
  for f in verovio-toolkit-wasm.js verovio.mjs verovio.cjs verovio-module.mjs verovio-module-hum.mjs \
    types/index.d.ts types/esm/index.d.mts types/wasm/index.d.mts types/wasm-hum/index.d.mts; do
    [[ -s $dist/$f ]] || die "missing build output $dist/$f"
  done
  # Each buildToolkit run overwrites build/verovio.js; a failed link would leave the previous variant behind.
  if cmp -s "$dist/verovio-module.mjs" "$dist/verovio-module-hum.mjs"; then
    die "verovio-module.mjs is a copy of verovio-module-hum.mjs; the non-Humdrum link failed"
  fi

  cd emscripten/npm
  upstream_version=$(node -p 'require("./package.json").version')
  version="$upstream_version-folio.$FOLIO_BUILD_NUMBER"
  wasm_version=$(node --input-type=module -e '
    const { default: createVerovioModule } = await import("/build/emscripten/npm/dist/verovio-module.mjs");
    const { VerovioToolkit } = await import("/build/emscripten/npm/dist/verovio.mjs");
    const toolkit = new VerovioToolkit(await createVerovioModule());
    console.log(toolkit.getVersion());
    toolkit.destroy();')
  [[ $wasm_version == "$upstream_version"-* ]] || die "the WebAssembly reports version $wasm_version"

  npm pkg set "version=$version"
  tgz=$(npm pack --silent --pack-destination /out)
  [[ $tgz == "verovio-$version.tgz" ]] || die "npm pack wrote $tgz"

  sha512=$(sha512sum "/out/$tgz" | cut -d' ' -f1)
  integrity=$(node -e '
    const hash = require("node:crypto").createHash("sha512");
    console.log("sha512-" + hash.update(require("node:fs").readFileSync(process.argv[1])).digest("base64"));' "/out/$tgz")
  record="/out/verovio-$version.build.txt"
  {
    echo "package:          verovio@$version"
    echo "tarball:          $tgz"
    echo "sha512:           $sha512"
    echo "integrity:        $integrity"
    echo "source:           https://github.com/hawat1/verovio/tree/$FOLIO_COMMIT"
    echo "source commit:    $FOLIO_COMMIT"
    echo "wasm version:     $wasm_version"
    echo "emsdk image:      $FOLIO_EMSDK_IMAGE"
    echo "emcc:             $(emcc --version | head -n1)"
    echo "node, npm:        $(node --version), $(npm --version)"
    echo "platform:         linux/$(uname -m), SOURCE_DATE_EPOCH=$SOURCE_DATE_EPOCH"
    echo "built (UTC):      $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  } >"$record"
  chown "${HOST_UID:-0}:${HOST_GID:-0}" "/out/$tgz" "$record" 2>/dev/null || true

  echo
  echo "== Built folio/dist/$tgz"
  cat "$record"
  exit 0
fi

# ---------------------------------------------------------------------------------------------------------------
# On the host: check the inputs, then run the build in the pinned image.
# ---------------------------------------------------------------------------------------------------------------
[[ $# -eq 1 && $1 =~ ^[1-9][0-9]*$ ]] || die "usage: bash folio/build.sh <N>   (N = Folio build number, 1 or more)"
build_number=$1

command -v docker >/dev/null || die "Docker is required"
root=$(git rev-parse --show-toplevel) || die "run this inside the verovio repository"
cd "$root"

image=$(tr -d '\r\n' <folio/emsdk.version)
[[ $image =~ ^emscripten/emsdk:[0-9][0-9.]*@sha256:[0-9a-f]{64}$ ]] ||
  die "folio/emsdk.version must hold one line: emscripten/emsdk:<version>@sha256:<digest>"

# The package is built from the committed source at HEAD, so the tarball names exactly one commit.
if [[ -n $(git status --porcelain --untracked-files=no) ]]; then
  git status --short --untracked-files=no >&2
  die "commit or stash these changes first; the build uses the committed source at HEAD"
fi
commit=$(git rev-parse HEAD)
git_dir=$(git rev-parse --absolute-git-dir)

# Docker on Windows (Git Bash) needs Windows paths for bind mounts, and no MSYS path rewriting.
host_path() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
mkdir -p folio/dist
src_git=$(host_path "$git_dir")
out_dir=$(host_path folio/dist)

echo "== Building verovio from $commit"
echo "== Image $image"
MSYS_NO_PATHCONV=1 docker run --rm --platform linux/amd64 \
  -v "$src_git:/host-git:ro" \
  -v "$out_dir:/out" \
  -e FOLIO_BUILD_NUMBER="$build_number" \
  -e FOLIO_COMMIT="$commit" \
  -e FOLIO_EMSDK_IMAGE="$image" \
  -e HOST_UID="$(id -u)" \
  -e HOST_GID="$(id -g)" \
  "$image" \
  bash -euo pipefail -c '
    # Check out the commit inside the container, away from the bind mount: line endings stay as committed
    # (a Windows checkout may have CRLF), and compiling on the container filesystem is much faster.
    git config --global --add safe.directory "*"
    mkdir /build
    cp -a /host-git /build/.git
    cd /build
    git config core.autocrlf false
    git config core.bare false
    git reset -q --hard "$FOLIO_COMMIT"
    exec bash /build/folio/build.sh --inside'
