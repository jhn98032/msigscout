#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

#include "settingsstore.h"


namespace Ui {
class SettingsDialog;
}

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(SettingsStore *store, QWidget *parent = nullptr);
    ~SettingsDialog();

    void save();
public:
    void fillInUi();


private:
    QVariant _widgetToEntry(QWidget *widget, SettingsStore::EntryType type);
        void _entryToWidget(SettingsStore::EntryType type, QVariant data, QWidget *widget);
public slots:
    void onRestoreDefaults();
    void onCurrentSectionChanged(int currentRow);

private:
    Ui::SettingsDialog *m_ui;
    SettingsStore *m_store;
    QHash<const SettingsStore::Entry*,QWidget *> m_editWidgetMapping;
    QHash<const SettingsStore::Entry*, QVariant> m_currentValue;
};

#endif // SETTINGSDIALOG_H
