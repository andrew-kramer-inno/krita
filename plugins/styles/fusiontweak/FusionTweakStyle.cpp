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
#include <QStyleOptionTab>
#include <QTabBar>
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

// Helper: blend two colors by factor [0..1]
static inline QColor ft_blend(const QColor &a, const QColor &b, qreal t)
{
    const qreal it = 1.0 - t;
    return QColor::fromRgbF(a.redF()*it + b.redF()*t,
                            a.greenF()*it + b.greenF()*t,
                            a.blueF()*it + b.blueF()*t,
                            a.alphaF()*it + b.alphaF()*t);
}

void FusionTweakStyle::drawControl(ControlElement element, const QStyleOption *opt,
                                   QPainter *p, const QWidget *w) const
{
    if (element == CE_TabBarTabShape) {
        const QStyleOptionTab *tab = qstyleoption_cast<const QStyleOptionTab *>(opt);
        if (!tab) {
            QProxyStyle::drawControl(element, opt, p, w);
            return;
        }

        const bool selected = tab->state & State_Selected;
        const bool hovered  = tab->state & State_MouseOver;
        const bool enabled  = tab->state & State_Enabled;

        QRect r = tab->rect; // Qt gives the logical tab rect
        p->save();
        p->setRenderHint(QPainter::Antialiasing, false);

        // Colors
        const QColor base   = opt->palette.window().color();
        const QColor text   = opt->palette.windowText().color();
        const QColor accent = opt->palette.highlight().color(); // theme accent

        const QColor hoverTint    = ft_blend(base, accent, 0.10);
        const QColor selectedTint = ft_blend(base, accent, 0.18);

        // Background tint (include the accent row so the hover/selected region
        // encompasses the accent line; clamp at the separator column)
        if (selected || hovered) {
            QColor bg = selected ? selectedTint : hoverTint;
            if (!enabled) bg.setAlphaF(bg.alphaF()*0.6);
            p->fillRect(r.adjusted(0, 0, -1, -1), bg);
        }

        // Accent line for selected
        // Draw the separator first so the accent can overpaint its top segment.
        
        // Separator between tabs for inactive look
        // 1px neutral separator (use window color) at the right edge
        const QColor sep = base; // visually neutral/no color
        p->setPen(sep);
        if (!(tab->position == QStyleOptionTab::End || tab->position == QStyleOptionTab::OnlyOneTab)) {
            const int xRight = r.right();
            p->fillRect(QRect(xRight, r.top(), 1, r.height()), sep);
        }

        // Accent on top (after separator) so it visually dominates at the edge
        if (selected) {
            const int t = 2; // thickness
            QRect lineRect = r;
            switch (tab->shape) {
            case QTabBar::RoundedNorth:
            case QTabBar::TriangularNorth:
                lineRect.setHeight(t);
                lineRect.setRight(r.right() - 1); // stop before 1px separator
                break;
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                lineRect.setTop(lineRect.bottom() - (t - 1));
                lineRect.setRight(r.right() - 1);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                lineRect.setWidth(t);
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                lineRect.setLeft(lineRect.right() - (t - 1));
                break;
            default:
                lineRect.setHeight(t);
                lineRect.setRight(r.right() - 1);
                break;
            }
            p->fillRect(lineRect, accent);
        }

        // Only draw the shape here. The label will be drawn exactly once via
        // CE_TabBarTabLabel (called by the base style after the shape).
        p->restore();
        return;
    }

    if (element == CE_TabBarTabLabel) {
        const QStyleOptionTab *tab = qstyleoption_cast<const QStyleOptionTab *>(opt);
        if (!tab) {
            QProxyStyle::drawControl(element, opt, p, w);
            return;
        }
        // Draw label with a stable layout (no vertical bump when selected).
        // Handle common horizontal shapes; fall back to base for vertical.
        const bool vertical = (tab->shape == QTabBar::RoundedEast || tab->shape == QTabBar::TriangularEast ||
                               tab->shape == QTabBar::RoundedWest || tab->shape == QTabBar::TriangularWest);
        if (vertical) {
            QProxyStyle::drawControl(element, opt, p, w);
            return;
        }

        QRect r = tab->rect.adjusted(8, 0, -8, 0); // symmetric left/right padding
        p->save();
        // Text color tweak for selected
        QColor fg = opt->palette.windowText().color();
        if (tab->state & State_Selected) fg = fg.lighter(110);
        // Icon
        int iconW = 0, iconH = 0;
        if (!tab->icon.isNull()) {
            // Avoid private helpers; derive layout size using the pixmap's DPR
            const QPixmap pm = tab->icon.pixmap(tab->iconSize,
                                               (tab->state & State_Enabled) ? QIcon::Normal : QIcon::Disabled,
                                               (tab->state & State_Selected) ? QIcon::On : QIcon::Off);
            const qreal dpr = pm.devicePixelRatioF();
            iconW = qRound(pm.width() / dpr);
            iconH = qRound(pm.height() / dpr);
            const int ix = r.left();
            const int iy = r.center().y() - iconH/2;
            p->drawPixmap(ix, iy, pm);
            r.setLeft(ix + iconW + 6); // spacing after icon
        }
        // Text (left-aligned within remaining rect, vertically centered)
        int align = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic;
        if (!proxy()->styleHint(SH_UnderlineShortcut, opt, w)) align |= Qt::TextHideMnemonic;
        proxy()->drawItemText(p, r, align, tab->palette, tab->state & State_Enabled, tab->text,
                              w ? w->foregroundRole() : QPalette::WindowText);
        p->restore();
        return;
    }

    if (element == CE_ToolBar) {
        // Remove Fusion's top/bottom/side shadow lines; keep a flat background.
        if (const QStyleOptionToolBar *tb = qstyleoption_cast<const QStyleOptionToolBar *>(opt)) {
            Q_UNUSED(tb);
            p->save();
            p->fillRect(opt->rect, opt->palette.window());
            p->restore();
            return;
        }
    }

    QProxyStyle::drawControl(element, opt, p, w);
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
    // Do not suppress Fusion's painting; its own animation keeps the overlay
    // knob visible while scrolling and fades it out afterward. We only change
    // behavior via style hints and overlap metrics.
    QProxyStyle::drawComplexControl(cc, opt, p, w);
}

void FusionTweakStyle::drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
                                     QPainter *p, const QWidget *w) const
{
    switch (pe) {
    case PE_FrameTabBarBase:
        // Remove Fusion's base line under/over tab bars
        return;
    case PE_IndicatorToolBarSeparator:
        // Hide toolbar separators (vertical etched lines between toolbar sections).
        return;
    default:
        break;
    }
    QProxyStyle::drawPrimitive(pe, opt, p, w);
}
