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

#ifndef FILE__MAINWINDOW_H
#define FILE__MAINWINDOW_H


#include <QSettings>
#include <QMainWindow>
#include <QApplication>
#include <QAbstractTableModel>
#include <QVector>
#include <deque>
#include <algorithm>
#include <QTreeWidgetItem>
#include <QFileInfo>
#include <QMap>

#include "ui_mainwindow.h"


#include "decoder.h"
#include "session.h"
#include "device.h"
#include "sessionframe.h"
#include "sigrok.h"
#include "circularbuffer.h"
#include "util.h"
#include "eventtablemodel.h"


class MainWindow : public QMainWindow
{
  Q_OBJECT
public:
    MainWindow(QWidget *parent);
    virtual ~MainWindow();

    void addSession(QString name);

    SessionFrame *getActiveSessionFrame();

    void loadFile(QString filename);


private:
    void createUi();
    void setupConnections();

    void showStatistics();
    Session *getActiveSession();

     void updateRecentFileActions();


    void loadConfig();
    void saveConfig();
private slots:
    void openRecentFile();
public slots:
    void onQuit();
    void onAbout();
    void onLoad();
    void onSave();
    void onSaveAs();
    void onNewDecodeData();
    void onNewData();
    void onUpdateDecodeEventList();
    void onEncoderTriggered();

    void onStop();
    void onStart();
    void onDeviceStateChanged();
    void onCaptureSettings();
    void onDecodersSettings();
    void onCursorChanged(int channelIdx, int64_t sampleIdx);
    void onCycleHovering(int channelIdx, int64_t firstSampleIdx, int64_t secondSampleIdx, int64_t lastSampleIdx);
    void onMarkerMoved();

    void onTriggerSettings();
    void onProgramSettings();

    void onEnableCursor(bool checked);
    void onMarker1Enable(Qt::CheckState state);
    void onMarker2Enable(Qt::CheckState state);

    void onAddSession();

    void onDecoderCurrentChanged(const QModelIndex &current, const QModelIndex &previous);

    void onSessionTabCloseRequest(int index);
    void onCurrentSessionChanged(int index);

    void onDecoderFilterChanged(const QString &text);

    void onZoomFit();
    void onZoomFollow();
    void onAutofitAllChannels();

public:
    //Device m_device;
    Sigrok m_sr;
    SrDevice * m_dev;
    //QMap<int, DigitalChannel *> m_channelInfo;
    QVector<Decoder *> m_decoders;
    QTimer m_newDecodeEventTimer;
    EventTableModel* m_model;
    QVector<QAction *> m_recentFileActions;

private:
    Ui_MainWindow m_ui;

};

#endif //FILE__MAINWINDOW_H

