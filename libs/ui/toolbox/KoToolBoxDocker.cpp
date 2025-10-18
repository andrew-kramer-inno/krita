/*
 * SPDX-FileCopyrightText: 2005-2009 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2009 Peter Simonsson <peter.simonsson@gmail.com>
 * SPDX-FileCopyrightText: 2010 Cyrille Berger <cberger@cberger.net>
 * SPDX-FileCopyrightText: 2022 Alvin Wong <alvin@alvinhc.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoToolBoxDocker_p.h"
#include "KoToolBox_p.h"
#include "KoToolBoxScrollArea_p.h"

#include <QLabel>
#include <QFontMetrics>
#include <QFrame>
#include <QAction>
#include <QMenu>
#include <QActionGroup>
#include <QBoxLayout>
#include <QStyle>
#include <QWidget>

#include <klocalizedstring.h>
#include <kconfiggroup.h>
#include <ksharedconfig.h>

KoToolBoxDocker::KoToolBoxDocker(KoToolBox *toolBox)
    : QDockWidget(i18n("Toolbox"))
    , m_toolBox(toolBox)
    , m_scrollArea(new KoToolBoxScrollArea(toolBox, this))
{
    // Wrap the scroll area in a zero‑margin container with a 1‑px edge stripe
    m_container = new QWidget(this);
    m_containerLayout = new QBoxLayout(QBoxLayout::LeftToRight, m_container);
    m_containerLayout->setContentsMargins(0, 0, 0, 0);
    m_containerLayout->setSpacing(0);

    m_edgeStripe = new QWidget(m_container);
    m_edgeStripe->setObjectName("KoToolboxEdgeStripe");
    m_edgeStripe->setAutoFillBackground(true);
    // Match dock background color; allow QSS to override if desired
    QPalette pal = m_edgeStripe->palette();
    pal.setColor(QPalette::Window, palette().color(QPalette::Window));
    m_edgeStripe->setPalette(pal);

    // Default layout order will be adjusted in updateToolBoxOrientation()
    m_containerLayout->addWidget(m_edgeStripe);
    m_containerLayout->addWidget(m_scrollArea, /*stretch*/ 1);

    setWidget(m_container);

    // The tiny titlebar widget acts as the drag handle for the docker.
    // Previously we used a StyledPanel frame, which was always visible and
    // drew bright corner lines. Make the handle visually subtle by default
    // and only reveal its border on hover via QSS.
    QLabel *w = new QLabel(" ", this);
    w->setObjectName("KoToolboxDragHandle");
    w->setFrameShape(QFrame::NoFrame);
    w->setFrameShadow(QFrame::Plain);
    w->setFrameStyle(QFrame::NoFrame);
    w->setAttribute(Qt::WA_Hover, true);
    w->setAttribute(Qt::WA_StyledBackground, true);
    QFont font = qApp->font();
    font.setPointSizeF(font.pointSizeF() * 0.9);
    int titleSize = QFontMetrics(font).height();
    w->setMinimumSize(titleSize, titleSize);
    setTitleBarWidget(w);

    KConfigGroup cfg =  KSharedConfig::openConfig()->group("KoToolBox");
    const int layoutDirUnchecked = cfg.readEntry<int>("layoutDir", Qt::LayoutDirectionAuto);
    switch (layoutDirUnchecked) {
    case Qt::LayoutDirectionAuto:
    case Qt::LeftToRight:
    case Qt::RightToLeft:
        m_layoutDir = static_cast<Qt::LayoutDirection>(layoutDirUnchecked);
        break;
    default:
        m_layoutDir = Qt::LayoutDirectionAuto;
        break;
    }
    updateLayoutDir();

    connect(this, SIGNAL(dockLocationChanged(Qt::DockWidgetArea)),
            this, SLOT(updateToolBoxOrientation(Qt::DockWidgetArea)));
    connect(this, SIGNAL(topLevelChanged(bool)),
            this, SLOT(updateFloating(bool)));
}

void KoToolBoxDocker::setCanvas(KoCanvasBase *canvas)
{
    Q_UNUSED(canvas);
}

void KoToolBoxDocker::unsetCanvas()
{
}

void KoToolBoxDocker::setViewManager(KisViewManager *viewManager)
{
    m_toolBox->setViewManager(viewManager);
}

void KoToolBoxDocker::resizeEvent(QResizeEvent *event)
{
    QDockWidget::resizeEvent(event);
    if (isFloating()) {
        if (width() > height()) {
            setToolBoxOrientation(Qt::Horizontal);
        } else {
            setToolBoxOrientation(Qt::Vertical);
        }
    }
}

void KoToolBoxDocker::updateToolBoxOrientation(Qt::DockWidgetArea area)
{
    m_dockArea = area;
    updateLayoutDir();
    const bool horizontal = (area == Qt::TopDockWidgetArea || area == Qt::BottomDockWidgetArea);
    setToolBoxOrientation(horizontal ? Qt::Horizontal : Qt::Vertical);

    // Rebuild container layout ordering to keep a 1‑px stripe at the window edge
    // Left: [stripe | scroll]   Right: [scroll | stripe]
    // Top:  stripe above scroll Bottom: scroll above stripe
    if (!m_containerLayout || !m_edgeStripe) return;

    // Remove then re-add in the desired order
    m_containerLayout->removeWidget(m_edgeStripe);
    m_containerLayout->removeWidget(m_scrollArea);

    if (horizontal) {
        m_containerLayout->setDirection(QBoxLayout::TopToBottom);
        if (area == Qt::TopDockWidgetArea) {
            m_containerLayout->addWidget(m_edgeStripe);
            m_containerLayout->addWidget(m_scrollArea, 1);
        } else { // Bottom
            m_containerLayout->addWidget(m_scrollArea, 1);
            m_containerLayout->addWidget(m_edgeStripe);
        }
        m_edgeStripe->setFixedHeight(1);
        m_edgeStripe->setMinimumWidth(0);
        m_edgeStripe->setMaximumWidth(QWIDGETSIZE_MAX);
        m_edgeStripe->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    } else {
        m_containerLayout->setDirection(QBoxLayout::LeftToRight);
        if (area == Qt::LeftDockWidgetArea) {
            m_containerLayout->addWidget(m_edgeStripe);
            m_containerLayout->addWidget(m_scrollArea, 1);
        } else { // Right or undocked default
            m_containerLayout->addWidget(m_scrollArea, 1);
            m_containerLayout->addWidget(m_edgeStripe);
        }
        m_edgeStripe->setFixedWidth(1);
        m_edgeStripe->setMinimumHeight(0);
        m_edgeStripe->setMaximumHeight(QWIDGETSIZE_MAX);
        m_edgeStripe->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    }

    m_edgeStripe->setVisible(!isFloating());
}

void KoToolBoxDocker::updateLayoutDir()
{
    if (m_layoutDir == Qt::LayoutDirectionAuto) {
        if (m_dockArea == Qt::RightDockWidgetArea) {
            m_scrollArea->setLayoutDirection(Qt::RightToLeft);
        } else if (m_dockArea == Qt::LeftDockWidgetArea) {
            m_scrollArea->setLayoutDirection(Qt::LeftToRight);
        } else {
            m_scrollArea->unsetLayoutDirection();
        }
    } else {
        m_scrollArea->setLayoutDirection(m_layoutDir);
    }
}

void KoToolBoxDocker::changeLayoutDir(Qt::LayoutDirection dir)
{
    KConfigGroup cfg = KSharedConfig::openConfig()->group("KoToolBox");
    cfg.writeEntry<int>("layoutDir", dir);
    m_layoutDir = dir;
    updateLayoutDir();
}

void KoToolBoxDocker::setToolBoxOrientation(Qt::Orientation orientation)
{
    if (orientation == Qt::Horizontal) {
        setFeatures(features() | QDockWidget::DockWidgetVerticalTitleBar);
        m_scrollArea->setOrientation(Qt::Horizontal);
    } else {
        setFeatures(features() & ~QDockWidget::DockWidgetVerticalTitleBar);
        m_scrollArea->setOrientation(Qt::Vertical);
    }
}

void KoToolBoxDocker::updateFloating(bool v)
{
    m_toolBox->setFloating(v);
    if (m_edgeStripe) {
        m_edgeStripe->setVisible(!v);
    }
    // When re-docked, ensure layout ordering/stripe geometry reflects the area
    if (!v) {
        updateToolBoxOrientation(m_dockArea);
    }
}

void KoToolBoxDocker::contextMenuEvent(QContextMenuEvent *event)
{
    if (!m_contextMenu) {
        m_contextMenu = new QMenu(this);
        m_contextMenu->addSection(i18n("Icon Size"));
        m_toolBox->setupIconSizeMenu(m_contextMenu);

        m_contextMenu->addSection(i18nc("Toolbox layout", "Layout"));
        QActionGroup *layoutActionGroup = new QActionGroup(m_contextMenu);

        QAction *layoutAuto = m_contextMenu->addAction(i18nc("@item:inmenu Toolbox layout direction", "&Automatic"));
        layoutAuto->setActionGroup(layoutActionGroup);
        layoutAuto->setCheckable(true);
        connect(layoutAuto, &QAction::triggered, this, [this]() {
            changeLayoutDir(Qt::LayoutDirectionAuto);
        });

        QAction *layoutLtr = m_contextMenu->addAction(i18nc("@item:inmenu Toolbox layout direction", "&Left-to-right"));
        layoutLtr->setActionGroup(layoutActionGroup);
        layoutLtr->setCheckable(true);
        connect(layoutLtr, &QAction::triggered, this, [this]() {
            changeLayoutDir(Qt::LeftToRight);
        });

        QAction *layoutRtl = m_contextMenu->addAction(i18nc("@item:inmenu Toolbox layout direction", "&Right-to-left"));
        layoutRtl->setActionGroup(layoutActionGroup);
        layoutRtl->setCheckable(true);
        connect(layoutRtl, &QAction::triggered, this, [this]() {
            changeLayoutDir(Qt::RightToLeft);
        });

        switch (m_layoutDir) {
        case Qt::LayoutDirectionAuto:
            layoutAuto->setChecked(true);
            break;
        case Qt::LeftToRight:
            layoutLtr->setChecked(true);
            break;
        case Qt::RightToLeft:
            layoutRtl->setChecked(true);
            break;
        }
    }

    m_contextMenu->exec(event->globalPos());
}
