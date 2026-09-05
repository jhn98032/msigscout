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

#ifndef TRIGGERCONFIGDIALOG_H
#define TRIGGERCONFIGDIALOG_H

#include <QDialog>
#include <QGridLayout>

#include "decoder.h"

#include "sigrok.h"



namespace Ui {
class TriggerDialog;
}

class TriggerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TriggerDialog(SrDevice *device, QVector<Decoder*> *decoders, Session *session, QWidget *parent = nullptr);
    ~TriggerDialog();

    bool isTriggerMode();
    void save();

private:
    void fillInUi();
    void _onStreamMode(bool streamMode);

public slots:
    void onStreamModeEnable(bool checked);
    void onTriggerModeEnable(bool checked);
    void onChannelSelectionChanged(int idx);


private:
    Ui::TriggerDialog *m_ui;
    QVector<Decoder *> *m_decoders;
    Session *m_session;
    SrDevice *m_device;

    QGridLayout *m_groupBoxLayout;

};

#endif // TRIGGERCONFIGDIALOG_H
