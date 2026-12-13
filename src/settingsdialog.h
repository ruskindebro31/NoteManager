#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

class QComboBox;
class QLineEdit;
class QCheckBox;
class NumericFilter;

/**
 * @brief Окно настроек приложения.
 *
 * Демонстрирует адаптивный интерфейс на QFormLayout: размерные политики
 * (sizePolicy), растяжение (addStretch), отступы (setContentsMargins).
 * Настройки (тема, автосохранение) сохраняются через QSettings и
 * восстанавливаются при следующем запуске.
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

    QString themeKey() const;          ///< "light" | "dark" | "system"
    int autosaveInterval() const;      ///< интервал автосохранения в секундах
    bool autosaveEnabled() const;

protected:
    void accept() override;

private:
    void loadSettings();
    void saveSettings();

    QComboBox *m_themeCombo = nullptr;
    QLineEdit *m_intervalEdit = nullptr;
    QCheckBox *m_autosaveCheck = nullptr;
    NumericFilter *m_numericFilter = nullptr;
};

#endif // SETTINGSDIALOG_H
