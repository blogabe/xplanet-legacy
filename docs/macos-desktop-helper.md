# Experimental macOS desktop helper

The opt-in `xplanet-desktop` helper displays the renderer's PNG stream in a
desktop-level window on the primary display. The helper never calls a
system wallpaper setter and never writes rendered image files. It keeps the
last complete frame if a worker fails and retries at the configured cadence.
It is not a wallpaper replacement on the login screen or for every display.
No launcher or automatic startup is installed.

A native macOS build with PNG support and Swift is required. To build and
install, add `--enable-desktop-layer` to the normal configure command. The
helper defaults to a macOS 13 deployment target. The renderer and helper do
not require the Aqua wallpaper backend. With the flag omitted, Swift is not
probed and the helper is not built or installed.

```sh
xplanet-desktop /absolute/path/to/xplanet /absolute/path/to/scene-directory \
    300 20 0 -- -target earth -projection rectangular
```

The numeric arguments are the refresh cadence and timeout in seconds, then
the number of render attempts (`0` runs until stopped). Options after `--`
are passed to the renderer's one-shot frame pipe. Run in the logged-in GUI
session; use `xplanet-desktop --help` for the command syntax.

To test the installed renderer, helper, and assets without a GUI:

```sh
sh tests/check-desktop-helper.sh /absolute/path/to/xplanet \
    /absolute/path/to/xplanet-desktop /absolute/path/to/share/xplanet
```

The test exercises the actual frame reader and child timeout. It does not
verify desktop placement, macOS login or sleep/wake behavior.
