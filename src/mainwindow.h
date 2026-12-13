#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "note.h"

#include <QMainWindow>

class NoteManager;
class NoteFilterProxyModel;
class TagChartWidget;
class SpinnerWidget;
class ImportWorker;
class QuoteClient;
class NoteSync;
class QThread;
class QHostAddress;

class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QListView;
class QProgressBar;

/**
 * @brief Главное окно приложения «Менеджер заметок».
 *
 * QMainWindow с меню, панелью инструментов и статус-баром. Связывает
 * ядро бизнес-логики (NoteManager), модель-представление (QListView +
 * NoteFilterProxyModel), форму добавления/редактирования, диаграмму
 * тегов (QPainter), фоновый импорт (QThread), HTTP-клиент и UDP-синхронизацию.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // ── CRUD и основные действия ──────────────────────────────
    void addNote();
    void editNote();
    void removeNote();
    void clearAllNotes();
    void saveNow();
    void openSettings();
    void showAbout();
    void showDatabaseView();
    void showFileBrowser();

    // ── Поиск и фильтрация ────────────────────────────────────
    void onSearchTextChanged(const QString &text);
    void onTagFilterChanged(const QString &tag);
    void refreshUiFromData();

    // ── Экспорт / импорт ──────────────────────────────────────
    void exportToJson();
    void exportToXml();
    void exportToCsv();
    void exportToPdf();
    void importFromJson();
    void importFromFile();
    void onImportProgress(int percent);
    void onImportFinished(const QList<Note> &notes);
    void onImportError(const QString &message);

    // ── Сеть ──────────────────────────────────────────────────
    void fetchQuote();
    void onQuoteReceived(const QString &content, const QString &author);
    void onQuoteError(const QString &message);
    void discoverPeers();
    void broadcastNotes();
    void onPeerDiscovered(const QHostAddress &address);
    void onNotesReceived(const QList<Note> &notes);

    // ── Служебные ─────────────────────────────────────────────
    void onManagerStatus(const QString &message);
    void onManagerError(const QString &message);

signals:
    /// Внутренний сигнал, запускающий фоновый импорт в потоке-исполнителе
    /// (соединение через Qt::QueuedConnection, так как рабочий объект
    /// живёт в другом потоке).
    void importFileRequested(const QString &path);

private:
    void setupActions();
    void setupMenuBar();
    void setupToolBar();
    void setupCentralWidget();
    void setupStatusBar();
    void setupBackgroundThread();
    void setupNetwork();
    void applySettings();
    void applyTheme(const QString &themeKey);
    void updateAutosaveLabel();
    void showNotification(const QString &text);

    /// Строка выбранной заметки в исходной модели (или -1).
    int selectedRow() const;
    /// Обновляет список тегов в комбобоксе фильтра.
    void updateTagFilterItems();

    NoteManager *m_manager = nullptr;
    NoteFilterProxyModel *m_proxy = nullptr;

    QListView *m_notesView = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_tagFilter = nullptr;
    TagChartWidget *m_chartWidget = nullptr;
    SpinnerWidget *m_spinner = nullptr;

    QLabel *m_countLabel = nullptr;
    QLabel *m_autosaveLabel = nullptr;
    QLabel *m_notificationLabel = nullptr;
    QProgressBar *m_progressBar = nullptr;

    QAction *m_addAction = nullptr;
    QAction *m_editAction = nullptr;
    QAction *m_removeAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_settingsAction = nullptr;
    QAction *m_importFileAction = nullptr;

    // Фоновый поток и рабочий объект (moveToThread).
    QThread *m_importThread = nullptr;
    ImportWorker *m_importWorker = nullptr;

    QuoteClient *m_quoteClient = nullptr;
    NoteSync *m_noteSync = nullptr;
};

#endif // MAINWINDOW_H
