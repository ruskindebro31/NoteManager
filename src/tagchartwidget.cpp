#include "tagchartwidget.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPaintEvent>

namespace {
constexpr int kMargin = 14;
constexpr int kBarHeight = 22;
constexpr int kBarSpacing = 8;
} // namespace

TagChartWidget::TagChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(220, 160);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void TagChartWidget::setNotes(const QList<Note> &notes)
{
    m_notes = notes;
    // Перерисовка вызывается через update(), а не прямой вызов paintEvent().
    update();
}

QSize TagChartWidget::sizeHint() const
{
    return QSize(300, 220);
}

QSize TagChartWidget::minimumSizeHint() const
{
    return QSize(220, 160);
}

QList<QPair<QString, int>> TagChartWidget::computeTagCounts() const
{
    QHash<QString, int> counts;
    for (const Note &note : m_notes) {
        for (const QString &tag : note.tags()) {
            const QString key = tag.trimmed();
            if (!key.isEmpty())
                counts[key.toLower()] += 1;
        }
    }

    QList<QPair<QString, int>> result;
    for (auto it = counts.constBegin(); it != counts.constEnd(); ++it)
        result.append(qMakePair(it.key(), it.value()));

    // Сортировка по убыванию количества.
    std::sort(result.begin(), result.end(),
              [](const QPair<QString, int> &a, const QPair<QString, int> &b) {
                  return a.second > b.second;
              });
    return result;
}

void TagChartWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Заголовок.
    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(titleFont.pointSizeF() + 1);
    painter.setFont(titleFont);
    painter.setPen(palette().text().color());
    painter.drawText(QRect(kMargin, kMargin, width() - 2 * kMargin, 24),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Заметки по тегам"));

    const QList<QPair<QString, int>> counts = computeTagCounts();
    if (counts.isEmpty()) {
        painter.setFont(font());
        painter.setPen(palette().placeholderText().color());
        painter.drawText(rect(), Qt::AlignCenter,
                         QStringLiteral("Добавьте заметки с тегами,\nчтобы увидеть статистику"));
        return;
    }

    const int maxCount = counts.first().second;
    const int top = kMargin + 36;
    const int labelWidth = qMax(80, width() / 4);
    const int barAreaLeft = kMargin + labelWidth;
    const int barAreaWidth = qMax(40, width() - barAreaLeft - kMargin);

    painter.setFont(font());
    QFontMetrics fm(font());

    for (int i = 0; i < counts.size(); ++i) {
        const int y = top + i * (kBarHeight + kBarSpacing);
        if (y + kBarHeight > height() - kMargin)
            break;

        const QString &tag = counts.at(i).first;
        const int count = counts.at(i).second;

        // Подпись тега.
        painter.setPen(palette().text().color());
        const QString elided = fm.elidedText(tag, Qt::ElideRight, labelWidth - 8);
        painter.drawText(QRect(kMargin, y, labelWidth - 8, kBarHeight),
                         Qt::AlignRight | Qt::AlignVCenter, elided);

        // Заливка фона дорожки.
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().midlight());
        painter.drawRoundedRect(QRectF(barAreaLeft, y + 3, barAreaWidth, kBarHeight - 6),
                                4, 4);

        // Полоса значения с градиентом.
        const int barWidth =
            count > 0 ? qMax(8, static_cast<int>(barAreaWidth * count / maxCount)) : 0;
        QLinearGradient gradient(barAreaLeft, 0, barAreaLeft + barAreaWidth, 0);
        gradient.setColorAt(0.0, palette().highlight().color());
        gradient.setColorAt(1.0, palette().highlight().color().lighter(140));
        painter.setBrush(QBrush(gradient));
        painter.drawRoundedRect(QRectF(barAreaLeft, y + 3, barWidth, kBarHeight - 6),
                                4, 4);

        // Число у конца полосы.
        painter.setPen(palette().text().color());
        painter.drawText(QRect(barAreaLeft + barWidth + 6, y, 40, kBarHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, QString::number(count));
    }
}
