#ifndef NOTEDIALOG_H
#define NOTEDIALOG_H

#include "note.h"

#include <QDialog>

class QLineEdit;
class QPlainTextEdit;

/**
 * @brief Диалог добавления/редактирования заметки.
 *
 * Форма с полями «Заголовок», «Теги», «Текст», построенная на QFormLayout.
 * Выполняет валидацию: заголовок обязателен и ограничен по длине, теги
 * вводятся через запятую и нормализуются. Является «формой добавления/
 * редактирования» из обязательных модулей сквозного проекта.
 */
class NoteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit NoteDialog(QWidget *parent = nullptr);

    /// Переводит диалог в режим редактирования существующей заметки.
    void setNote(const Note &note);

    /// Возвращает заметку с введёнными данными (id/дата сохраняются при
    /// редактировании).
    Note note() const;

protected:
    void accept() override;

private:
    /// Заполняет поля значениями из m_original.
    void populateFields();

    QLineEdit *m_titleEdit = nullptr;
    QLineEdit *m_tagsEdit = nullptr;
    QPlainTextEdit *m_textEdit = nullptr;

    Note m_original; ///< Исходная заметка (для режима редактирования).
};

#endif // NOTEDIALOG_H
