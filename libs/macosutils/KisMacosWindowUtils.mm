/* SPDX-License-Identifier: LGPL-2.0-or-later */

#include "KisMacosWindowUtils.h"

#ifdef Q_OS_MAC

#import <AppKit/AppKit.h>
#include <algorithm>
#include <QWidget>

namespace {
static NSWindow *nsWindowForWidget(QWidget *w)
{
    if (!w) return nil;
    QWidget *tw = w->window();
    if (!tw) return nil;
    // Ensure the native view exists and bridge from WId (quintptr) to NSView* under ARC.
    WId wid = tw->winId();
    NSView *nsView = (__bridge NSView *)(reinterpret_cast<void *>(wid));
    if (!nsView) return nil;
    return nsView.window;
}
}

namespace KisMacosWindowUtils {

void applyTransparentTitlebar(QWidget *windowWidget, const QColor &backgroundColor)
{
    NSWindow *nsw = nsWindowForWidget(windowWidget);
    if (!nsw) return;

    @autoreleasepool {
        // Make the title-bar visually blend with the content area.
        [nsw setTitlebarAppearsTransparent:YES];

        // Set background color to match the app’s top area.
        if (backgroundColor.isValid()) {
            // Use sRGB explicitly to avoid automatic color-space tweaks.
            NSColor *bg = [NSColor colorWithSRGBRed:backgroundColor.redF()
                                             green:backgroundColor.greenF()
                                              blue:backgroundColor.blueF()
                                             alpha:1.0];
            [nsw setBackgroundColor:bg];

            // Pick Aqua vs DarkAqua based on relative luminance to avoid vibrancy shifts.
            const CGFloat r = backgroundColor.redF();
            const CGFloat g = backgroundColor.greenF();
            const CGFloat b = backgroundColor.blueF();
            const CGFloat luminance = 0.2126*r + 0.7152*g + 0.0722*b;
            NSAppearanceName name = (luminance > 0.5) ? NSAppearanceNameAqua : NSAppearanceNameDarkAqua;
            [nsw setAppearance:[NSAppearance appearanceNamed:name]];
        }
    }
}

} // namespace KisMacosWindowUtils

#endif // Q_OS_MAC
