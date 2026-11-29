// Linked only into the check-local renderer; never distributed as a binary.
#include <Carbon/Carbon.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

extern "C" __attribute__((used)) const int XplanetWallpaperTestStub = 1;

extern "C" CGDirectDisplayID CGMainDisplayID(void) { return 1; }
extern "C" size_t CGDisplayPixelsWide(CGDirectDisplayID) { return 160; }
extern "C" size_t CGDisplayPixelsHigh(CGDirectDisplayID) { return 80; }

namespace
{
bool
publish(const char *backend, const char *file)
{
    static unsigned int calls = 0;
    // Stop the unbounded test after observing both a failed and a successful
    // frame. The hook is recorded by the real CLI between calls two and three.
    if (++calls == 3) _exit(73);

    const unsigned char png[] = {137, 'P', 'N', 'G', 13, 10, 26, 10};
    unsigned char header[sizeof(png)];
    FILE *image = fopen(file, "rb");
    if (image == nullptr) _exit(74);
    const size_t size = fread(header, 1, sizeof(header), image);
    if (fclose(image) || size != sizeof(header) || memcmp(header, png, sizeof(png)))
        _exit(74);

    const char *path = getenv("XPLANET_TEST_WALLPAPER_TRACE");
    if (path == nullptr) _exit(75);
    FILE *trace = fopen(path, "a");
    if (trace == nullptr) _exit(75);
    const bool success = calls == 2;
    if (fprintf(trace, "%s-%s\t%s\n", backend, success ? "accept" : "reject", file) < 0
        || fclose(trace))
        _exit(75);
    return success;
}
}

extern "C" OSStatus
SetDesktopPictureFromCharString(const char *file)
{
    return publish("finder", file) ? noErr : errAEEventNotPermitted;
}

extern "C" int
SetWallpaperWithAppKit(const char *file, char *failure, size_t capacity)
{
    if (publish("appkit", file)) return 1;
    snprintf(failure, capacity, "test publish refusal");
    return 0;
}
