/**
 * @file OcctQtCompat.h
 * @brief Compatibility header for mixing OpenCASCADE and Qt headers
 *
 * This header must be included FIRST in any file that needs both OCCT and Qt.
 * It handles the X11 macro conflicts that occur when using OCCT (which includes
 * X11 headers) together with Qt6.
 *
 * Order of includes should be:
 * 1. This header (OcctQtCompat.h)
 * 2. Other Qt headers as needed
 * 3. Project headers
 */

#ifndef OCCTQTCOMPAT_H
#define OCCTQTCOMPAT_H

// OCCT headers first (they include X11)
#include <Standard.hxx>
#include <Standard_Handle.hxx>

// Undefine X11 macros that conflict with Qt
// These are defined in X11/X.h which gets pulled in by OCCT
#ifdef None
#undef None
#endif

#ifdef Status
#undef Status
#endif

#ifdef Bool
#undef Bool
#endif

#ifdef CursorShape
#undef CursorShape
#endif

#ifdef KeyPress
#undef KeyPress
#endif

#ifdef KeyRelease
#undef KeyRelease
#endif

#ifdef FocusIn
#undef FocusIn
#endif

#ifdef FocusOut
#undef FocusOut
#endif

#ifdef FontChange
#undef FontChange
#endif

#ifdef Expose
#undef Expose
#endif

#ifdef Success
#undef Success
#endif

#ifdef GrayScale
#undef GrayScale
#endif

#endif // OCCTQTCOMPAT_H
