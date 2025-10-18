/* SPDX-License-Identifier: LGPL-2.0-or-later */

#include "KisMacosWindowUtils.h"

#ifdef Q_OS_MAC

#import <AppKit/AppKit.h>
#import <objc/runtime.h>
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

void ensureTitlebarTransparency(QWidget *windowWidget)
{
    NSWindow *nsw = nsWindowForWidget(windowWidget);
    if (!nsw) return;
    @autoreleasepool {
        [nsw setTitlebarAppearsTransparent:YES];
    }
}

// --- Transparency guard swizzle ---
static bool g_transparencyGuardInstalled = false;
static IMP g_orig_setTitlebarAppearsTransparent_impl = nullptr;

static void guard_setTitlebarAppearsTransparent(id self, SEL _cmd, BOOL flag)
{
    // Always force YES to keep color visible.
    ((void(*)(id,SEL,BOOL))g_orig_setTitlebarAppearsTransparent_impl)(self, _cmd, YES);
}

void installTitlebarTransparencyGuard()
{
    if (g_transparencyGuardInstalled) return;
    Class winCls = [NSWindow class];
    Method m = class_getInstanceMethod(winCls, @selector(setTitlebarAppearsTransparent:));
    if (!m) return;
    g_orig_setTitlebarAppearsTransparent_impl = method_getImplementation(m);
    method_setImplementation(m, (IMP)guard_setTitlebarAppearsTransparent);
    g_transparencyGuardInstalled = true;
}

} // namespace KisMacosWindowUtils

#endif // Q_OS_MAC
