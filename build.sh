#!/usr/bin/env bash
# build.sh <demo> [ref-A] [ref-B] [web|native|all]      (build.sh -h for help)
#
# Builds gl4es at two refs of $GL4ES_REPO and links demos/<demo>/main.c
# against each. Refs not given come from demos/<demo>/refs (REF_A=, REF_B=).
#   web     (default)  site/<demo>/{index.html,a/,b/}       needs emcc
#   native             out/native/<demo>/{a,b,ref} + PNGs    needs Linux + Mesa;
#                      on macOS, only ref.png, from Apple's OpenGL
# gl4es builds are cached per commit under out/gl4es/<sha>/<target>, and built
# with -ffile-prefix-map so no local paths end up in the published pages.
# SANITIZE=address (native only) builds gl4es and the demo with ASan.
# AB_BUILD_ONLY=1 (native only) links the binaries without running them.
# Native runs end with a frame-time comparison of A and B (AB_BENCH_FRAMES).
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
GL4ES_REPO=${GL4ES_REPO:-$(cd "$here/.." && pwd)/gl4es}
JOBS=${JOBS:-2}
. "$here/harness/demos.sh"

usage() {
    cat <<USAGE
usage: build.sh <demo> [ref-A] [ref-B] [web|native|all]

Builds gl4es at ref-A and ref-B (default: demos/<demo>/refs) and the demo
against each.

demos (default A -> B):
$(list_demos "$GL4ES_REPO" "$here")

targets:
  web      (default) site/<demo>/ A/B page; needs emcc (source emsdk_env.sh)
  native   out/native/<demo>/{ref,a,b}.png, headless; needs Linux + Mesa
           (on macOS: only ref.png, from Apple's OpenGL)
  all      both

environment:
  GL4ES_REPO=<dir>     gl4es checkout (now: $GL4ES_REPO)
  JOBS=<n>             parallel make jobs (now: $JOBS)
  SANITIZE=address     native: build gl4es and the demo with ASan
  AB_BUILD_ONLY=1      native: link, don't run
  AB_FRAME_T=<s>       native: time to render the screenshot at (default 1)
  AB_BENCH_FRAMES=<n>  native: frames per side for the timing (default 600; 0: skip)
  GL4ES_WEB_URL=<url>  GitHub base for the gl4es commit links (default: origin)
  AB_WEB_URL=<url>     GitHub base for the demo source links (default: origin)

see also:
  crashtest.sh <demo> [ref-A] [ref-B]   ASan A/B verdict (Linux)
  run-x11.sh <demo> [--t <s>]           ref, A, B in X11 windows (Linux)

examples:
  ./build.sh 01-rasterpos                      web page, default refs
  ./build.sh 01-rasterpos master my-branch     web page, other refs
  JOBS=2 ./build.sh 01-rasterpos native        headless screenshots
USAGE
}
case ${1:-} in
''|-h|--help) usage; [ -n "${1:-}" ]; exit ;;
esac
demo=$1
shift
target=web
refs=()
for arg in "$@"; do
    case $arg in
    web|native|all) target=$arg ;;
    *)              refs+=("$arg") ;;
    esac
done
[ ${#refs[@]} -le 2 ] || { usage >&2; exit 1; }

demo_dir=$here/demos/$demo
[ -f "$demo_dir/main.c" ] || { echo "no such demo: $demo" >&2; echo "demos:" >&2; list_demos "$GL4ES_REPO" "$here" >&2; exit 1; }
default_ref() { sed -n "s/^$1=//p" "$demo_dir/refs" 2>/dev/null; }
ref_a=${refs[0]:-$(default_ref REF_A)}
ref_b=${refs[1]:-$(default_ref REF_B)}
[ -n "$ref_a" ] && [ -n "$ref_b" ] || { echo "no refs given and none in $demo_dir/refs" >&2; exit 1; }

sha_of() { git -C "$GL4ES_REPO" rev-parse --verify "$1^{commit}"; }

# build_gl4es <sha> <web|native>  ->  prints the path of libGL.a
build_gl4es() {
    local sha=$1 kind=$2
    local root=$here/out/gl4es/$sha
    local lib=$root/$kind/lib/libGL.a
    if [ ! -f "$lib" ]; then
        if [ ! -d "$root/src" ]; then
            mkdir -p "$root/src"
            git -C "$GL4ES_REPO" archive "$sha" | tar -x -C "$root/src"
        fi
        mkdir -p "$root/$kind"
        (
            cd "$root/$kind"
            case $kind in
            web)    emcmake cmake ../src -DNOX11=ON -DNOEGL=ON -DSTATICLIB=ON \
                        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
                        -DCMAKE_C_FLAGS="-ffile-prefix-map=$root/src/=gl4es/"
                    emmake make -j"$JOBS" ;;
            native*) cmake ../src -DNOX11=ON -DNOEGL=ON -DSTATICLIB=ON \
                        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
                        -DCMAKE_C_FLAGS="-ffile-prefix-map=$root/src/=gl4es/${SANITIZE:+ -fsanitize=$SANITIZE -fno-omit-frame-pointer}"
                    make -j"$JOBS" ;;
            esac
        ) >"$root/$kind.log" 2>&1 || { echo "gl4es $sha ($kind) failed, see $root/$kind.log" >&2; exit 1; }
        # the build puts libGL.a in <src>/lib
        mkdir -p "$(dirname "$lib")"
        mv "$root/src/lib/libGL.a" "$lib"
    fi
    echo "$lib"
}

sha_a=$(sha_of "$ref_a")
sha_b=$(sha_of "$ref_b")
# A full or abbreviated SHA is shown short; a branch or tag name as given.
label() { if [[ $1 =~ ^[0-9a-f]{7,40}$ ]]; then echo "${1:0:10}"; else echo "$1"; fi; }
label_a=$(label "$ref_a")
label_b=$(label "$ref_b")
# What each side is called on the pages, in the status line and window titles.
side_name() { case $1 in a) echo "A (original)" ;; b) echo "B (patched)" ;; esac; }
title=$(sed -n 's/^# *//p;q' "$demo_dir/README.md" 2>/dev/null || echo "$demo")

# Where the commits can be browsed: $GL4ES_WEB_URL, else the checkout's
# origin remote if it's on GitHub.
github_url() { # github_url <repo dir>  ->  https://github.com/owner/name, if origin is GitHub
    # Empty (not an error) outside a git checkout or without an origin remote.
    { git -C "$1" remote get-url origin 2>/dev/null || true; } \
        | sed -nE 's#^(git@github\.com:|https://github\.com/)([^/]+/[^/]+)$#https://github.com/\2#p' \
        | sed 's/\.git$//'
}
web_url=${GL4ES_WEB_URL:-$(github_url "$GL4ES_REPO")}
# And where this repo's demo source can be browsed: $AB_WEB_URL, else origin,
# on the current branch.
ab_url=${AB_WEB_URL:-$(github_url "$here")}
ab_branch=$(git -C "$here" rev-parse --abbrev-ref HEAD 2>/dev/null || echo main)

# The A/B page's pointer to the demo source.
source_html() {
    local tree=$ab_url/tree/$ab_branch blob=$ab_url/blob/$ab_branch
    if [ -n "$ab_url" ]; then
        echo "Demo source: <a href=\"$tree/demos/$demo\">demos/$demo</a>" \
             "(<a href=\"$blob/demos/$demo/main.c\">main.c</a>," \
             "<a href=\"$blob/demos/$demo/README.md\">README.md</a>," \
             "<a href=\"$blob/demos/$demo/refs\">refs</a>)" \
             "· <a href=\"$tree/harness\">harness</a>"
    else
        echo "Demo source: <code>demos/$demo/main.c</code> in gl4es-ab"
    fi
}

# The demo's tests, from main.c: each starts with a comment
#   /* test: NAME
#    * what it should look like */
# and runs to /* end test */. The page shows each one's name, description and
# code, so a reader sees the exact calls each row makes. Prints the path of
# their HTML (empty without any).
tests_html() {
    local html=$here/out/tests-$demo.html
    awk '
    function esc(s) { gsub(/&/, "\\&amp;", s); gsub(/</, "\\&lt;", s); gsub(/>/, "\\&gt;", s); return s }
    function desc_line(s) { sub(/^[ \t]*(\/\*[ \t]*test:[^*]*|\*\/|\*)?[ \t]*/, "", s); sub(/[ \t]*\*\/[ \t]*$/, "", s); return s }
    state == 0 && /\/\*[ \t]*test:/ {
        name = $0; sub(/.*test:[ \t]*/, "", name); sub(/[ \t]*\*\/.*/, "", name)
        desc = ""; code = ""; state = /\*\// ? 2 : 1; next
    }
    state == 1 { d = desc_line($0); if (d != "") desc = desc (desc == "" ? "" : " ") d; if (/\*\//) state = 2; next }
    state == 2 && /\/\*[ \t]*end test[ \t]*\*\// {
        n++
        printf "      <div class=\"test\"><h3>%s</h3><p>%s</p><pre><code>%s</code></pre></div>\n", esc(name), esc(desc), code
        state = 0; next
    }
    state == 2 { line = $0; sub(/^    /, "", line); code = code (code == "" ? "" : "\n") esc(line) }
    ' "$demo_dir/main.c" >"$html"
    [ -s "$html" ] && { printf '  <section class="tests">\n    <h2>What each row draws</h2>\n    <p class="hint">The OpenGL each row of the demo runs, taken from main.c, and what it should look like.</p>\n    <div class="grid">\n'; cat "$html"; printf '    </div>\n  </section>\n'; } >"$html.tmp" && mv "$html.tmp" "$html"
    echo "$html"
}

# The demo's native desktop GL references, demos/<demo>/native/<name>.png
# with a one-line <name>.txt caption, copied next to the page; prints the
# path of the page's HTML for them (empty without any).
native_html() {
    local out=$1 html=$here/out/native-$demo.html png name
    : >"$html"
    for png in "$demo_dir"/native/*.png; do
        [ -f "$png" ] || continue
        name=$(basename "$png" .png)
        mkdir -p "$out/native"
        cp "$png" "$out/native/"
        printf '    <figure><figcaption>%s</figcaption><img src="native/%s.png" alt="%s"></figure>\n' \
            "$(html_escape <"$demo_dir/native/$name.txt" 2>/dev/null || echo "$name")" "$name" "$name" >>"$html"
    done
    [ -s "$html" ] && { printf '  <section class="native">\n    <h2>Native desktop GL</h2>\n    <p class="hint">The same demo built against desktop OpenGL instead of gl4es, rendered once on each system named. A and B should match them. Hover one to mark in magenta where B differs from it.</p>\n    <div class="ab">\n'; cat "$html"; printf '    </div>\n  </section>\n'; } >"$html.tmp" && mv "$html.tmp" "$html"
    echo "$html"
}

html_escape() { sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g' -e 's/"/\&quot;/g'; }

# The A/B page's commit section: A itself, then every commit in A..B.
commits_html() {
    local subj
    commit_link() { # commit_link <sha>  ->  <code>sha</code>, linked when web_url is known
        if [ -n "$web_url" ]; then echo "<a href=\"$web_url/commit/$1\"><code>${1:0:10}</code></a>"
        else echo "<code>${1:0:10}</code>"; fi
    }
    subj=$(git -C "$GL4ES_REPO" log -1 --format=%s "$sha_a" | html_escape)
    echo "<p>A is $(commit_link "$sha_a") $subj</p>"
    echo "<p>B adds these commits:</p>"
    echo "<ol>"
    git -C "$GL4ES_REPO" log --reverse --format='%H %s' "$sha_a..$sha_b" | while read -r sha s; do
        echo "<li>$(commit_link "$sha") $(echo "$s" | html_escape)</li>"
    done
    echo "</ol>"
    if [ -n "$web_url" ]; then
        echo "<p><a href=\"$web_url/compare/${sha_a:0:12}...${sha_b:0:12}\">Full diff A...B on GitHub</a></p>"
    fi
}

# site/index.html: every demo that has a built page, from harness/index.html.
site_index() {
    local items=$here/out/site-index.html d name title
    mkdir -p "$here/out"
    : >"$items"
    for d in "$here"/site/*/; do
        name=$(basename "$d")
        [ -f "$d/index.html" ] || continue
        title=$({ sed -n 's/^# *//p;q' "$here/demos/$name/README.md" 2>/dev/null || echo "$name"; } | html_escape)
        echo "    <li><a href=\"$name/\">${title:-$name}</a></li>" >>"$items"
    done
    sed -e "s|@AB_URL@|${ab_url:-https://github.com}|g" "$here/harness/index.html" \
        | awk -v f="$items" '/@DEMOS@/ { while ((getline l < f) > 0) print l; next } { print }' \
        >"$here/site/index.html"
}

build_web() {
    local out=$here/site/$demo
    mkdir -p "$out/a" "$out/b"
    local side ref sha lib
    for side in a b; do
        if [ $side = a ]; then ref=$ref_a sha=$sha_a; else ref=$ref_b sha=$sha_b; fi
        lib=$(build_gl4es "$sha" web)
        # Relative __FILE__ paths: the pages are published.
        emcc -O2 -ffile-prefix-map="$here/"= -I"$here/harness" -I"$here/out/gl4es/$sha/src/include" \
            -include "$here/out/gl4es/$sha/src/include/GL/gl.h" \
            -DAB_SIDE="\"$(side_name $side)\"" -DAB_REF="\"$(label "$ref")\"" -DAB_SHA="\"${sha:0:10}\"" \
            "$here/harness/web.c" "$here/harness/common.c" "$demo_dir/main.c" \
            "$lib" -sUSE_WEBGL2=1 -sFULL_ES2=1 \
            -sALLOW_MEMORY_GROWTH=1 --shell-file "$here/harness/shell.html" \
            -o "$out/$side/index.html"
    done
    local commits=$here/out/commits-$demo.html
    mkdir -p "$here/out"
    commits_html >"$commits"
    # PERF=1 in the refs file: a performance demo; the page leads with the
    # frame times and measures them on load.
    local kind=; [ "$(default_ref PERF)" = 1 ] && kind=perf
    sed -e "s|@TITLE@|$title|g" -e "s|@DEMO@|$demo|g" -e "s|@KIND@|$kind|g" \
        -e "s|@REF_A@|$label_a|g" -e "s|@SHA_A@|${sha_a:0:10}|g" \
        -e "s|@REF_B@|$label_b|g" -e "s|@SHA_B@|${sha_b:0:10}|g" \
        -e "s|@SOURCE@|$(source_html)|g" \
        "$here/harness/ab.html" \
        | awk -v f="$commits" '/@COMMITS@/ { while ((getline l < f) > 0) print l; next } { print }' \
        | awk -v f="$(tests_html)" '/@TESTS@/ { while ((getline l < f) > 0) print l; next } { print }' \
        | awk -v f="$(native_html "$out")" '/@NATIVE@/ { while ((getline l < f) > 0) print l; next } { print }' \
        >"$out/index.html"
    [ -f "$demo_dir/README.md" ] && cp "$demo_dir/README.md" "$out/README.md"
    site_index
    echo "web: $out/index.html"
    # Browsers won't load the .wasm from file://, so the page needs a server.
    echo "Serve it with Python's built-in server (any static server works):"
    echo "    python3 -m http.server --directory $here/site 8765"
    echo "then open http://127.0.0.1:8765/$demo/  (pick another port if 8765 is taken)"
}

build_native() {
    local out=$here/out/native/$demo
    mkdir -p "$out"
    local cc=${CC:-gcc} side ref sha lib kind=native
    local flags=(-O2 -Wall -I"$here/harness" "$here/harness/native.c" "$here/harness/common.c" "$demo_dir/main.c")
    if [ -n "${SANITIZE:-}" ]; then
        kind=native-$SANITIZE
        flags+=(-fsanitize="$SANITIZE" -fno-omit-frame-pointer)
    fi
    for side in a b; do
        if [ $side = a ]; then ref=$ref_a sha=$sha_a; else ref=$ref_b sha=$sha_b; fi
        lib=$(build_gl4es "$sha" "$kind")
        $cc -I"$here/out/gl4es/$sha/src/include" "${flags[@]}" \
            -DAB_SIDE="\"$(side_name $side)\"" -DAB_REF="\"$(label "$ref")\"" -DAB_SHA="\"${sha:0:10}\"" \
            "$lib" -lEGL -lX11 -ldl -lm -o "$out/$side"
    done
    # Desktop GL (compatibility profile), no gl4es: the "correct" reference.
    # ACCUM=1 needs an accumulation buffer, which EGL configs don't have; use GLX.
    if [ "$(default_ref ACCUM)" = 1 ]; then
        $cc "${flags[@]}" -DAB_SIDE="\"ref\"" -DAB_REF="\"glx\"" -DAB_SHA="\"-\"" \
            -DAB_DESKTOP_GL -DAB_ACCUM -lGLX -lOpenGL -lX11 -lm -o "$out/ref"
    else
        $cc "${flags[@]}" -DAB_SIDE="\"ref\"" -DAB_REF="\"mesa\"" -DAB_SHA="\"-\"" \
            -DAB_DESKTOP_GL -lEGL -lOpenGL -lX11 -lm -o "$out/ref"
    fi
    [ -n "${AB_BUILD_ONLY:-}" ] && { echo "native: $out/{ref,a,b}"; return; }
    # gl4es dlopens libGLESv2 with RTLD_DEEPBIND by default; ASan refuses it.
    [ -n "${SANITIZE:-}" ] && export LIBGL_DEEPBIND=0
    local frame=${AB_FRAME_T:-}
    for side in ref a b; do
        rm -f "$out/$side.ppm" "$out/$side.png"
        # A side that crashes is a result, not a build failure.
        (cd "$out" && ./$side --screenshot "$side.ppm" ${frame:+--t "$frame"} >"$side.txt") \
            || { echo "$side: exited with status $?" >&2; continue; }
        grep -v '^renderer: ' "$out/$side.txt"
        to_png "$out/$side.ppm" "$out/$side.png" && rm "$out/$side.ppm"
    done
    # The reference's renderer and frame time, for a demo's native/ panel:
    # copy ref.png and ref.caption to demos/<demo>/native/<name>.{png,txt}.
    sed -n "s/^renderer: \(.*\)/\1, at t = ${frame:-1} s/p" "$out/ref.txt" >"$out/ref.caption"
    echo "native: $out/{ref,a,b}.png (reference: $(cat "$out/ref.caption"))"
    bench_native "$out"
}

# PPM to PNG, with whichever converter the host has.
to_png() {
    if command -v pnmtopng >/dev/null; then pnmtopng "$1" >"$2"
    elif command -v sips >/dev/null; then sips -s format png "$1" --out "$2" >/dev/null
    else python3 -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])' "$1" "$2"
    fi
}

# macOS: only the reference, Apple's OpenGL (legacy 2.1 profile) through CGL;
# gl4es has no GLES driver to draw on there.
build_native_mac() {
    local out=$here/out/native/$demo frame=${AB_FRAME_T:-}
    # ACCUM=1 in the refs file: the demo needs an accumulation buffer, which
    # only a window has; draw into an off-screen one.
    local accum=()
    [ "$(default_ref ACCUM)" = 1 ] && accum=(-DAB_ACCUM "$here/harness/mac_window.m" -framework Cocoa)
    mkdir -p "$out"
    ${CC:-cc} -O2 -Wall -I"$here/harness" "$here/harness/native.c" "$here/harness/common.c" \
        "$demo_dir/main.c" -DAB_SIDE="\"ref\"" -DAB_REF="\"apple\"" -DAB_SHA="\"-\"" \
        -DAB_DESKTOP_GL -DGL_SILENCE_DEPRECATION ${accum[@]+"${accum[@]}"} -framework OpenGL -lm -o "$out/ref"
    [ -n "${AB_BUILD_ONLY:-}" ] && { echo "native: $out/ref"; return; }
    (cd "$out" && ./ref --screenshot ref.ppm ${frame:+--t "$frame"} >ref.txt) || return 1
    grep -v '^renderer: ' "$out/ref.txt"
    to_png "$out/ref.ppm" "$out/ref.png"
    sed -n "s/^renderer: \(.*\)/\1, at t = ${frame:-1} s/p" "$out/ref.txt" >"$out/ref.caption"
    echo "native: $out/ref.png (reference: $(cat "$out/ref.caption"))"
}

# Frame time of ref, A and B rendering the same frame headless, and B
# against A. Each prints the median of its 30-frame window averages.
bench_native() {
    local out=$1 frames=${AB_BENCH_FRAMES:-600} side ms a b
    [ "$frames" -gt 0 ] || return 0
    [ -n "${SANITIZE:-}" ] && { echo "timing: skipped under SANITIZE"; return 0; }
    echo "timing: median CPU ms/frame over $frames frames (demo_draw + gl4es_pre_swap):"
    for side in ref a b; do
        ms=$( (cd "$out" && ./$side --frames "$frames" --t "${AB_FRAME_T:-1}") 2>/dev/null \
            | sed -n 's/^timing: \([0-9.]*\) ms.*/\1/p')
        printf '    %-4s %s\n' "$side" "${ms:-failed}"
        case $side in a) a=$ms ;; b) b=$ms ;; esac
    done
    [ -n "${a:-}" ] && [ -n "${b:-}" ] && awk -v a="$a" -v b="$b" 'BEGIN {
        d = b - a; p = a > 0 ? 100 * d / a : 0
        if (p > -5 && p < 5) v = "no clear difference (within 5%)"
        else if (d < 0) v = sprintf("B is %.2fx as fast as A", a / b)
        else v = "B is slower than A"
        printf "    B - A: %+.4f ms (%+.1f%%): %s\n", d, p, v }'
}

# Fail before doing any work, saying what's missing and what else to try.
check_web() {
    command -v emcc >/dev/null && command -v emcmake >/dev/null && command -v cmake >/dev/null && return
    {
        echo "build.sh: the web target needs Emscripten (emcc, emcmake) and cmake."
        if ! command -v cmake >/dev/null; then
            echo "  cmake is not installed."
        fi
        if ! command -v emcc >/dev/null; then
            local env
            for env in "${EMSDK:-}/emsdk_env.sh" "$HOME/emsdk/emsdk_env.sh" \
                       "$HOME/src/emsdk/emsdk_env.sh"; do
                [ -f "$env" ] && break
                env=
            done
            if [ -n "$env" ]; then
                echo "  emsdk is installed but not in this shell's environment. Run:"
                echo "      source $env"
            else
                echo "  Install emsdk: https://emscripten.org/docs/getting_started/downloads.html"
                echo "  then source its emsdk_env.sh."
            fi
        fi
        echo "Or build natively (Linux + Mesa): ./build.sh $demo native"
    } >&2
    exit 1
}
check_native() {
    local missing=
    if [ "$(uname -s)" != Linux ]; then
        echo "build.sh: the native target needs Linux + Mesa (EGL surfaceless); this is $(uname -s)." >&2
        echo "Build for the web instead: ./build.sh $demo web" >&2
        exit 1
    fi
    command -v cmake >/dev/null || missing="$missing cmake"
    if ! command -v "${CC:-gcc}" >/dev/null; then
        missing="$missing ${CC:-gcc}"
    elif ! printf '#include <EGL/egl.h>\n#include <X11/Xlib.h>\n' \
            | "${CC:-gcc}" -E -x c - >/dev/null 2>&1; then
        missing="$missing EGL/X11-headers"
    fi
    if [ -n "$missing" ]; then
        echo "build.sh: the native target is missing:$missing" >&2
        echo "  (Debian/Ubuntu: apt install build-essential cmake libegl-dev libx11-dev libgl-dev)" >&2
        echo "Or build for the web: ./build.sh $demo web" >&2
        exit 1
    fi
}

case $target in
web)    check_web; build_web ;;
native) if [ "$(uname -s)" = Darwin ]; then build_native_mac; else check_native; build_native; fi ;;
all)    check_web; check_native; build_web; build_native ;;
*)      echo "unknown target: $target" >&2; exit 1 ;;
esac
