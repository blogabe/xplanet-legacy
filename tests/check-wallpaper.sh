#!/bin/sh
# The binary is linked with test-only stubs, never real platform setters.
set -eu
renderer=$1
assets=$2
# Refuse an installed renderer even if someone invokes this script directly.
if ! nm -g "$renderer" | grep -Eq '[[:space:]][A-Z][[:space:]]+_XplanetWallpaperTestStub$'; then
    echo 'Wallpaper checks require the test-only renderer with stubbed setters' >&2
    exit 1
fi
scratch=$(mktemp -d "${TMPDIR:-/tmp}/xplanet-wallpaper.XXXXXX")
live_pid=
trap 'if [ -n "$live_pid" ]; then kill "$live_pid" 2>/dev/null || :; wait "$live_pid" 2>/dev/null || :; fi
      rm -rf -- "$scratch"' EXIT
trap 'exit 1' HUP INT TERM
umask 077
mkdir "$scratch/home" "$scratch/work" "$scratch/staging"
HOME="$scratch/home"
DISPLAY=invalid
LC_ALL=C
XPLANET_TEST_WALLPAPER_TRACE="$scratch/trace"
export HOME DISPLAY LC_ALL XPLANET_TEST_WALLPAPER_TRACE
cd "$scratch/work"

"$renderer" -version > "$scratch/version"
if ! grep -Eq '^[[:space:]]+PNG[[:space:]]*$' "$scratch/version" ||
   ! grep -Eq '^[[:space:]]+JPEG[[:space:]]*$' "$scratch/version"; then
    printf '%s\n' 'SKIP: wallpaper regression needs PNG and JPEG support'
    exit 0
fi

run()
{
    expected_status=$1
    shift
    "$renderer" "$@" > "$scratch/log" 2>&1 &
    live_pid=$!
    remaining=15
    while kill -0 "$live_pid" 2>/dev/null; do
        if [ "$remaining" -eq 0 ]; then
            echo "Timed out waiting for $backend wallpaper test exit $expected_status" >&2
            cat "$scratch/log" >&2
            exit 1
        fi
        remaining=$((remaining - 1))
        sleep 1
    done
    status=0
    wait "$live_pid" || status=$?
    live_pid=
    if [ "$status" -ne "$expected_status" ]; then
        echo "Expected $backend wallpaper test exit $expected_status, got $status" >&2
        cat "$scratch/log" >&2
        exit 1
    fi
}

backend=appkit
: > "$scratch/trace"
run 1 -wallpaper_backend invalid
grep -Fq 'expects appkit or finder' "$scratch/log"
test ! -s "$scratch/trace"
run 1 -wallpaper_backend appkit -fork
grep -Fq 'does not support -fork' "$scratch/log"
test ! -s "$scratch/trace"

cat > "$scratch/origin" <<'EOF'
20261125.110000 5 0 0
20261125.130000 5 0 1
EOF
for mode in appkit finder default interpolated; do
    backend=$mode
    case "$mode" in
        default) backend=finder ;;
        interpolated) backend=appkit ;;
    esac
    case "$backend" in
        appkit) diagnostic='AppKit: test publish refusal' ;;
        finder) diagnostic='Finder error -1743' ;;
    esac
    set -- -searchdir "$assets" -target earth -projection rectangular \
        -date 20261125.120000 -geometry 160x80 -tmpdir "$scratch/staging" \
        -wait 1 \
        -post_command 'printf "%s\n" hook >> "$XPLANET_TEST_WALLPAPER_TRACE"'

    if [ "$mode" != default ]; then
        set -- "$@" -wallpaper_backend "$backend"
    fi
    if [ "$mode" = interpolated ]; then
        set -- "$@" -origin earth -origin_file "$scratch/origin" -interpolate_origin_file
    fi

    : > "$scratch/trace"
    run 1 "$@" -num_times 1
    printf '%s\n' "$backend-reject" > "$scratch/expected"
    cut -f1 "$scratch/trace" > "$scratch/events"
    diff -u "$scratch/expected" "$scratch/events"
    grep -Fq "$diagnostic" "$scratch/log"
    retained=$(cut -f2 "$scratch/trace")
    test -s "$retained"
    grep -Fq "image retained at $retained" "$scratch/log"

    : > "$scratch/trace"
    run 73 "$@"
    printf '%s\n' "$backend-reject" "$backend-accept" hook > "$scratch/expected"
    cut -f1 "$scratch/trace" > "$scratch/events"
    diff -u "$scratch/expected" "$scratch/events"
    grep -Fq "$diagnostic" "$scratch/log"
    # The failed retry and successful staging directories are both cleaned.
    failed=$(cut -f2 "$scratch/trace" | head -n 1)
    accepted=$(cut -f2 "$scratch/trace" | sed -n '2p')
    test -n "$failed"
    test -n "$accepted"
    test "$failed" != "$accepted"
    test ! -e "$(dirname -- "$failed")"
    test ! -e "$(dirname -- "$accepted")"
done
printf '%s\n' 'Standalone AppKit and Finder failure and retry checks passed'
