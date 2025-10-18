/*
 * Minimal macOS window appearance helpers used by Krita UI.
 */

#pragma once

#include <QColor>
#include <QWidget>

namespace KisMacosWindowUtils {

// Blend the window title-bar into the content using a background color.
// Mirrors Blender’s approach: make the title-bar appear transparent and
// choose a light/dark appearance for legible traffic-light/title text.
void applyTransparentTitlebar(QWidget *windowWidget, const QColor &backgroundColor);

// Enable native full-size content: extend content under the titlebar.
void enableFullSizeTransparentTitlebar(QWidget *windowWidget, bool movableByBackground = true);

// Height of the area overlapped by the titlebar when full-size content is enabled.
int titlebarOverlayHeight(QWidget *windowWidget);

// Debug helpers (active when KRITA_MAC_TITLEBAR_DEBUG=1).
void debugDumpWindowState(QWidget *windowWidget, const char *tag);
void debugInstallWindowHooks();

// Force titlebar transparency by intercepting attempts to disable it.
// Safe to call multiple times; no effect outside macOS.
void installTitlebarTransparencyGuard();

// Structural only: keep the titlebar transparent without changing color.
void ensureTitlebarTransparency(QWidget *windowWidget);

} // namespace KisMacosWindowUtils
