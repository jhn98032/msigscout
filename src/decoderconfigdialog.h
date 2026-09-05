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

#ifndef DECODERCONFIGDIALOG_H
#define DECODERCONFIGDIALOG_H

#include <QDialog>
#include <QComboBox>

#include "decoder.h"

namespace Ui {
class DecoderDialog;
}


class DecoderSettingsTab : public QWidget {
    Q_OBJECT

public:
    DecoderSettingsTab(Decoder* decoder, Session *session, QWidget *parent = nullptr);
    virtual ~DecoderSettingsTab();


    void save();

private:
    QString getKey(QWidget &widget);

    QVariant _widgetToEntry(QWidget *widget, SettingsStore::EntryType type);


private slots:
    void onSettingChangedChannel(int idx);


private:
    Decoder *m_decoder;
    Session *m_session;

    QHash<SettingsStore::Entry*,QWidget *> m_editWidgetMapping;
    QVector<QComboBox*>m_inChannelWidgets;

};


class DecoderDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DecoderDialog(QVector<Decoder*> *decoders, Session *session, QWidget *parent = nullptr);
    ~DecoderDialog();

    void save();


private:
    void setupUi();

private slots:
    void onAdd();
    void onRemove();

private:
    Ui::DecoderDialog *m_ui;
    QVector<Decoder *> *m_decoders;
    Session *m_session;
};

#endif // DECODERCONFIGDIALOG_H
