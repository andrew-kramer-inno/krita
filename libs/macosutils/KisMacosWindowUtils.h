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

} // namespace KisMacosWindowUtils

