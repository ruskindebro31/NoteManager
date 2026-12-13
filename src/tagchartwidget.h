#ifndef TAGCHARTWIDGET_H
#define TAGCHARTWIDGET_H

#include "note.h"

#include <QList>
#include <QWidget>

/**
 * @brief Кастомный виджет — горизонтальная диаграмма «заметок по тегам».
 *
 * Переопределяет paintEvent() и рисует данные через QPainter с
 * включённым сглаживанием (Antialiasing), используя QPen и QBrush.
 * Визуализирует реальные данные проекта — частоту использования тегов.
 */
class TagChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TagChartWidget(QWidget *parent = nullptr);

    /// Передаёт виджету заметки для построения диаграммы.
    void setNotes(const QList<Note> &notes);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    /// Подсчитывает частоту каждого тега (пары «тег — количество»).
    QList<QPair<QString, int>> computeTagCounts() const;

    QList<Note> m_notes;
};

#endif // TAGCHARTWIDGET_H
