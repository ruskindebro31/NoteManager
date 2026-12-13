#ifndef NUMERICFILTER_H
#define NUMERICFILTER_H

#include <QObject>

/**
 * @brief Фильтр событий, пропускающий в поле только цифры.
 *
 * Перехватывает QKeyEvent до того, как он достигнет целевого виджета,
 * и блокирует все символы, кроме цифр и служебных клавиш (Backspace,
 * Delete, стрелки, Home/End, Tab). Демонстрирует механизм eventFilter
 * и отличие от переопределения event(): фильтр можно устанавливать на
 * любые виджеты без создания подклассов.
 */
class NumericFilter : public QObject
{
    Q_OBJECT

public:
    explicit NumericFilter(QObject *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // NUMERICFILTER_H
