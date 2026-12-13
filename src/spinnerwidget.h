#ifndef SPINNERWIDGET_H
#define SPINNERWIDGET_H

#include <QWidget>

class QPropertyAnimation;

/**
 * @brief Кастомный виджет-спиннер (индикатор загрузки).
 *
 * Рисует вращающуюся дугу через QPainter. Угол поворота анимируется
 * QPropertyAnimation через пользовательское свойство angle, объявленное
 * через Q_PROPERTY. Анимация работает через цикл событий и не блокирует
 * GUI-поток.
 */
class SpinnerWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)

public:
    explicit SpinnerWidget(QWidget *parent = nullptr);

    int angle() const { return m_angle; }
    void setAngle(int angle);

    /// Запускает бесконечное вращение.
    void start();
    /// Останавливает вращение.
    void stop();
    bool isActive() const;

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_angle = 0;
    QPropertyAnimation *m_animation = nullptr;
};

#endif // SPINNERWIDGET_H
