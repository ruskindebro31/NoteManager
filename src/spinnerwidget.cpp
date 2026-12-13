#include "spinnerwidget.h"

#include <QPainter>
#include <QPropertyAnimation>

namespace {
constexpr int kAnimationDurationMs = 900;
constexpr int kPenWidth = 3;
} // namespace

SpinnerWidget::SpinnerWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(28, 28);
    setVisible(false);
}

void SpinnerWidget::setAngle(int angle)
{
    m_angle = angle % 360;
    update(); // анимация «тянет» свойство, а перерисовку инициируем сами
}

void SpinnerWidget::start()
{
    if (!m_animation) {
        m_animation = new QPropertyAnimation(this, "angle");
        m_animation->setStartValue(0);
        m_animation->setEndValue(360);
        m_animation->setDuration(kAnimationDurationMs);
        m_animation->setLoopCount(-1); // бесконечно
    }
    setVisible(true);
    m_animation->start();
}

void SpinnerWidget::stop()
{
    if (m_animation)
        m_animation->stop();
    setVisible(false);
}

bool SpinnerWidget::isActive() const
{
    return m_animation && m_animation->state() == QAbstractAnimation::Running;
}

QSize SpinnerWidget::sizeHint() const
{
    return QSize(28, 28);
}

void SpinnerWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int side = qMin(width(), height()) - 2 * kPenWidth;
    const QRectF rect((width() - side) / 2.0, (height() - side) / 2.0, side, side);

    // Дорожка (фоновая окружность).
    painter.setPen(QPen(palette().mid().color(), kPenWidth));
    painter.drawEllipse(rect);

    // Вращающаяся дуга.
    painter.setPen(QPen(palette().highlight().color(), kPenWidth,
                        Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(rect, -m_angle * 16, 110 * 16);
}
