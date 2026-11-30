#ifndef DISPLAYOUTPUT_H
#define DISPLAYOUTPUT_H

#include "DisplayBase.h"

class DisplayOutput : public DisplayBase
{
 public:
    DisplayOutput(const int tr);
    virtual ~DisplayOutput();

    void renderImage(PlanetProperties *planetProperties[]);
    bool framePublished() const { return framePublished_; }

 private:
    int quality_;
    bool framePublished_;
};

#endif
