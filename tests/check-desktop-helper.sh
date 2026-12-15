#!/bin/sh
set -eu
renderer=$1
helper=$2
assets=$3
scratch=$(mktemp -d "${TMPDIR:-/tmp}/xplanet-desktop-helper.XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT
trap 'exit 1' HUP INT TERM
mkdir "$scratch/home" "$scratch/scene"
HOME="$scratch/home"
LC_ALL=C
export HOME LC_ALL
cd "$scratch/scene"
"$renderer" -version >"$scratch/version"
grep -qx 'Frame pipe: 1' "$scratch/version"
"$helper" --help >"$scratch/help"
grep -q '^Usage: xplanet-desktop' "$scratch/help"
grep -q ' --check-frame WIDTHxHEIGHT ' "$scratch/help"
"$helper" --check-frame 160x80 "$renderer" "$PWD" 1 5 1 -- \
    -searchdir "$assets" -target earth -projection rectangular -date 20261125.120000 \
    >"$scratch/hash"
grep -Eq '^[0-9a-f]{64}$' "$scratch/hash"
failure()
{
    expected=$1
    body=$2
    printf '#!/bin/sh\n%s\n' "$body" > "$scratch/worker"
    chmod 700 "$scratch/worker"
    if "$helper" --check-frame 160x80 "$scratch/worker" "$PWD" 1 0.25 1 -- \
        > "$scratch/fault-out" 2> "$scratch/fault-log"; then
        echo "test frame incorrectly accepted: $expected" >&2
        exit 1
    fi
    test ! -s "$scratch/fault-out"
    grep -Fq "$expected" "$scratch/fault-log"
}
failure 'no fresh frame' 'exit 0'
failure 'incomplete or invalid PNG' 'printf garbage'
failure 'renderer terminated (4)' 'exit 4'
failure 'renderer timed out' 'exec /bin/sleep 10'
[ -z "$(ls -A)" ]
echo 'Headless desktop-helper frame and worker checks passed.'
