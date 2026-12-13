#include "notedialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int kTitleMaxLength = 120;
} // namespace

NoteDialog::NoteDialog(QWidget *parent)
    : QDialog(parent)
    , m_titleEdit(new QLineEdit(this))
    , m_tagsEdit(new QLineEdit(this))
    , m_textEdit(new QPlainTextEdit(this))
{
    setWindowTitle(QStringLiteral("Заметка"));
    setModal(true);
    resize(480, 360);

    m_titleEdit->setMaxLength(kTitleMaxLength);
    m_titleEdit->setPlaceholderText(QStringLiteral("Краткий заголовок"));
    m_tagsEdit->setPlaceholderText(QStringLiteral("через запятую: работа, идеи"));

    auto *form = new QFormLayout;
    form->setContentsMargins(12, 12, 12, 12);
    form->addRow(QStringLiteral("Заголовок:"), m_titleEdit);
    form->addRow(QStringLiteral("Теги:"), m_tagsEdit);
    form->addRow(QStringLiteral("Текст:"), m_textEdit);

    auto *buttons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    connect(buttons, &QDialogButtonBox::accepted, this, &NoteDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &NoteDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void NoteDialog::setNote(const Note &note)
{
    m_original = note;
    populateFields();
}

void NoteDialog::populateFields()
{
    m_titleEdit->setText(m_original.title());
    m_tagsEdit->setText(m_original.tags().join(QStringLiteral(", ")));
    m_textEdit->setPlainText(m_original.text());
}

Note NoteDialog::note() const
{
    // Сохраняем id и дату создания исходной заметки при редактировании.
    Note result = m_original;
    result.setTitle(m_titleEdit->text().trimmed());
    result.setText(m_textEdit->toPlainText());

    QStringList tags;
    const QStringList raw = m_tagsEdit->text().split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString &tag : raw) {
        const QString trimmed = tag.trimmed();
        if (!trimmed.isEmpty() && !tags.contains(trimmed, Qt::CaseInsensitive))
            tags << trimmed;
    }
    result.setTags(tags);
    return result;
}

void NoteDialog::accept()
{
    // Валидация: заголовок не может быть пустым.
    if (m_titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверка ввода"),
                             QStringLiteral("Заголовок не может быть пустым."));
        m_titleEdit->setFocus();
        return;
    }
    QDialog::accept();
}
