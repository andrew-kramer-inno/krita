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
#include <QStyleOptionSpinBox>
#include <QStyleOptionButton>
#include <QStyleOptionTab>
#include <QTabBar>
#include <QPainter>
#include <QAbstractSpinBox>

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
        // Horizontal only; keep base for vertical
        const bool vertical = (tab->shape == QTabBar::RoundedEast || tab->shape == QTabBar::TriangularEast ||
                               tab->shape == QTabBar::RoundedWest || tab->shape == QTabBar::TriangularWest);
        if (vertical) {
            QProxyStyle::drawControl(element, opt, p, w);
            return;
        }

        // Compute a stable content rect that doesn't change with selection.
        // Leave symmetric side padding and reserve space for left/right buttons.
        const int sidePad = 8;
        QRect content = tab->rect.adjusted(sidePad + tab->leftButtonSize.width(), 0,
                                           -sidePad - tab->rightButtonSize.width(), 0);

        p->save();
        // Draw icon on the left, vertically centered; this keeps a consistent baseline.
        int iconReserve = 0;
        if (!tab->icon.isNull()) {
            const QPixmap pm = tab->icon.pixmap(tab->iconSize,
                                               (tab->state & State_Enabled) ? QIcon::Normal : QIcon::Disabled,
                                               (tab->state & State_Selected) ? QIcon::On : QIcon::Off);
            const qreal dpr = pm.devicePixelRatioF();
            const int iw = qRound(pm.width() / dpr);
            const int ih = qRound(pm.height() / dpr);
            const int ix = content.left();
            const int iy = content.center().y() - ih/2;
            p->drawPixmap(ix, iy, pm);
            iconReserve = iw + 6; // spacing after icon
        }

        // Centered text in the remaining rect (content minus icon width on the left).
        QRect textRect = content.adjusted(iconReserve, 0, 0, 0);
        // VS Code-like contrast: selected slightly brighter; inactive dimmed
        QColor baseCol = opt->palette.window().color();
        QColor textCol = opt->palette.windowText().color();
        QColor fg = textCol;
        if (tab->state & State_Selected) {
            fg = fg.lighter(110);
        } else if (tab->state & State_MouseOver) {
            fg = ft_blend(textCol, baseCol, 0.35); // subtle dim on hover
        } else {
            fg = ft_blend(textCol, baseCol, 0.55); // darker for inactive tabs
        }
        const QString elided = p->fontMetrics().elidedText(tab->text, Qt::ElideRight, textRect.width());
        int align = Qt::AlignCenter | Qt::TextShowMnemonic;
        if (!proxy()->styleHint(SH_UnderlineShortcut, opt, w)) align |= Qt::TextHideMnemonic;
        QPalette textPal = tab->palette;
        textPal.setColor(w ? w->foregroundRole() : QPalette::WindowText, fg);
        proxy()->drawItemText(p, textRect, align, textPal, tab->state & State_Enabled, elided,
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
    case QStyle::PM_TabBarTabShiftHorizontal:
    case QStyle::PM_TabBarTabShiftVertical:
        // Prevent any selected-state positional shift (no "hump"), including
        // for the close button subcontrol which uses these shifts indirectly.
        return 0;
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
    if (cc == CC_SpinBox) {
        if (const QStyleOptionSpinBox *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt)) {
            const bool enabled = sb->state & State_Enabled;
            const bool hovered = sb->state & State_MouseOver;
            const bool sunken  = sb->state & State_Sunken;
            const bool hasFocus = sb->state & State_HasFocus;

            QStyleOptionSpinBox copy = *sb;
            copy.rect = sb->rect; // ensure we use the same geometry

            QRect r = sb->rect.adjusted(0, 1, -1, 0);
            QRect upRect   = subControlRect(CC_SpinBox, &copy, SC_SpinBoxUp,   w);
            QRect downRect = subControlRect(CC_SpinBox, &copy, SC_SpinBoxDown, w);

            // Flat fills
            QColor fieldFill  = sb->palette.base().color();
            QColor buttonFill = sb->palette.button().color();
            QColor outline    = sb->palette.window().color().darker(160);
            if (!enabled)
                outline = outline.lighter(115);

            const bool overUp   = hovered && (sb->activeSubControls == SC_SpinBoxUp);
            const bool overDown = hovered && (sb->activeSubControls == SC_SpinBoxDown);

            QColor upFill = buttonFill;
            QColor downFill = buttonFill;
            if (overUp)   upFill   = upFill.lighter(108);
            if (overDown) downFill = downFill.lighter(108);
            if (sunken) {
                if (overUp)   upFill   = upFill.darker(112);
                if (overDown) downFill = downFill.darker(112);
            }

            p->save();
            p->setRenderHint(QPainter::Antialiasing, true);
            p->translate(0.5, 0.5);

            // Outer frame and base area
            p->setPen(Qt::NoPen);
            p->setBrush(fieldFill);
            p->drawRoundedRect(r.adjusted(0, 0, -1, -1), 2, 2);

            // Stepper column separator
            if (sb->buttonSymbols != QAbstractSpinBox::NoButtons) {
                p->setPen(outline);
                if (sb->direction == Qt::RightToLeft)
                    p->drawLine(QPoint(upRect.right(), upRect.top()), QPoint(upRect.right(), downRect.bottom()+1));
                else
                    p->drawLine(QPoint(upRect.left(), upRect.top()), QPoint(upRect.left(), downRect.bottom()+1));
            }

            // Up/Down flat fills
            if (sb->buttonSymbols != QAbstractSpinBox::NoButtons) {
                p->setPen(Qt::NoPen);
                if (enabled)
                    p->fillRect(upRect.adjusted(0, 0, 0, 0), upFill);
                if (enabled)
                    p->fillRect(downRect.adjusted(0, 0, 0, 0), downFill);
            }

            // Border (focus could be tinted softly)
            p->setBrush(Qt::NoBrush);
            if (hasFocus) {
                QColor focus = sb->palette.highlight().color();
                focus.setAlpha(180);
                p->setPen(focus);
            } else {
                p->setPen(outline);
            }
            p->drawRoundedRect(r.adjusted(0, 0, -1, -1), 2, 2);

            p->restore();

            // Draw arrows/marks
            if (sb->buttonSymbols == QAbstractSpinBox::UpDownArrows) {
                QStyleOption arrow = *opt;
                arrow.rect = upRect;
                QProxyStyle::drawPrimitive(PE_IndicatorArrowUp, &arrow, p, w);
                arrow.rect = downRect;
                QProxyStyle::drawPrimitive(PE_IndicatorArrowDown, &arrow, p, w);
            } else if (sb->buttonSymbols == QAbstractSpinBox::PlusMinus) {
                QColor arrow = sb->palette.buttonText().color();
                arrow.setAlpha(180);
                QColor disabled = ft_blend(arrow, sb->palette.button().color(), 0.55);
                p->save();
                p->setRenderHint(QPainter::Antialiasing, false);
                // plus in upRect
                QPen penUp((sb->stepEnabled & QAbstractSpinBox::StepUpEnabled) ? arrow : disabled, 1);
                p->setPen(penUp);
                const QPoint uC = upRect.center();
                p->drawLine(QPoint(uC.x() - 3, uC.y()), QPoint(uC.x() + 3, uC.y()));
                p->drawLine(QPoint(uC.x(), uC.y() - 3), QPoint(uC.x(), uC.y() + 3));
                // minus in downRect
                QPen penDn((sb->stepEnabled & QAbstractSpinBox::StepDownEnabled) ? arrow : disabled, 1);
                p->setPen(penDn);
                const QPoint dC = downRect.center();
                p->drawLine(QPoint(dC.x() - 3, dC.y()), QPoint(dC.x() + 3, dC.y()));
                p->restore();
            }
            return;
        }
    }

    // Do not suppress Fusion's painting elsewhere.
    QProxyStyle::drawComplexControl(cc, opt, p, w);
}

void FusionTweakStyle::drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
                                     QPainter *p, const QWidget *w) const
{
    switch (pe) {
    case PE_PanelButtonCommand: {
        // Flat design for all command-like buttons (QPushButton, the button
        // area of editable QComboBox, etc.). We mimic Fusion geometry but
        // replace its gradient with a solid fill plus a 1px outline.
        const bool isDown   = opt->state & (State_Sunken | State_On);
        const bool hovered  = opt->state & State_MouseOver;
        const bool enabled  = opt->state & State_Enabled;

        bool isFlatFeature = false;
        if (const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton*>(opt)) {
            isFlatFeature = btn->features & QStyleOptionButton::Flat;
        }
        // Respect "flat" buttons: draw background only when interacted with.
        if (isFlatFeature && !isDown && !hovered) {
            // Still draw nothing (let text/icon render elsewhere).
            return;
        }

        QRect r = opt->rect.adjusted(0, 1, -1, 0);
        const qreal radius = 2.0;

        QColor fill = opt->palette.button().color();
        if (hovered && enabled)
            fill = fill.lighter(108);
        if (isDown)
            fill = fill.darker(112);

        QColor outline = opt->palette.window().color().darker(160);
        if (!enabled) outline = outline.lighter(115);

        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        p->translate(0.5, -0.5);
        p->setPen(Qt::NoPen);
        p->setBrush(fill);
        p->drawRoundedRect(r, radius, radius);
        p->setBrush(Qt::NoBrush);
        p->setPen(outline);
        p->drawRoundedRect(r, radius, radius);
        p->restore();
        return;
    }
    // case PE_IndicatorTabClose: {
    //     // Grey, VS Code-like close button with proper contrast levels.
    //     const QRect r = opt->rect;
    //     const bool enabled = opt->state & State_Enabled;
    //     const bool hovered = opt->state & State_MouseOver;
    //     const bool sunken  = opt->state & State_Sunken;
    //     const bool selected= opt->state & State_Selected;
    //     const int sz = qMax(12, qMin(r.width(), r.height()) - 4);
    //     const int cx = r.center().x();
    //     const int cy = r.center().y();
    //     const QRect box(cx - sz/2, cy - sz/2, sz, sz);

    //     p->save();
    //     p->setRenderHint(QPainter::Antialiasing, true);

    //     // Background overlay
    //     if (hovered || sunken) {
    //         QColor bg = opt->palette.window().color();
    //         // stronger contrast than default
    //         bg = hovered ? bg.lighter(112) : bg.lighter(125);
    //         bg.setAlpha(hovered ? 190 : 220);
    //         p->setBrush(bg);
    //         p->setPen(Qt::NoPen);
    //         p->drawRoundedRect(box, 4, 4);
    //     }

    //     // Glyph color: dimmer when not selected and not hovered
    //     QColor glyph = opt->palette.windowText().color();
    //     if (!selected && !hovered) {
    //         glyph = ft_blend(glyph, opt->palette.window().color(), 0.60);
    //     } else if (!enabled) {
    //         glyph.setAlpha(120);
    //     }
    //     QPen pen(glyph, qMax<qreal>(1.7, sz*0.15), Qt::SolidLine, Qt::RoundCap);
    //     p->setPen(pen);
    //     const int pad = qMax(2, int(sz*0.28));
    //     const QPoint a(box.left() + pad, box.top()  + pad);
    //     const QPoint b(box.right()- pad, box.bottom()- pad);
    //     const QPoint c(box.right()- pad, box.top() + pad);
    //     const QPoint d(box.left() + pad, box.bottom()- pad);
    //     p->drawLine(a, b);
    //     p->drawLine(c, d);
    //     p->restore();
    //     return;
    // }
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
