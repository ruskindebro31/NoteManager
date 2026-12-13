#include "notemanager.h"

#include "notemodel.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>
#include <QTextStream>
#include <QTimer>
#include <QXmlStreamWriter>

namespace {
constexpr int kMinAutosaveSeconds = 5;

/// Экранирует символы &, <, > для безопасного включения в HTML.
QString escapeHtml(QString text)
{
    text.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
    text.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
    text.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
    return text;
}

/// Заменяет переводы строк на HTML-абзацы.
QString toHtmlParagraphs(const QString &text)
{
    QString escaped = escapeHtml(text);
    const QStringList lines = escaped.split(QLatin1Char('\n'));
    QStringList paragraphs;
    for (const QString &line : lines)
        paragraphs << QStringLiteral("<p>%1</p>").arg(line);
    return paragraphs.join(QString());
}
} // namespace

NoteManager::NoteManager(QObject *parent)
    : QObject(parent)
    , m_model(new NoteModel(this))
    , m_autosaveTimer(new QTimer(this))
{
    // Автосохранение: таймер периодически вызывает слот save().
    m_autosaveTimer->setInterval(m_autosaveIntervalSeconds * 1000);
    connect(m_autosaveTimer, &QTimer::timeout, this, &NoteManager::save);
}

NoteManager::~NoteManager()
{
    // Дерево объектов Qt: дочерние объекты (NoteModel, QTimer) удаляются
    // автоматически при уничтожении родителя — здесь это видно по логу.
    qDebug() << "~NoteManager: объект уничтожен, дочерние объекты удалены Qt";
}

int NoteManager::noteCount() const
{
    return m_model->count();
}

bool NoteManager::initialize(const QString &dbPath, QString *error)
{
    if (!m_repository.open(dbPath, error))
        return false;
    if (!m_repository.createSchema(error))
        return false;
    load();
    return true;
}

quint64 NoteManager::generateUniqueId() const
{
    quint64 maxId = 0;
    const QList<Note> &notes = m_model->notes();
    for (const Note &note : notes)
        maxId = qMax(maxId, note.id());
    return maxId + 1;
}

void NoteManager::addNote(const Note &note)
{
    Note n = note;
    const QDateTime now = QDateTime::currentDateTime();
    if (!n.created().isValid())
        n.setCreated(now);
    n.setModified(now);

    // Назначаем уникальный id, если его нет или он уже занят.
    if (n.id() == 0 || m_model->rowOfId(n.id()) != -1)
        n.setId(generateUniqueId());

    m_model->addNote(n);
    const int row = m_model->rowOfId(n.id());
    emit noteAdded(row);
    emit statusMessage(QStringLiteral("Добавлена заметка: %1").arg(n.title()));
}

void NoteManager::removeNoteAt(int row)
{
    // Инвариант: корректный индекс (Q_ASSERT — отладочная проверка).
    Q_ASSERT(row >= 0 && row < m_model->count());
    if (row < 0 || row >= m_model->count())
        return;
    m_model->removeNote(row);
    emit noteRemoved(row);
    emit statusMessage(QStringLiteral("Заметка удалена"));
}

void NoteManager::updateNoteAt(int row, const Note &note)
{
    Q_ASSERT(row >= 0 && row < m_model->count());
    if (row < 0 || row >= m_model->count())
        return;
    Note n = note;
    n.setModified(QDateTime::currentDateTime());
    m_model->updateNote(row, n);
    emit noteUpdated(row);
    emit statusMessage(QStringLiteral("Заметка обновлена: %1").arg(n.title()));
}

void NoteManager::clearNotes()
{
    if (m_model->count() == 0)
        return;
    m_model->clear();
    emit notesCleared();
    emit statusMessage(QStringLiteral("Все заметки удалены"));
}

void NoteManager::save()
{
    QString error;
    if (!m_repository.saveAll(m_model->notes(), &error)) {
        emit errorOccurred(error);
        return;
    }
    emit saved();
}

void NoteManager::load()
{
    if (!m_repository.isOpen())
        return;
    QString error;
    const QList<Note> notes = m_repository.loadAll(&error);
    if (!error.isEmpty()) {
        emit errorOccurred(error);
        return;
    }
    m_model->setNotes(notes);
    emit loaded(notes.size());
}

void NoteManager::setAutosaveEnabled(bool enabled)
{
    if (m_autosaveEnabled == enabled)
        return;
    m_autosaveEnabled = enabled;
    if (enabled)
        m_autosaveTimer->start();
    else
        m_autosaveTimer->stop();
}

void NoteManager::setAutosaveInterval(int seconds)
{
    seconds = qMax(kMinAutosaveSeconds, seconds);
    m_autosaveIntervalSeconds = seconds;
    m_autosaveTimer->setInterval(seconds * 1000);
    if (m_autosaveEnabled)
        m_autosaveTimer->start();
}

bool NoteManager::exportJson(const QString &filePath, QString *error) const
{
    QJsonArray array;
    const QList<Note> &notes = m_model->notes();
    for (const Note &note : notes)
        array.append(note.toJson());

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QJsonDocument doc(array);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

bool NoteManager::importJson(const QString &filePath, QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = parseError.errorString();
        return false;
    }

    const QJsonArray array = doc.array();
    for (const auto &value : array)
        addNote(Note::fromJson(value.toObject()));
    return true;
}

bool NoteManager::exportXml(const QString &filePath, QString *error) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("notes"));

    const QList<Note> &notes = m_model->notes();
    for (const Note &note : notes) {
        xml.writeStartElement(QStringLiteral("note"));
        xml.writeAttribute(QStringLiteral("id"), QString::number(note.id()));
        xml.writeTextElement(QStringLiteral("title"), note.title());
        xml.writeTextElement(QStringLiteral("text"), note.text());
        xml.writeTextElement(QStringLiteral("tags"), note.tags().join(QLatin1Char(',')));
        xml.writeTextElement(QStringLiteral("created"),
                             note.created().toString(Qt::ISODate));
        xml.writeTextElement(QStringLiteral("modified"),
                             note.modified().toString(Qt::ISODate));
        xml.writeEndElement(); // note
    }

    xml.writeEndElement(); // notes
    xml.writeEndDocument();
    file.close();
    return true;
}

bool NoteManager::exportCsv(const QString &filePath, QString *error) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QTextStream out(&file);
    // BOM для корректного открытия CSV с кириллицей в Excel.
    out.setGenerateByteOrderMark(true);

    out << QStringLiteral("id;title;text;tags;created;modified\n");
    const QList<Note> &notes = m_model->notes();
    for (const Note &note : notes) {
        // Разделитель «;» — дружелюбнее для русской локали Excel.
        QStringList row;
        row << QString::number(note.id())
            << note.title().replace(QLatin1Char(';'), QStringLiteral(", "))
            << note.text().replace(QLatin1Char('\n'), QStringLiteral(" "))
                       .replace(QLatin1Char(';'), QStringLiteral(", "))
            << note.tags().join(QLatin1Char(' '))
            << note.created().toString(Qt::ISODate)
            << note.modified().toString(Qt::ISODate);
        out << row.join(QLatin1Char(';')) << QLatin1Char('\n');
    }
    file.close();
    return true;
}

QString NoteManager::toHtml() const
{
    QString html;
    html += QStringLiteral(
        "<h1>Заметки</h1>"
        "<p>Сгенерировано: %1 · Всего заметок: %2</p>")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm")),
                     QString::number(m_model->count()));

    const QList<Note> &notes = m_model->notes();
    for (const Note &note : notes) {
        html += QStringLiteral("<h2>%1</h2>").arg(escapeHtml(note.title()));
        QString meta;
        if (!note.tags().isEmpty())
            meta += QStringLiteral("Теги: %1").arg(escapeHtml(note.tagsString()));
        meta += QStringLiteral(" · Изменено: %1")
                    .arg(note.modified().toString(QStringLiteral("dd.MM.yyyy HH:mm")));
        html += QStringLiteral("<p><i>%1</i></p>").arg(meta);
        if (!note.text().isEmpty())
            html += toHtmlParagraphs(note.text());
        html += QStringLiteral("<hr/>");
    }
    return html;
}

bool NoteManager::exportPdf(const QString &filePath, QString *error) const
{
    // QPdfWriter — устройство вывода PDF, использующее QPainter/QTextDocument.
    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setTitle(QStringLiteral("Заметки"));
    writer.setCreator(QStringLiteral("NoteKeeper"));

    // QTextDocument автоматически разбивает HTML на страницы.
    QTextDocument doc;
    doc.setDefaultFont(QFont(QStringLiteral("Segoe UI"), 11));
    doc.setHtml(toHtml());

    doc.print(&writer);

    if (error && !QFile::exists(filePath))
        *error = QStringLiteral("Не удалось создать PDF-файл");
    return QFile::exists(filePath);
}
