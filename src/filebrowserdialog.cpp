#include "filebrowserdialog.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTreeView>
#include <QVBoxLayout>

namespace {
constexpr int kNameColumn = 0;
} // namespace

FileBrowserDialog::FileBrowserDialog(QWidget *parent)
    : QDialog(parent)
    , m_model(new QFileSystemModel(this))
    , m_tree(new QTreeView(this))
    , m_infoLabel(new QLabel(this))
{
    setWindowTitle(QStringLiteral("Файловый менеджер (QFileSystemModel)"));
    resize(760, 500);

    // Модель файловой системы: дерево каталогов + файлы.
    m_model->setRootPath(QDir::rootPath());
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);

    m_tree->setModel(m_model);
    // Стартуем с домашнего каталога пользователя.
    m_tree->setRootIndex(m_model->index(
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation)));
    m_tree->setColumnWidth(kNameColumn, 320);
    m_tree->setAnimated(true);
    m_tree->setSortingEnabled(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->header()->setStretchLastSection(true);

    connect(m_tree, &QTreeView::clicked, this, &FileBrowserDialog::onCurrentChanged);
    connect(m_tree, &QTreeView::customContextMenuRequested, this,
            &FileBrowserDialog::showContextMenu);

    m_infoLabel->setWordWrap(true);
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_infoLabel->setText(QStringLiteral("Выберите файл или каталог"));

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_tree, 1);
    layout->addWidget(m_infoLabel);

    onCurrentChanged(m_tree->currentIndex());
}

QString FileBrowserDialog::selectedPath() const
{
    const QModelIndex index = m_tree->currentIndex();
    return index.isValid() ? m_model->filePath(index) : QString();
}

void FileBrowserDialog::onCurrentChanged(const QModelIndex &index)
{
    if (index.isValid())
        updateInfoLabel(m_model->filePath(index));
}

void FileBrowserDialog::updateInfoLabel(const QString &path)
{
    if (path.isEmpty()) {
        m_infoLabel->setText(QStringLiteral("Выберите файл или каталог"));
        return;
    }

    const QFileInfo info(path);
    const bool isDir = info.isDir();

    QString text;
    text += QStringLiteral("<b>%1</b><br>").arg(info.fileName());
    text += QStringLiteral("Путь: %1<br>").arg(info.absoluteFilePath());
    text += QStringLiteral("Тип: %1<br>")
                .arg(isDir ? QStringLiteral("каталог") : QStringLiteral("файл"));

    if (!isDir)
        text += QStringLiteral("Размер: %1 байт<br>").arg(info.size());

    text += QStringLiteral("Изменён: %1<br>")
                .arg(info.lastModified().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")));

    // Права доступа (QFileInfo).
    QString perms;
    perms += info.isReadable() ? QLatin1Char('r') : QLatin1Char('-');
    perms += info.isWritable() ? QLatin1Char('w') : QLatin1Char('-');
    perms += info.isExecutable() ? QLatin1Char('x') : QLatin1Char('-');
    text += QStringLiteral("Права: %1").arg(perms);

    m_infoLabel->setText(text);
}

void FileBrowserDialog::showContextMenu(const QPoint &pos)
{
    const QModelIndex index = m_tree->indexAt(pos);
    if (!index.isValid()) {
        m_tree->setCurrentIndex(index);
        return;
    }
    m_tree->setCurrentIndex(index);

    QMenu menu(this);
    QAction *copyAction = menu.addAction(QStringLiteral("Копировать..."));
    QAction *renameAction = menu.addAction(QStringLiteral("Переименовать..."));
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(QStringLiteral("Удалить"));

    QAction *chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
    if (chosen == copyAction)
        copySelected();
    else if (chosen == renameAction)
        renameSelected();
    else if (chosen == deleteAction)
        deleteSelected();
}

void FileBrowserDialog::copySelected()
{
    const QString source = selectedPath();
    if (source.isEmpty())
        return;

    const QString destination = QFileDialog::getSaveFileName(
        this, QStringLiteral("Куда скопировать"),
        QFileInfo(source).absolutePath() + QLatin1Char('/') + QFileInfo(source).fileName());
    if (destination.isEmpty())
        return;

    if (QFile::copy(source, destination))
        QMessageBox::information(this, QStringLiteral("Копирование"),
                                 QStringLiteral("Файл скопирован."));
    else
        QMessageBox::warning(this, QStringLiteral("Копирование"),
                             QStringLiteral("Не удалось скопировать файл."));
}

void FileBrowserDialog::renameSelected()
{
    const QString source = selectedPath();
    if (source.isEmpty())
        return;

    const QFileInfo info(source);
    bool ok = false;
    const QString newName = QInputDialog::getText(
        this, QStringLiteral("Переименование"), QStringLiteral("Новое имя:"),
        QLineEdit::Normal, info.fileName(), &ok);
    if (!ok || newName.trimmed().isEmpty() || newName == info.fileName())
        return;

    const QString destination = info.absolutePath() + QLatin1Char('/') + newName.trimmed();
    const bool renamed = info.isDir() ? QDir().rename(source, destination)
                                      : QFile::rename(source, destination);
    if (renamed)
        QMessageBox::information(this, QStringLiteral("Переименование"),
                                 QStringLiteral("Объект переименован."));
    else
        QMessageBox::warning(this, QStringLiteral("Переименование"),
                             QStringLiteral("Не удалось переименовать объект."));
}

void FileBrowserDialog::deleteSelected()
{
    const QString source = selectedPath();
    if (source.isEmpty())
        return;

    const QFileInfo info(source);
    if (QMessageBox::question(
            this, QStringLiteral("Удаление"),
            QStringLiteral("Удалить «%1»?").arg(info.fileName()),
            QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    const bool removed = info.isDir() ? QDir(source).removeRecursively()
                                      : QFile::remove(source);
    if (removed)
        QMessageBox::information(this, QStringLiteral("Удаление"),
                                 QStringLiteral("Объект удалён."));
    else
        QMessageBox::warning(this, QStringLiteral("Удаление"),
                             QStringLiteral("Не удалось удалить объект."));
}
