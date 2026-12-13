#ifndef NOTESYNC_H
#define NOTESYNC_H

#include "note.h"

#include <QHostAddress>
#include <QObject>

class QUdpSocket;

/**
 * @brief Сетевая синхронизация заметок по UDP.
 *
 * Демонстрирует работу с QUdpSocket: широковещательная рассылка
 * (broadcast) для обнаружения других экземпляров приложения и обмен
 * датаграммами с заметками в локальной сети. UDP не гарантирует
 * доставку, но не требует соединения и быстр — подходит для локальной
 * синхронизации.
 */
class NoteSync : public QObject
{
    Q_OBJECT

public:
    explicit NoteSync(QObject *parent = nullptr);

    /// Привязывает сокет к порту и начинает прослушивание.
    bool startListening(quint16 port, QString *error = nullptr);
    void stop();
    quint16 port() const { return m_port; }

public slots:
    /// Рассылает широковещательное «Я здесь» для обнаружения пиров.
    void broadcastPresence();
    /// Рассылает все заметки в локальную сеть.
    void broadcastNotes(const QList<Note> &notes);

signals:
    void peerDiscovered(const QHostAddress &address);
    void notesReceived(const QList<Note> &notes);

private slots:
    void onReadyRead();

private:
    QUdpSocket *m_socket = nullptr;
    quint16 m_port = 0;
};

#endif // NOTESYNC_H
