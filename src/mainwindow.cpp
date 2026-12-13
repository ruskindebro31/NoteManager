#include "mainwindow.h"

#include "importworker.h"
#include "filebrowserdialog.h"
#include "notedelegate.h"
#include "notedialog.h"
#include "notefilterproxymodel.h"
#include "notemanager.h"
#include "notemodel.h"
#include "notesync.h"
#include "quoteclient.h"
#include "settingsdialog.h"
#include "spinnerwidget.h"
#include "tagchartwidget.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QSqlDatabase>
#include <QSqlTableModel>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableView>
#include <QThread>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

namespace {
constexpr quint16 kSyncPort = 45678;
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("NoteKeeper — Менеджер заметок"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    resize(960, 600);

    // ── Ядро бизнес-логики и хранилище ────────────────────────
    m_manager = new NoteManager(this);
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString error;
    if (!m_manager->initialize(dataDir + QStringLiteral("/notes.db"), &error)) {
        qCritical() << "Не удалось инициализировать хранилище:" << error;
        QMessageBox::critical(this, QStringLiteral("Ошибка"),
                              QStringLiteral("Не удалось открыть базу данных:\n%1").arg(error));
    }

    // ── Прокси-модель для поиска/фильтрации ───────────────────
    m_proxy = new NoteFilterProxyModel(this);
    m_proxy->setSourceModel(m_manager->model());

    setupActions();
    setupMenuBar();
    setupToolBar();
    setupCentralWidget();
    setupStatusBar();
    setupBackgroundThread();
    setupNetwork();

    // ── Соединения ядра с интерфейсом ─────────────────────────
    connect(m_manager, &NoteManager::noteAdded, this, &MainWindow::refreshUiFromData);
    connect(m_manager, &NoteManager::noteRemoved, this, &MainWindow::refreshUiFromData);
    connect(m_manager, &NoteManager::noteUpdated, this, &MainWindow::refreshUiFromData);
    connect(m_manager, &NoteManager::notesCleared, this, &MainWindow::refreshUiFromData);
    connect(m_manager, &NoteManager::loaded, this, &MainWindow::refreshUiFromData);
    connect(m_manager, &NoteManager::statusMessage, this, &MainWindow::onManagerStatus);
    connect(m_manager, &NoteManager::errorOccurred, this, &MainWindow::onManagerError);
    connect(m_manager, &NoteManager::saved, this, [this]() {
        statusBar()->showMessage(QStringLiteral("Сохранено"), 2000);
        qInfo("Данные сохранены в SQLite");
    });

    // ── Восстановление окна и настроек ────────────────────────
    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray());
    restoreState(settings.value(QStringLiteral("window/state")).toByteArray());
    applySettings();

    refreshUiFromData();
    statusBar()->showMessage(QStringLiteral("Готово"));
    qInfo("Главное окно создано, заметок: %d", m_manager->noteCount());
}

MainWindow::~MainWindow()
{
    // Корректное завершение фонового потока (quit() → wait() → delete).
    if (m_importThread) {
        m_importWorker->cancel();
        m_importThread->quit();
        m_importThread->wait();
        delete m_importWorker;
        delete m_importThread;
    }
    qDebug() << "~MainWindow: окно уничтожено, дерево объектов Qt удалено автоматически";
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    m_manager->save();
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("window/state"), saveState());
    event->accept();
}

// ────────────────────────────────────────────────────────────────
// Инициализация интерфейса
// ────────────────────────────────────────────────────────────────

void MainWindow::setupActions()
{
    m_addAction = new QAction(QIcon(QStringLiteral(":/icons/add.svg")),
                              QStringLiteral("Добавить"), this);
    m_addAction->setShortcut(QKeySequence::New); // Ctrl+N
    connect(m_addAction, &QAction::triggered, this, &MainWindow::addNote);

    m_editAction = new QAction(QIcon(QStringLiteral(":/icons/edit.svg")),
                               QStringLiteral("Редактировать"), this);
    connect(m_editAction, &QAction::triggered, this, &MainWindow::editNote);

    m_removeAction = new QAction(QIcon(QStringLiteral(":/icons/remove.svg")),
                                 QStringLiteral("Удалить"), this);
    m_removeAction->setShortcut(QKeySequence::Delete);
    connect(m_removeAction, &QAction::triggered, this, &MainWindow::removeNote);

    m_saveAction = new QAction(QIcon(QStringLiteral(":/icons/save.svg")),
                               QStringLiteral("Сохранить"), this);
    m_saveAction->setShortcut(QKeySequence::Save); // Ctrl+S
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::saveNow);

    m_settingsAction = new QAction(QIcon(QStringLiteral(":/icons/settings.svg")),
                                   QStringLiteral("Настройки"), this);
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::openSettings);
}

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&Файл"));
    fileMenu->addAction(m_addAction);
    fileMenu->addAction(m_saveAction);
    fileMenu->addSeparator();

    QMenu *exportMenu = fileMenu->addMenu(QIcon(QStringLiteral(":/icons/export.svg")),
                                          QStringLiteral("Экспорт"));
    exportMenu->addAction(QStringLiteral("Экспорт в JSON..."), this, &MainWindow::exportToJson);
    exportMenu->addAction(QStringLiteral("Экспорт в XML..."), this, &MainWindow::exportToXml);
    exportMenu->addAction(QStringLiteral("Экспорт в CSV..."), this, &MainWindow::exportToCsv);
    exportMenu->addAction(QStringLiteral("Экспорт в PDF..."), this, &MainWindow::exportToPdf);

    fileMenu->addAction(QIcon(QStringLiteral(":/icons/import.svg")),
                        QStringLiteral("Импорт из JSON..."), this, &MainWindow::importFromJson);
    m_importFileAction =
        fileMenu->addAction(QStringLiteral("Импорт из текстового файла (фон)..."), this,
                            &MainWindow::importFromFile);
    fileMenu->addSeparator();
    auto *quitAction = new QAction(QStringLiteral("Выход"), this);
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, [this]() { close(); });
    fileMenu->addAction(quitAction);

    QMenu *editMenu = menuBar()->addMenu(QStringLiteral("&Правка"));
    editMenu->addAction(m_addAction);
    editMenu->addAction(m_editAction);
    editMenu->addAction(m_removeAction);
    editMenu->addSeparator();
    editMenu->addAction(QStringLiteral("Очистить все заметки"), this,
                        &MainWindow::clearAllNotes);

    QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("&Вид"));
    viewMenu->addAction(QStringLiteral("Таблица заметок (SQLite)"), this,
                        &MainWindow::showDatabaseView);
    viewMenu->addAction(QStringLiteral("Файловый менеджер"), this,
                        &MainWindow::showFileBrowser);
    viewMenu->addSeparator();
    viewMenu->addAction(m_settingsAction);

    QMenu *netMenu = menuBar()->addMenu(QStringLiteral("&Сеть"));
    netMenu->addAction(QStringLiteral("Обнаружить пиры (UDP)"), this,
                       &MainWindow::discoverPeers);
    netMenu->addAction(QStringLiteral("Отправить заметки (UDP)"), this,
                       &MainWindow::broadcastNotes);
    netMenu->addSeparator();
    netMenu->addAction(QStringLiteral("Цитата дня (HTTP)"), this, &MainWindow::fetchQuote);

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Справка"));
    helpMenu->addAction(QStringLiteral("О программе"), this, &MainWindow::showAbout);
}

void MainWindow::setupToolBar()
{
    QToolBar *toolbar = addToolBar(QStringLiteral("Основные действия"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->addAction(m_addAction);
    toolbar->addAction(m_editAction);
    toolbar->addAction(m_removeAction);
    toolbar->addSeparator();
    toolbar->addAction(m_saveAction);
    toolbar->addAction(m_settingsAction);
}

void MainWindow::setupCentralWidget()
{
    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(6);

    // Панель поиска и фильтра по тегу.
    auto *searchRow = new QHBoxLayout;
    m_searchEdit = new QLineEdit(central);
    m_searchEdit->setPlaceholderText(
        QStringLiteral("Поиск по заголовку и тексту...  (Ctrl+F)"));
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);

    m_tagFilter = new QComboBox(central);
    m_tagFilter->addItem(QStringLiteral("Все теги"), QString());
    connect(m_tagFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this]() { onTagFilterChanged(m_tagFilter->currentData().toString()); });

    searchRow->addWidget(new QLabel(QStringLiteral("Поиск:"), central));
    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(new QLabel(QStringLiteral("Тег:"), central));
    searchRow->addWidget(m_tagFilter);
    rootLayout->addLayout(searchRow);

    // Горячая клавиша Ctrl+F — фокус на поиск.
    auto *findShortcut = new QShortcut(QKeySequence::Find, this);
    connect(findShortcut, &QShortcut::activated, this, [this]() {
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
    });

    // Сплиттер: список заметок слева, диаграмма тегов справа.
    auto *splitter = new QSplitter(Qt::Horizontal, central);

    m_notesView = new QListView(splitter);
    m_notesView->setModel(m_proxy);
    m_notesView->setItemDelegate(new NoteDelegate(m_notesView));
    m_notesView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_notesView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_notesView->setAlternatingRowColors(true);
    connect(m_notesView, &QListView::doubleClicked, this, &MainWindow::editNote);

    m_chartWidget = new TagChartWidget(splitter);
    splitter->addWidget(m_notesView);
    splitter->addWidget(m_chartWidget);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    rootLayout->addWidget(splitter, 1);

    setCentralWidget(central);

    // Плавающая метка-уведомление (анимируется QPropertyAnimation).
    m_notificationLabel = new QLabel(central);
    m_notificationLabel->setObjectName(QStringLiteral("notificationLabel"));
    m_notificationLabel->setAlignment(Qt::AlignCenter);
    m_notificationLabel->setStyleSheet(QStringLiteral(
        "QLabel#notificationLabel { background-color: rgba(40, 40, 40, 225);"
        " color: white; padding: 8px 16px; border-radius: 6px; }"));
    m_notificationLabel->setVisible(false);
}

void MainWindow::setupStatusBar()
{
    m_countLabel = new QLabel(QStringLiteral("Заметок: 0"), this);
    m_autosaveLabel = new QLabel(this);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setFixedWidth(160);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);

    m_spinner = new SpinnerWidget(this);

    statusBar()->addPermanentWidget(m_spinner);
    statusBar()->addPermanentWidget(m_progressBar);
    statusBar()->addPermanentWidget(m_autosaveLabel);
    statusBar()->addPermanentWidget(m_countLabel);
}

void MainWindow::setupBackgroundThread()
{
    m_importThread = new QThread; // без родителя — управляем жизненным циклом вручную
    m_importWorker = new ImportWorker;
    m_importWorker->moveToThread(m_importThread);

    // Соединение между потоками автоматически становится QueuedConnection.
    connect(this, &MainWindow::importFileRequested, m_importWorker, &ImportWorker::run);
    connect(m_importWorker, &ImportWorker::progressChanged, this,
            &MainWindow::onImportProgress);
    connect(m_importWorker, &ImportWorker::finished, this, &MainWindow::onImportFinished);
    connect(m_importWorker, &ImportWorker::errorOccurred, this, &MainWindow::onImportError);

    m_importThread->start();
}

void MainWindow::setupNetwork()
{
    m_quoteClient = new QuoteClient(this);
    connect(m_quoteClient, &QuoteClient::quoteReceived, this, &MainWindow::onQuoteReceived);
    connect(m_quoteClient, &QuoteClient::errorOccurred, this, &MainWindow::onQuoteError);

    m_noteSync = new NoteSync(this);
    QString error;
    if (!m_noteSync->startListening(kSyncPort, &error))
        qWarning() << "UDP-синхронизация недоступна:" << error;
    connect(m_noteSync, &NoteSync::peerDiscovered, this, &MainWindow::onPeerDiscovered);
    connect(m_noteSync, &NoteSync::notesReceived, this, &MainWindow::onNotesReceived);
}

// ────────────────────────────────────────────────────────────────
// CRUD и основные действия
// ────────────────────────────────────────────────────────────────

void MainWindow::addNote()
{
    NoteDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_manager->addNote(dialog.note());
        showNotification(QStringLiteral("Заметка добавлена"));
    }
}

void MainWindow::editNote()
{
    const int row = selectedRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("Редактирование"),
                                 QStringLiteral("Сначала выберите заметку."));
        return;
    }
    NoteDialog dialog(this);
    dialog.setNote(m_manager->model()->noteAt(row));
    if (dialog.exec() == QDialog::Accepted)
        m_manager->updateNoteAt(row, dialog.note());
}

void MainWindow::removeNote()
{
    const int row = selectedRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("Удаление"),
                                 QStringLiteral("Сначала выберите заметку."));
        return;
    }
    const Note note = m_manager->model()->noteAt(row);
    if (QMessageBox::question(this, QStringLiteral("Удаление"),
                              QStringLiteral("Удалить заметку «%1»?").arg(note.title()),
                              QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
        m_manager->removeNoteAt(row);
}

void MainWindow::clearAllNotes()
{
    if (m_manager->noteCount() == 0)
        return;
    if (QMessageBox::question(this, QStringLiteral("Очистка"),
                              QStringLiteral("Удалить все заметки? Действие необратимо."),
                              QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
        m_manager->clearNotes();
}

void MainWindow::saveNow()
{
    m_manager->save();
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        applySettings();
        showNotification(QStringLiteral("Настройки применены"));
    }
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this, QStringLiteral("О программе"),
        QStringLiteral(
            "<h3>NoteKeeper — Менеджер заметок</h3>"
            "<p>Сквозной проект по курсу «Основы кроссплатформенного программирования».</p>"
            "<p>Версия 1.0.0 · Qt %1</p>"
            "<p>Технологии: QObject/сигналы-слоты, Model-View, QPainter, "
            "QPropertyAnimation, QThread, SQLite, UDP, HTTP+JSON, JSON/XML, QSS.</p>")
            .arg(QString::fromLatin1(qVersion())));
}

// ────────────────────────────────────────────────────────────────
// Поиск, фильтрация, обновление интерфейса
// ────────────────────────────────────────────────────────────────

void MainWindow::onSearchTextChanged(const QString &text)
{
    m_proxy->setFilterText(text);
}

void MainWindow::onTagFilterChanged(const QString &tag)
{
    m_proxy->setFilterTag(tag);
}

int MainWindow::selectedRow() const
{
    const QModelIndex proxyIndex = m_notesView->currentIndex();
    if (!proxyIndex.isValid())
        return -1;
    return m_proxy->mapToSource(proxyIndex).row();
}

void MainWindow::updateTagFilterItems()
{
    const QString current = m_tagFilter->currentData().toString();

    QStringList tags;
    const QList<Note> &notes = m_manager->model()->notes();
    for (const Note &note : notes) {
        for (const QString &tag : note.tags()) {
            const QString key = tag.trimmed();
            if (!key.isEmpty() && !tags.contains(key, Qt::CaseInsensitive))
                tags << key;
        }
    }
    tags.sort(Qt::CaseInsensitive);

    m_tagFilter->blockSignals(true);
    m_tagFilter->clear();
    m_tagFilter->addItem(QStringLiteral("Все теги"), QString());
    for (const QString &tag : tags)
        m_tagFilter->addItem(tag, tag);

    const int idx = m_tagFilter->findData(current);
    m_tagFilter->setCurrentIndex(idx >= 0 ? idx : 0);
    m_tagFilter->blockSignals(false);
}

void MainWindow::refreshUiFromData()
{
    m_countLabel->setText(QStringLiteral("Заметок: %1").arg(m_manager->noteCount()));
    m_chartWidget->setNotes(m_manager->model()->notes());
    updateTagFilterItems();
}

// ────────────────────────────────────────────────────────────────
// Экспорт / импорт
// ────────────────────────────────────────────────────────────────

void MainWindow::exportToJson()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт в JSON"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    QString error;
    if (m_manager->exportJson(path, &error)) {
        showNotification(QStringLiteral("Экспорт JSON завершён"));
        qInfo() << "Экспорт JSON:" << path;
    } else {
        QMessageBox::warning(this, QStringLiteral("Экспорт"), error);
        qWarning() << "Экспорт JSON не удался:" << error;
    }
}

void MainWindow::exportToXml()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт в XML"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("XML (*.xml)"));
    if (path.isEmpty())
        return;
    QString error;
    if (m_manager->exportXml(path, &error)) {
        showNotification(QStringLiteral("Экспорт XML завершён"));
        qInfo() << "Экспорт XML:" << path;
    } else {
        QMessageBox::warning(this, QStringLiteral("Экспорт"), error);
    }
}

void MainWindow::exportToCsv()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт в CSV"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    QString error;
    if (m_manager->exportCsv(path, &error)) {
        showNotification(QStringLiteral("Экспорт CSV завершён"));
        qInfo() << "Экспорт CSV:" << path;
    } else {
        QMessageBox::warning(this, QStringLiteral("Экспорт"), error);
    }
}

void MainWindow::exportToPdf()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт в PDF"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("PDF (*.pdf)"));
    if (path.isEmpty())
        return;
    QString error;
    if (m_manager->exportPdf(path, &error)) {
        showNotification(QStringLiteral("Экспорт PDF завершён"));
        qInfo() << "Экспорт PDF:" << path;
    } else {
        QMessageBox::warning(this, QStringLiteral("Экспорт"), error);
    }
}

void MainWindow::importFromJson()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Импорт из JSON"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    QString error;
    const int before = m_manager->noteCount();
    if (m_manager->importJson(path, &error)) {
        showNotification(
            QStringLiteral("Импортировано заметок: %1").arg(m_manager->noteCount() - before));
        qInfo() << "Импорт JSON:" << path;
    } else {
        QMessageBox::warning(this, QStringLiteral("Импорт"), error);
        qWarning() << "Импорт JSON не удался:" << error;
    }
}

void MainWindow::importFromFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Импорт из текстового файла"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        QStringLiteral("Текстовые файлы (*.txt);;Все файлы (*)"));
    if (path.isEmpty())
        return;

    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
    m_spinner->start();
    m_importFileAction->setEnabled(false);
    emit importFileRequested(path);
    qInfo() << "Начат фоновый импорт:" << path;
}

void MainWindow::onImportProgress(int percent)
{
    m_progressBar->setValue(percent);
}

void MainWindow::onImportFinished(const QList<Note> &notes)
{
    for (const Note &note : notes)
        m_manager->addNote(note);

    m_progressBar->setVisible(false);
    m_spinner->stop();
    m_importFileAction->setEnabled(true);
    showNotification(QStringLiteral("Импортировано заметок: %1").arg(notes.size()));
    qInfo() << "Фоновый импорт завершён, заметок:" << notes.size();
}

void MainWindow::onImportError(const QString &message)
{
    m_progressBar->setVisible(false);
    m_spinner->stop();
    m_importFileAction->setEnabled(true);
    QMessageBox::warning(this, QStringLiteral("Импорт"), message);
    qWarning() << "Ошибка импорта:" << message;
}

// ────────────────────────────────────────────────────────────────
// Сеть (HTTP + UDP)
// ────────────────────────────────────────────────────────────────

void MainWindow::fetchQuote()
{
    statusBar()->showMessage(QStringLiteral("Запрос цитаты..."));
    m_quoteClient->fetchQuote();
}

void MainWindow::onQuoteReceived(const QString &content, const QString &author)
{
    qInfo() << "Получена цитата от API:" << author;
    const QString title =
        author.isEmpty() ? QStringLiteral("Цитата дня")
                         : QStringLiteral("Цитата — %1").arg(author);

    if (QMessageBox::question(
            this, QStringLiteral("Цитата дня"),
            content + QStringLiteral("\n\nДобавить как заметку?"),
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        Note note;
        note.setTitle(title);
        note.setText(content);
        note.setTags(QStringList{QStringLiteral("цитата")});
        m_manager->addNote(note);
    }
}

void MainWindow::onQuoteError(const QString &message)
{
    statusBar()->showMessage(QStringLiteral("Ошибка HTTP: %1").arg(message), 6000);
    qWarning() << "Ошибка HTTP:" << message;
}

void MainWindow::discoverPeers()
{
    m_noteSync->broadcastPresence();
    statusBar()->showMessage(QStringLiteral("Рассылка «я здесь» отправлена"));
    qInfo("UDP: отправлено широковещательное обнаружение");
}

void MainWindow::broadcastNotes()
{
    m_noteSync->broadcastNotes(m_manager->model()->notes());
    statusBar()->showMessage(QStringLiteral("Заметки отправлены в сеть (UDP broadcast)"));
    qInfo("UDP: заметки отправлены широковещательно");
}

void MainWindow::onPeerDiscovered(const QHostAddress &address)
{
    statusBar()->showMessage(QStringLiteral("Найден пир: %1").arg(address.toString()), 5000);
    qInfo() << "UDP: обнаружен пир" << address.toString();
}

void MainWindow::onNotesReceived(const QList<Note> &notes)
{
    if (QMessageBox::question(
            this, QStringLiteral("Синхронизация"),
            QStringLiteral("Получено заметок по сети: %1. Добавить?").arg(notes.size()),
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        for (const Note &note : notes)
            m_manager->addNote(note);
    }
    qInfo() << "UDP: получено заметок:" << notes.size();
}

// ────────────────────────────────────────────────────────────────
// Служебные
// ────────────────────────────────────────────────────────────────

void MainWindow::onManagerStatus(const QString &message)
{
    statusBar()->showMessage(message, 4000);
    qInfo() << message;
}

void MainWindow::onManagerError(const QString &message)
{
    statusBar()->showMessage(QStringLiteral("Ошибка: %1").arg(message), 8000);
    qCritical() << "Ошибка:" << message;
}

void MainWindow::applySettings()
{
    QSettings settings;
    const QString theme =
        settings.value(QStringLiteral("ui/theme"), QStringLiteral("light")).toString();
    const int interval = settings.value(QStringLiteral("autosave/interval"), 60).toInt();
    const bool enabled = settings.value(QStringLiteral("autosave/enabled"), true).toBool();

    applyTheme(theme);
    m_manager->setAutosaveInterval(interval);
    m_manager->setAutosaveEnabled(enabled);
    updateAutosaveLabel();
}

void MainWindow::applyTheme(const QString &themeKey)
{
    QString qss;
    QString resourcePath;
    if (themeKey == QLatin1String("dark"))
        resourcePath = QStringLiteral(":/styles/style-dark.qss");
    else if (themeKey == QLatin1String("light"))
        resourcePath = QStringLiteral(":/styles/style.qss");

    if (!resourcePath.isEmpty()) {
        QFile file(resourcePath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qss = QString::fromUtf8(file.readAll());
            file.close();
        }
    }
    // Для "system" qss остаётся пустым — используется нативная тема.
    qApp->setStyleSheet(qss);
}

void MainWindow::updateAutosaveLabel()
{
    const QString text =
        m_manager->autosaveEnabled()
            ? QStringLiteral("Автосохранение: вкл (%1 с)").arg(m_manager->autosaveInterval())
            : QStringLiteral("Автосохранение: выкл");
    m_autosaveLabel->setText(text);
}

void MainWindow::showNotification(const QString &text)
{
    if (!m_notificationLabel)
        return;

    QWidget *central = centralWidget();
    m_notificationLabel->setText(text);
    m_notificationLabel->adjustSize();
    m_notificationLabel->move(central->width() - m_notificationLabel->width() - 24, 24);

    auto *effect =
        qobject_cast<QGraphicsOpacityEffect *>(m_notificationLabel->graphicsEffect());
    if (!effect) {
        effect = new QGraphicsOpacityEffect(m_notificationLabel);
        m_notificationLabel->setGraphicsEffect(effect);
    }
    m_notificationLabel->show();
    m_notificationLabel->raise();

    // Плавное появление.
    auto *fadeIn = new QPropertyAnimation(effect, "opacity", this);
    fadeIn->setDuration(300);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);

    // Плавное исчезновение через заданное время.
    QTimer::singleShot(2500, this, [this]() {
        auto *eff =
            qobject_cast<QGraphicsOpacityEffect *>(m_notificationLabel->graphicsEffect());
        if (!eff)
            return;
        auto *fadeOut = new QPropertyAnimation(eff, "opacity", this);
        fadeOut->setDuration(500);
        fadeOut->setStartValue(1.0);
        fadeOut->setEndValue(0.0);
        connect(fadeOut, &QPropertyAnimation::finished, m_notificationLabel, &QWidget::hide);
        fadeOut->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

void MainWindow::showDatabaseView()
{
    // Записываем текущие данные, чтобы таблица отображала актуальное состояние.
    m_manager->save();

    QSqlDatabase db = m_manager->database();
    if (!db.isOpen()) {
        QMessageBox::warning(this, QStringLiteral("База данных"),
                             QStringLiteral("База данных не открыта."));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Таблица заметок (SQLite · QSqlTableModel)"));
    dialog.resize(720, 480);

    auto *search = new QLineEdit(&dialog);
    search->setPlaceholderText(QStringLiteral("Фильтр по заголовку (SQL LIKE)..."));

    auto *view = new QTableView(&dialog);
    auto *model = new QSqlTableModel(&dialog, db);
    model->setTable(QStringLiteral("notes"));
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    model->select();
    model->setHeaderData(0, Qt::Horizontal, QStringLiteral("ID"));
    model->setHeaderData(1, Qt::Horizontal, QStringLiteral("Заголовок"));
    model->setHeaderData(2, Qt::Horizontal, QStringLiteral("Текст"));
    model->setHeaderData(3, Qt::Horizontal, QStringLiteral("Теги"));
    model->setHeaderData(4, Qt::Horizontal, QStringLiteral("Создано"));
    model->setHeaderData(5, Qt::Horizontal, QStringLiteral("Изменено"));
    view->setModel(model);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->horizontalHeader()->setStretchLastSection(true);

    connect(search, &QLineEdit::textChanged, &dialog, [model](const QString &text) {
        if (text.isEmpty())
            model->setFilter(QString());
        else {
            QString escaped = text;
            escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
            model->setFilter(
                QStringLiteral("title LIKE '%%1%'").arg(escaped));
        }
    });

    auto *refresh = new QPushButton(QStringLiteral("Обновить"), &dialog);
    connect(refresh, &QPushButton::clicked, &dialog, [model]() { model->select(); });

    auto *closeBtn = new QPushButton(QStringLiteral("Закрыть"), &dialog);
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(refresh);
    buttons->addStretch();
    buttons->addWidget(closeBtn);

    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(search);
    layout->addWidget(view, 1);
    layout->addLayout(buttons);

    dialog.exec();
}

void MainWindow::showFileBrowser()
{
    FileBrowserDialog dialog(this);
    dialog.exec();
}
