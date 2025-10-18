/*
 * SPDX-FileCopyrightText: 2025 OpenAI
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include <QStylePlugin>
#include <QStringList>

#include "FusionTweakStyle.h"

class FusionTweakStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QStyleFactoryInterface" FILE "fusiontweak.json")
public:
    QStyle *create(const QString &key) override
    {
        if (key.compare(QLatin1String("fusiontweak"), Qt::CaseInsensitive) == 0) {
            return new FusionTweakStyle();
        }
        return nullptr;
    }
};

#include "plugin.moc"

