#include "notesync.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkDatagram>
#include <QUdpSocket>

namespace {
const QByteArray kPresencePrefix = "HELLO:NoteKeeper";
} // namespace

NoteSync::NoteSync(QObject *parent)
    : QObject(parent)
    , m_socket(new QUdpSocket(this))
{
    connect(m_socket, &QUdpSocket::readyRead, this, &NoteSync::onReadyRead);
}

bool NoteSync::startListening(quint16 port, QString *error)
{
    // ShareAddress + ReuseAddressHint позволяют нескольким экземплярам
    // приложения слушать один порт одновременно (для локальной синхронизации).
    const bool bound = m_socket->bind(QHostAddress::AnyIPv4, port,
                                      QAbstractSocket::ShareAddress |
                                          QAbstractSocket::ReuseAddressHint);
    if (!bound) {
        if (error)
            *error = m_socket->errorString();
        return false;
    }
    m_port = port;
    return true;
}

void NoteSync::stop()
{
    m_socket->close();
}

void NoteSync::broadcastPresence()
{
    if (m_port == 0)
        return;
    m_socket->writeDatagram(kPresencePrefix, QHostAddress::Broadcast, m_port);
}

void NoteSync::broadcastNotes(const QList<Note> &notes)
{
    if (m_port == 0)
        return;

    QJsonArray array;
    for (const Note &note : notes)
        array.append(note.toJson());
    const QByteArray data = QJsonDocument(array).toJson(QJsonDocument::Compact);

    m_socket->writeDatagram(data, QHostAddress::Broadcast, m_port);
}

void NoteSync::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_socket->receiveDatagram();
        const QByteArray data = datagram.data();

        if (data.startsWith(kPresencePrefix)) {
            emit peerDiscovered(datagram.senderAddress());
            continue;
        }

        // Пытаемся разобрать датаграмму как JSON-массив заметок.
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError)
            continue;

        QList<Note> notes;
        const QJsonArray array = doc.array();
        for (const auto &value : array)
            notes << Note::fromJson(value.toObject());

        if (!notes.isEmpty())
            emit notesReceived(notes);
    }
}
