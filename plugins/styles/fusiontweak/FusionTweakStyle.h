/*
 * SPDX-FileCopyrightText: 2025 OpenAI
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef FUSIONTWEAKSTYLE_H
#define FUSIONTWEAKSTYLE_H

#include <QProxyStyle>

class FusionTweakStyle : public QProxyStyle
{
    Q_OBJECT
public:
    explicit FusionTweakStyle();

    void drawControl(ControlElement element, const QStyleOption *opt,
                     QPainter *p, const QWidget *w = nullptr) const override;

    void drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
                       QPainter *p, const QWidget *w = nullptr) const override;

    int styleHint(StyleHint hint, const QStyleOption *opt = nullptr,
                  const QWidget *w = nullptr, QStyleHintReturn *ret = nullptr) const override;

    int pixelMetric(PixelMetric metric, const QStyleOption *opt = nullptr,
                    const QWidget *w = nullptr) const override;

    void drawComplexControl(ComplexControl cc, const QStyleOptionComplex *opt,
                            QPainter *p, const QWidget *w = nullptr) const override;

private:
    static bool isScrollbarInScrollArea(const QWidget *w);
};

#endif // FUSIONTWEAKSTYLE_H
