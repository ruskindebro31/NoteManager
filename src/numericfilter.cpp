#include "numericfilter.h"

#include <QEvent>
#include <QKeyEvent>

NumericFilter::NumericFilter(QObject *parent)
    : QObject(parent)
{
}

bool NumericFilter::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched);

    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);

        // Ctrl-комбинации (копировать/вставить/выделить всё) пропускаем,
        // чтобы не сломать стандартное поведение поля.
        if (keyEvent->modifiers() & Qt::ControlModifier)
            return false;

        const int key = keyEvent->key();

        const bool isDigit = key >= Qt::Key_0 && key <= Qt::Key_9;
        const bool isNavigation = key == Qt::Key_Backspace || key == Qt::Key_Delete ||
                                  key == Qt::Key_Left || key == Qt::Key_Right ||
                                  key == Qt::Key_Home || key == Qt::Key_End ||
                                  key == Qt::Key_Tab || key == Qt::Key_Return ||
                                  key == Qt::Key_Enter;

        if (isDigit || isNavigation)
            return false; // пропускаем событие дальше

        return true; // блокируем ввод букв и прочих символов
    }

    // Остальные события обрабатываются стандартно.
    return QObject::eventFilter(watched, event);
}
