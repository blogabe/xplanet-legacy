#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <sstream>
using namespace std;

#include "keywords.h"
#include "Options.h"
#include "PlanetProperties.h"
#include "ParseGeom.h"
#include "xpUtil.h"

#include "DisplayOutput.h"
#include "libdisplay.h"

#include "libimage/Image.h"

DisplayOutput::DisplayOutput(const int tr) : DisplayBase(tr)
{
    Options *options = Options::getInstance();
    width_ = options->getWidth();
    height_ = options->getHeight();

    quality_ = options->JPEGQuality();

    if (!options->CenterSelected())
    {
        if (width_ % 2 == 0)
            options->CenterX(width_/2 - 0.5);
        else
            options->CenterX(width_/2);

        if (height_ % 2 == 0)
            options->CenterY(height_/2 - 0.5);
        else
            options->CenterY(height_/2);
    }

    allocateRGBData();
}

DisplayOutput::~DisplayOutput()
{
}

void
DisplayOutput::renderImage(PlanetProperties *planetProperties[])
{
    drawLabel(planetProperties);

    Options *options = Options::getInstance();
    string outputFilename = options->OutputBase();
    int startIndex = options->OutputStartIndex();
    int stopIndex = options->NumTimes() + startIndex - 1;
    if (stopIndex > 0)
    {
        const int digits = (int) (log10((double) stopIndex) + 1);
        char buffer[64];
        snprintf(buffer, 64, "%.*d", digits, times_run + startIndex);
        outputFilename += buffer;
    }
    outputFilename += options->OutputExtension();

    Image i(width_, height_, rgb_data, alpha);
    i.Quality(quality_);
    if (!i.Write(outputFilename.c_str()))
    {
        ostringstream errStr;
        errStr << "Can't create " << outputFilename << ".\n";
        xpExit(errStr.str(), __FILE__, __LINE__);
    }

    if (options->Verbosity() > 0)
    {
        ostringstream msg;
        msg << "Created image file " << outputFilename << "\n";
        xpMsg(msg.str(), __FILE__, __LINE__);
    }
}

#if defined(HAVE_LIBPNG) && !defined(HAVE_CYGWIN)
extern "C" int write_png(FILE *, int, int, unsigned char *, unsigned char *);

namespace
{
class DisplayFramePipe : public DisplayBase
{
public:
    explicit DisplayFramePipe(int tr) : DisplayBase(tr)
    {
        Options *options = Options::getInstance();
        fullWidth_ = options->FrameWidth();
        fullHeight_ = options->FrameHeight();
        if (options->GeometrySelected())
        {
            width_ = options->getWidth();
            height_ = options->getHeight();
            if (width_ <= 0 || height_ <= 0 || width_ > 32768 || height_ > 32768
                || width_ > 24000000 / height_
                || options->getWindowX() < -32768 || options->getWindowX() > 32768
                || options->getWindowY() < -32768 || options->getWindowY() > 32768)
                xpExit("--frame-pipe geometry exceeds the supported limits.\n",
                       __FILE__, __LINE__);
        }
        else
        {
            width_ = fullWidth_;
            height_ = fullHeight_;
        }

        if (!options->CenterSelected())
        {
            options->CenterX((width_ - 1) / 2.0);
            options->CenterY((height_ - 1) / 2.0);
        }
        allocateRGBData();
    }

    void renderImage(PlanetProperties *planetProperties[])
    {
        drawLabel(planetProperties);
        Options *options = Options::getInstance();
        vector<unsigned char> canvas;
        unsigned char *pixels = rgb_data;
        if (options->GeometrySelected())
        {
            canvas.resize(3 * fullWidth_ * fullHeight_);
            SetBackground(fullWidth_, fullHeight_, &canvas[0]);
            int x = options->getWindowX();
            int y = options->getWindowY();
            if (options->GeometryMask() & XNegative) x += fullWidth_ - width_;
            if (options->GeometryMask() & YNegative) y += fullHeight_ - height_;

            const int left = max(x, 0);
            const int right = min(x + width_, fullWidth_);
            const int top = max(y, 0);
            const int bottom = min(y + height_, fullHeight_);
            for (int row = top; row < bottom && left < right; ++row)
            {
                const unsigned char *src = rgb_data + 3 * ((row - y) * width_ + left - x);
                unsigned char *dst = &canvas[0] + 3 * (row * fullWidth_ + left);
                memcpy(dst, src, 3 * (right - left));
            }
            pixels = &canvas[0];
        }

        FILE *stream = options->FramePipe();
        const bool wrote = write_png(stream, fullWidth_, fullHeight_, pixels, NULL) != 0;
        const bool flushed = fflush(stream) == 0 && !ferror(stream);
        const bool closed = fclose(stream) == 0;
        if (!wrote || !flushed || !closed)
            xpExit("Cannot write the --frame-pipe PNG.\n", __FILE__, __LINE__);
    }
};
}

DisplayBase *getFramePipeDisplay(int tr)
{
    return new DisplayFramePipe(tr);
}
#endif
