#ifndef DISPLAYMACAQUA_H
#define DISPLAYMACAQUA_H

#include "DisplayBase.h"

class DisplayMacAqua : public DisplayBase
{
 public:
    DisplayMacAqua(const int tr);
    virtual ~DisplayMacAqua();

    void renderImage(PlanetProperties *planetProperties[]);
    bool WallpaperPublishSucceeded() const override { return published_; }

 private:
    bool published_ = false;
};

#endif
