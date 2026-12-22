// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
//
// SmechDesktop's window title bar: the taskbar's dark surface, the app's icon and title on the left, minimize,
// maximize and close on the right, and the accent line of the taskbar under the active window.  Colors come from the
// user's KDE color scheme.
#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationButton>
#include <KDecoration3/DecorationButtonGroup>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KPluginFactory>

#include <QIcon>
#include <QPainter>
#include <QPainterPath>

using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;
using KDecoration3::DecorationButtonType;

namespace
{
constexpr qreal kTitleHeight = 34;
constexpr qreal kButtonSide = 32; // buttons are squares, above the 2 px accent line
constexpr qreal kRadius = 10;
constexpr int kShadow = 28;

// One soft shadow shared by all windows.
std::shared_ptr<KDecoration3::DecorationShadow> windowShadow()
{
    static std::shared_ptr<KDecoration3::DecorationShadow> shadow;
    if (shadow)
        return shadow;
    const int side = 4 * kShadow;
    QImage image(side, side, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    const QRectF window = QRectF(image.rect()).adjusted(kShadow, kShadow, -kShadow, -kShadow);
    for (int i = kShadow; i > 0; --i) { // many faint layers, denser towards the window
        p.setBrush(QColor(0, 0, 0, 5));
        p.drawRoundedRect(window.adjusted(-i, -i + 4, i, i + 4), kRadius + i, kRadius + i);
    }
    p.setCompositionMode(QPainter::CompositionMode_Clear);
    p.setBrush(Qt::black);
    p.drawRoundedRect(window, kRadius, kRadius);
    p.end();
    shadow = std::make_shared<KDecoration3::DecorationShadow>();
    shadow->setPadding(QMargins(kShadow, kShadow, kShadow, kShadow));
    shadow->setInnerShadowRect(QRect(side / 2, side / 2, 1, 1));
    shadow->setShadow(image);
    return shadow;
}
}

class SmechButton : public KDecoration3::DecorationButton
{
    Q_OBJECT
public:
    SmechButton(DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent)
        : DecorationButton(type, decoration, parent)
    {
        setGeometry(QRectF(0, 0, kButtonSide, kTitleHeight));
        connect(this, &DecorationButton::hoveredChanged, this, [this] { update(); });
    }

    static KDecoration3::DecorationButton *create(DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent)
    {
        return new SmechButton(type, decoration, parent);
    }

    void paint(QPainter *p, const QRectF &) override
    {
        if (!isVisible() || !decoration())
            return;
        const auto *w = decoration()->window();
        const bool active = w->isActive();
        QColor ink = w->color(active ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::Foreground);
        const QRectF square(geometry().x(), geometry().y(), kButtonSide, kButtonSide);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        if (isHovered() || isPressed() || (isChecked() && type() != DecorationButtonType::Maximize)) {
            // Highlight: red with a white sign for close, white with a black sign for every other button.
            const bool close = type() == DecorationButtonType::Close;
            QColor fill = close ? QColor(0xe5, 0x48, 0x4d) : QColor(Qt::white);
            if (isPressed())
                fill = fill.darker(118);
            ink = close ? Qt::white : Qt::black;
            // A thin edge keeps the white highlight visible on a light title bar.
            // A sharp square, as on Windows; the thin edge keeps the white one visible on a light title bar.
            p->setRenderHint(QPainter::Antialiasing, false);
            p->fillRect(square, fill);
            if (!close) {
                p->setPen(QPen(QColor(0, 0, 0, 60), 1));
                p->setBrush(Qt::NoBrush);
                p->drawRect(square.adjusted(0.5, 0.5, -0.5, -0.5));
            }
            p->setRenderHint(QPainter::Antialiasing, true);
        }
        QPen pen(ink, 1.4);
        pen.setCapStyle(Qt::RoundCap);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        const QPointF c = square.center();
        switch (type()) {
        case DecorationButtonType::Close:
            p->drawLine(c + QPointF(-5, -5), c + QPointF(5, 5));
            p->drawLine(c + QPointF(5, -5), c + QPointF(-5, 5));
            break;
        case DecorationButtonType::Minimize:
            p->drawLine(c + QPointF(-5.5, 0), c + QPointF(5.5, 0));
            break;
        case DecorationButtonType::Maximize:
            if (isChecked()) { // restore: two overlapping squares
                p->drawRoundedRect(QRectF(c.x() - 5, c.y() - 2.5, 8, 8), 1.5, 1.5);
                p->drawPolyline(QPolygonF{c + QPointF(-2, -5), c + QPointF(5.5, -5), c + QPointF(5.5, 2.5)});
            } else {
                p->drawRoundedRect(QRectF(c.x() - 5, c.y() - 5, 10, 10), 1.5, 1.5);
            }
            break;
        case DecorationButtonType::Menu:
            w->icon().paint(p, QRect(int(c.x()) - 9, int(c.y()) - 9, 18, 18));
            break;
        default: // any other button a user adds: a plain dot, so it can still be seen and clicked
            p->setBrush(ink);
            p->drawEllipse(c, 3, 3);
        }
        p->restore();
    }
};

class SmechDecoration : public KDecoration3::Decoration
{
    Q_OBJECT
public:
    SmechDecoration(QObject *parent, const QVariantList &args)
        : Decoration(parent, args)
    {
    }

    bool init() override
    {
        auto *w = window();
        m_left = new KDecoration3::DecorationButtonGroup(KDecoration3::DecorationButtonGroup::Position::Left, this, &SmechButton::create);
        m_right = new KDecoration3::DecorationButtonGroup(KDecoration3::DecorationButtonGroup::Position::Right, this, &SmechButton::create);
        connect(w, &KDecoration3::DecoratedWindow::widthChanged, this, [this] { arrange(); });
        connect(w, &KDecoration3::DecoratedWindow::maximizedChanged, this, [this] { arrange(); });
        connect(w, &KDecoration3::DecoratedWindow::activeChanged, this, [this] { update(); });
        connect(w, &KDecoration3::DecoratedWindow::captionChanged, this, [this] { update(); });
        connect(w, &KDecoration3::DecoratedWindow::iconChanged, this, [this] { update(); });
        connect(w, &KDecoration3::DecoratedWindow::paletteChanged, this, [this] { update(); });
        setOpaque(false);
        arrange();
        return true;
    }

    void paint(QPainter *p, const QRectF &repaintArea) override
    {
        const auto *w = window();
        const bool active = w->isActive();
        const ColorGroup group = active ? ColorGroup::Active : ColorGroup::Inactive;
        const qreal width = w->width();
        const qreal radius = w->isMaximized() ? 0 : kRadius;

        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        QPainterPath bar; // rounded at the top only
        bar.addRoundedRect(QRectF(0, 0, width, kTitleHeight + radius), radius, radius);
        // Narrow, never replace, the repaint region: buttons outside it are not painted again.
        p->setClipRect(QRectF(0, 0, width, kTitleHeight), Qt::IntersectClip);
        p->fillPath(bar, w->color(group, ColorRole::TitleBar));

        const qreal left = m_left->geometry().width() + 12;
        const qreal right = width - m_right->geometry().width() - 12;
        qreal x = left;
        if (!w->icon().isNull() && !m_left->hasButton(DecorationButtonType::Menu)) {
            w->icon().paint(p, QRect(int(x), int((kTitleHeight - 18) / 2), 18, 18));
            x += 18 + 9;
        }
        QColor ink = w->color(group, ColorRole::Foreground);
        if (!active)
            ink.setAlphaF(0.65);
        p->setPen(ink);
        p->setFont(settings()->font());
        if (right > x) {
            const QString title = p->fontMetrics().elidedText(w->caption(), Qt::ElideRight, int(right - x));
            p->drawText(QRectF(x, 0, right - x, kTitleHeight), Qt::AlignLeft | Qt::AlignVCenter, title);
        }
        if (active) {
            p->fillRect(QRectF(0, kTitleHeight - 2, width, 2), w->palette().color(QPalette::Highlight));
        }
        p->restore();

        m_left->paint(p, repaintArea);
        m_right->paint(p, repaintArea);
    }

private:
    void arrange()
    {
        const auto *w = window();
        const bool maximized = w->isMaximized();
        setBorders(QMarginsF(0, kTitleHeight, 0, 0));
        setResizeOnlyBorders(maximized ? QMarginsF() : QMarginsF(8, 8, 8, 8));
        setTitleBar(QRectF(0, 0, w->width(), kTitleHeight));
        setBorderRadius(KDecoration3::BorderRadius(0, 0, maximized ? 0 : kRadius, maximized ? 0 : kRadius));
        setShadow(maximized ? nullptr : windowShadow());
        m_left->setSpacing(0);
        m_right->setSpacing(0);
        // Inset by the corner radius, so the rounded window corner never cuts into a square.
        m_left->setPos(QPointF(maximized ? 0 : kRadius, 0));
        m_right->setPos(QPointF(w->width() - m_right->geometry().width() - (maximized ? 0 : kRadius), 0));
        update();
    }

    KDecoration3::DecorationButtonGroup *m_left = nullptr;
    KDecoration3::DecorationButtonGroup *m_right = nullptr;
};

K_PLUGIN_FACTORY_WITH_JSON(SmechDecorationFactory, "smechdecoration.json", registerPlugin<SmechDecoration>();)

#include "smechdecoration.moc"
