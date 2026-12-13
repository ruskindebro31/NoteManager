#include "settingsdialog.h"

#include "numericfilter.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QIntValidator>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

namespace {
constexpr int kMinInterval = 5;
constexpr int kMaxInterval = 3600;
} // namespace

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , m_themeCombo(new QComboBox(this))
    , m_intervalEdit(new QLineEdit(this))
    , m_autosaveCheck(new QCheckBox(QStringLiteral("Автосохранение включено"), this))
    , m_numericFilter(new NumericFilter(this))
{
    setWindowTitle(QStringLiteral("Настройки"));
    setModal(true);

    m_themeCombo->addItem(QStringLiteral("Светлая"), QStringLiteral("light"));
    m_themeCombo->addItem(QStringLiteral("Тёмная"), QStringLiteral("dark"));
    m_themeCombo->addItem(QStringLiteral("Системная"), QStringLiteral("system"));

    // Числовое поле: валидатор диапазона + фильтр событий (только цифры).
    m_intervalEdit->setValidator(new QIntValidator(kMinInterval, kMaxInterval, this));
    m_intervalEdit->installEventFilter(m_numericFilter);
    m_intervalEdit->setPlaceholderText(QStringLiteral("5–3600"));
    m_intervalEdit->setText(QStringLiteral("60"));

    auto *form = new QFormLayout;
    form->setContentsMargins(16, 16, 16, 16);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->addRow(QStringLiteral("Тема оформления:"), m_themeCombo);
    form->addRow(QStringLiteral("Интервал автосохранения (с):"), m_intervalEdit);
    form->addRow(QString(), m_autosaveCheck);

    auto *buttons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Применить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    // addStretch() заставляет форму прижиматься к верху при растяжении окна.
    layout->addStretch(1);
    layout->addWidget(buttons);

    loadSettings();
}

void SettingsDialog::loadSettings()
{
    QSettings settings;
    const QString theme = settings.value(QStringLiteral("ui/theme"), QStringLiteral("light")).toString();
    const int interval = settings.value(QStringLiteral("autosave/interval"), 60).toInt();
    const bool enabled = settings.value(QStringLiteral("autosave/enabled"), true).toBool();

    const int idx = m_themeCombo->findData(theme);
    m_themeCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_intervalEdit->setText(QString::number(interval));
    m_autosaveCheck->setChecked(enabled);
}

void SettingsDialog::saveSettings()
{
    QSettings settings;
    settings.setValue(QStringLiteral("ui/theme"), themeKey());
    settings.setValue(QStringLiteral("autosave/interval"), autosaveInterval());
    settings.setValue(QStringLiteral("autosave/enabled"), autosaveEnabled());
}

QString SettingsDialog::themeKey() const
{
    return m_themeCombo->currentData().toString();
}

int SettingsDialog::autosaveInterval() const
{
    bool ok = false;
    const int value = m_intervalEdit->text().toInt(&ok);
    return ok ? qBound(kMinInterval, value, kMaxInterval) : 60;
}

bool SettingsDialog::autosaveEnabled() const
{
    return m_autosaveCheck->isChecked();
}

void SettingsDialog::accept()
{
    // Валидация числового поля перед сохранением.
    if (m_intervalEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверка ввода"),
                             QStringLiteral("Укажите интервал автосохранения."));
        m_intervalEdit->setFocus();
        return;
    }
    saveSettings();
    QDialog::accept();
}
