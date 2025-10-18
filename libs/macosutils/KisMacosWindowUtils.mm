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
            NSColor *bg = [NSColor colorWithCalibratedRed:backgroundColor.redF()
                                                   green:backgroundColor.greenF()
                                                    blue:backgroundColor.blueF()
                                                   alpha:1.0];
            [nsw setBackgroundColor:bg];

            // Pick a light/dark title text appearance based on value.
            const CGFloat v = std::max(backgroundColor.redF(), std::max(backgroundColor.greenF(), backgroundColor.blueF()));
            NSAppearanceName name = (v > 0.5) ? NSAppearanceNameVibrantLight : NSAppearanceNameVibrantDark;
            [nsw setAppearance:[NSAppearance appearanceNamed:name]];
        }
    }
}

} // namespace KisMacosWindowUtils

#endif // Q_OS_MAC
