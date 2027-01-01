#pragma once

#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QColor>
#include <QPen>
#include <QBrush>
#include <QSize>

namespace sensorflow::ui
{

enum class ButtonSymbol
{
    Connect,
    Microphone,
    Stop,
    Copy,
    Save,
    Clear
};

inline QPixmap renderButtonIcon(
    ButtonSymbol symbol,
    const QColor& color,
    int size
)
{
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);

    painter.setRenderHint(QPainter::Antialiasing);

    const qreal scale = size / 24.0;

    painter.scale(scale, scale);

    QPen pen(color);

    pen.setWidthF(1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);

    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (symbol)
    {
        case ButtonSymbol::Connect:
        {
            painter.save();
            painter.translate(12, 12);
            painter.rotate(-45);

            painter.drawRoundedRect(
                QRectF(-10, -4, 9, 8), 3, 3
            );

            painter.drawRoundedRect(
                QRectF(1, -4, 9, 8), 3, 3
            );

            painter.drawLine(
                QPointF(-3, 0), QPointF(3, 0)
            );

            painter.restore();
            break;
        }

        case ButtonSymbol::Microphone:
        {
            painter.drawRoundedRect(
                QRectF(9, 3, 6, 11), 3, 3
            );

            painter.drawArc(
                QRectF(6, 7, 12, 10),
                180 * 16,
                180 * 16
            );

            painter.drawLine(
                QPointF(12, 17), QPointF(12, 21)
            );

            painter.drawLine(
                QPointF(9, 21), QPointF(15, 21)
            );

            break;
        }

        case ButtonSymbol::Stop:
        {
            painter.setBrush(QBrush(color));

            painter.drawRoundedRect(
                QRectF(6, 6, 12, 12), 2, 2
            );

            break;
        }

        case ButtonSymbol::Copy:
        {
            QPainterPath rear;

            rear.moveTo(6, 16);
            rear.lineTo(4, 16);
            rear.quadTo(3, 16, 3, 14);
            rear.lineTo(3, 5);
            rear.quadTo(3, 3, 5, 3);
            rear.lineTo(13, 3);
            rear.quadTo(15, 3, 15, 5);
            rear.lineTo(15, 6);

            painter.drawPath(rear);

            painter.drawRoundedRect(
                QRectF(9, 8, 11, 13), 2, 2
            );

            break;
        }

        case ButtonSymbol::Save:
        {
            QPainterPath outline;

            outline.moveTo(4, 3);
            outline.lineTo(16, 3);
            outline.lineTo(21, 8);
            outline.lineTo(21, 20);
            outline.lineTo(4, 20);
            outline.closeSubpath();

            painter.drawPath(outline);

            painter.drawRect(QRectF(8, 3, 7, 6));
            painter.drawRect(QRectF(8, 14, 9, 6));

            break;
        }

        case ButtonSymbol::Clear:
        {
            painter.drawLine(
                QPointF(4, 6), QPointF(20, 6)
            );

            painter.drawLine(
                QPointF(9, 3), QPointF(15, 3)
            );

            QPainterPath bin;

            bin.moveTo(6, 6);
            bin.lineTo(7, 21);
            bin.lineTo(17, 21);
            bin.lineTo(18, 6);

            painter.drawPath(bin);

            painter.drawLine(
                QPointF(10, 10), QPointF(10, 17)
            );

            painter.drawLine(
                QPointF(14, 10), QPointF(14, 17)
            );

            break;
        }
    }

    painter.end();

    return pixmap;
}

inline QIcon makeButtonIcon(ButtonSymbol symbol)
{
    QIcon icon;

    const QColor normalColor("#E2E8F0");
    const QColor disabledColor("#64748B");

    const int sizes[] = {24, 48};

    for (int size : sizes)
    {
        icon.addPixmap(
            renderButtonIcon(symbol, normalColor, size),
            QIcon::Normal
        );

        icon.addPixmap(
            renderButtonIcon(symbol, normalColor, size),
            QIcon::Active
        );

        icon.addPixmap(
            renderButtonIcon(symbol, disabledColor, size),
            QIcon::Disabled
        );
    }

    return icon;
}

inline void setButtonIcon(
    QPushButton& button,
    ButtonSymbol symbol
)
{
    button.setIcon(makeButtonIcon(symbol));
    button.setIconSize(QSize(20, 20));
}

}
