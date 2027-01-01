#pragma once

#include <QWidget>
#include <QPainter>
#include <QPaintEvent>
#include <QJsonArray>
#include <QTimer>
#include <QSizePolicy>

#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace sensorflow::ui
{

class AudioWaveformWidget : public QWidget
{
public:

    explicit AudioWaveformWidget(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(78);
        setMaximumHeight(96);

        setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Fixed
        );

        setAccessibleName("Microphone audio activity");

        staleTimer_.setSingleShot(true);
        staleTimer_.setInterval(750);

        QObject::connect(
            &staleTimer_,
            &QTimer::timeout,
            this,
            [this]()
            {
                clearLevels();
            }
        );
    }

    void setActive(bool active)
    {
        if (active_ == active)
            return;

        active_ = active;

        staleTimer_.stop();

        clearLevels();
    }

    void appendLevels(const QJsonArray& levels)
    {
        if (!active_ || levels.size() != 4)
            return;

        for (const auto& value : levels)
        {
            if (!value.isDouble())
                return;

            const double level = value.toDouble();

            if (!std::isfinite(level) ||
                level < 0.0 || level > 1.0)
                return;
        }

        for (const auto& value : levels)
        {
            levels_[writeIndex_] = value.toDouble();

            writeIndex_ =
                (writeIndex_ + 1) % BarCount;
        }

        staleTimer_.start();

        update();
    }

protected:

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);

        painter.setRenderHint(
            QPainter::Antialiasing
        );

        painter.fillRect(
            rect(),
            QColor("#171b22")
        );

        painter.setPen(QColor("#344053"));
        painter.setBrush(QColor("#11151d"));

        painter.drawRoundedRect(
            QRectF(rect()).adjusted(
                0.5, 0.5, -0.5, -0.5
            ),
            8, 8
        );

        const double padding = 12.0;
        const double center = height() / 2.0;

        const double availableWidth =
            width() - 2.0 * padding;

        if (availableWidth <= 0.0)
            return;

        const double step =
            availableWidth / BarCount;

        QPen pen(
            active_
                ? QColor("#69bffa")
                : QColor("#475569")
        );

        pen.setWidthF(
            std::clamp(step * 0.52, 1.0, 5.0)
        );

        pen.setCapStyle(Qt::RoundCap);

        painter.setPen(pen);

        for (std::size_t i = 0; i < BarCount; ++i)
        {
            const std::size_t index =
                (writeIndex_ + i) % BarCount;

            const double amplitude =
                normalizedLevel(levels_[index]);

            const double halfHeight =
                1.0 + amplitude * (center - 10.0);

            const double x =
                padding + (i + 0.5) * step;

            painter.drawLine(
                QPointF(x, center - halfHeight),
                QPointF(x, center + halfHeight)
            );
        }
    }

private:

    static constexpr std::size_t BarCount = 64;

    std::array<double, BarCount> levels_{};

    std::size_t writeIndex_ = 0;

    bool active_ = false;

    QTimer staleTimer_;

    void clearLevels()
    {
        levels_.fill(0.0);
        writeIndex_ = 0;

        update();
    }

    static double normalizedLevel(double level)
    {
        if (level <= 0.0)
            return 0.0;

        const double db = 20.0 * std::log10(level);

        return std::clamp(
            (db + 48.0) / 42.0,
            0.0,
            1.0
        );
    }
};

}
