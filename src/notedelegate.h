#ifndef NOTEDELEGATE_H
#define NOTEDELEGATE_H

#include <QStyledItemDelegate>

/**
 * @brief Кастомный делегат для отображения элемента списка заметок.
 *
 * Рисует заголовок (жирным), теги (акцентным цветом), дату изменения
 * (серым) и первые строки текста. Переопределение paint()/sizeHint()
 * демонстрирует механизм делегатов: данные берутся из модели, а способ
 * их отображения задаётся делегатом независимо от самой модели.
 */
class NoteDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit NoteDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;

private:
    /// Высота одной строки элемента (с учётом отступов).
    int contentHeight(const QStyleOptionViewItem &option,
                      const QModelIndex &index) const;
};

#endif // NOTEDELEGATE_H
