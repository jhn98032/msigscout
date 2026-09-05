/*
 * msigscout - 
 * Copyright (C) 2026 Johan Henriksson johan[a]dexar.se
 *
 * msigscout is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * msigscout is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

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
