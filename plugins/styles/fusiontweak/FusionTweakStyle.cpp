/*
 * SPDX-FileCopyrightText: 2025 OpenAI
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "FusionTweakStyle.h"

#include <QStyleFactory>
#include <QApplication>
#include <QAbstractScrollArea>
#include <QScrollBar>
#include <QStyleOptionSlider>
#include <QPainter>

static inline QStyle *createFusionBase()
{
    QStyle *base = QStyleFactory::create(QStringLiteral("Fusion"));
    // Fallback to current style if Fusion not present (should not happen).
    if (!base) base = QStyleFactory::create(QApplication::style()->objectName());
    return base;
}

FusionTweakStyle::FusionTweakStyle()
    : QProxyStyle(createFusionBase())
{
}

bool FusionTweakStyle::isScrollbarInScrollArea(const QWidget *w)
{
    // Limit transient/overlay behavior to scrollbars that belong to a scroll area.
    if (!w) return false;
    if (!qobject_cast<const QScrollBar *>(w)) return false;
    const QWidget *p = w->parentWidget();
    return p && p->parentWidget() && qobject_cast<const QAbstractScrollArea *>(p->parentWidget());
}

int FusionTweakStyle::styleHint(StyleHint hint, const QStyleOption *opt,
                                const QWidget *w, QStyleHintReturn *ret) const
{
    switch (hint) {
    case QStyle::SH_ScrollBar_Transient:
        if (isScrollbarInScrollArea(w)) return 1;
        break;
    default:
        break;
    }
    return QProxyStyle::styleHint(hint, opt, w, ret);
}

int FusionTweakStyle::pixelMetric(PixelMetric metric, const QStyleOption *opt,
                                  const QWidget *w) const
{
    switch (metric) {
    case QStyle::PM_ScrollView_ScrollBarOverlap:
        if (isScrollbarInScrollArea(w)) {
            // Make bars overlap content (true overlay) when transient is used.
            return baseStyle()->pixelMetric(QStyle::PM_ScrollBarExtent, opt, w);
        }
        break;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, opt, w);
}

void FusionTweakStyle::drawComplexControl(ComplexControl cc, const QStyleOptionComplex *opt,
                                          QPainter *p, const QWidget *w) const
{
    if (cc == CC_ScrollBar && isScrollbarInScrollArea(w)) {
        // For overlay scrollbars, hide painting when idle (not hovered and not "flashed").
        // Qt sets State_On for transient scrollbars when they are flashed during scroll.
        const bool isTransient = styleHint(QStyle::SH_ScrollBar_Transient, opt, w);
        if (isTransient) {
            const bool flashed = (opt->state & QStyle::State_On);
            const bool hovered = (opt->state & QStyle::State_MouseOver);
            if (!flashed && !hovered) {
                return; // invisible at rest
            }
        }
    }
    QProxyStyle::drawComplexControl(cc, opt, p, w);
}
