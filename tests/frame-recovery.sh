#!/bin/sh
# Usage: frame-recovery.sh /absolute/path/to/xplanet /absolute/path/to/assets
set -eu
binary=$1
assets=$2
scratch=$(mktemp -d "${TMPDIR:-/tmp}/xplanet-frame.XXXXXX")
live_pid=
cleanup()
{
    if [ -n "$live_pid" ]; then
        kill "$live_pid" 2>/dev/null || :
        wait "$live_pid" 2>/dev/null || :
    fi
    rm -rf "$scratch"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
mkdir "$scratch/home"
export HOME="$scratch/home" LC_ALL=C
cd "$scratch"

render()
{
    "$binary" -searchdir "$assets" -target earth -projection rectangular \
        -date 20260320.120000 -geometry 320x160 "$@"
}
expect_failure()
{
    if render "$@" >failure.log 2>&1; then
        echo 'Unexpected successful frame publication' >&2
        return 1
    fi
}

render -num_times 1 -output last-good.png
cp last-good.png finite.png
printf '[earth]\nmap=%s/working-map.jpg\n' "$PWD" >refresh.conf
expect_failure -config refresh.conf -num_times 1 -output finite.png -post_command 'touch hook'
cmp last-good.png finite.png
test ! -e hook
grep -F 'frame not published' failure.log
ln -s last-good.png linked.png
expect_failure -num_times 1 -output linked.png -post_command 'touch hook'
test -L linked.png
cmp linked.png finite.png
test ! -e hook

cp last-good.png live.png
"$binary" -searchdir "$assets" -target earth -projection rectangular \
    -date 20260320.120000 -geometry 320x160 -config refresh.conf \
    -wait 1 -output live.png -post_command 'touch hook' >live.log 2>&1 &
live_pid=$!
for attempt in 1 2 3 4 5 6; do
    if grep -q 'frame not published' live.log; then break; fi
    kill -0 "$live_pid"
    sleep 1
done
grep -F 'frame not published' live.log
cmp last-good.png live.png
test ! -e hook
ln -s "$assets/images/earth.jpg" working-map.jpg
for attempt in 1 2 3 4 5 6; do
    if [ -e hook ]; then break; fi
    kill -0 "$live_pid"
    sleep 1
done
test -e hook
test "$(od -An -tx1 -N8 live.png | tr -d '[:space:]')" = 89504e470d0a1a0a
printf '%s\n' 'Finite output and continuous map recovery passed'
