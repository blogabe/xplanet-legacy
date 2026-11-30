#ifndef LIBDISPLAY_H
#define LIBDISPLAY_H

#include "DisplayBase.h"

extern DisplayBase *getDisplay(const int times_run);

#if defined(HAVE_LIBPNG) && !defined(HAVE_CYGWIN)
extern DisplayBase *getFramePipeDisplay(int times_run);
#endif

#endif
