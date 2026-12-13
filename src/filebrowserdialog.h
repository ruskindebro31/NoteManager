#ifndef FILEBROWSERDIALOG_H
#define FILEBROWSERDIALOG_H

#include <QDialog>

class QFileSystemModel;
class QTreeView;
class QLabel;
class QModelIndex;

/**
 * @brief Файловый менеджер на основе QFileSystemModel + QTreeView.
 *
 * Отображает дерево каталогов и файлов, показывает метаинформацию выбранного
 * элемента (QFileInfo: размер, дата изменения, права доступа) и предоставляет
 * контекстное меню с операциями копирования, удаления и переименования.
 */
class FileBrowserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FileBrowserDialog(QWidget *parent = nullptr);

private slots:
    void onCurrentChanged(const QModelIndex &index);
    void showContextMenu(const QPoint &pos);
    void copySelected();
    void renameSelected();
    void deleteSelected();

private:
    QString selectedPath() const;
    void updateInfoLabel(const QString &path);

    QFileSystemModel *m_model = nullptr;
    QTreeView *m_tree = nullptr;
    QLabel *m_infoLabel = nullptr;
};

#endif // FILEBROWSERDIALOG_H
