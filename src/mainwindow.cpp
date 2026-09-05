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

#include "mainwindow.h"
#include <assert.h>

#define ENABLE_DEBUGMSG

#include <QDateTime>
#include <QFileDialog>
#include <QPushButton>
#include <QToolButton>
#include <QMessageBox>
#include <QScrollBar>

#include <mtreefile/mqtreefile.h>


#include <cmath>

#include "decoder.h"
#include "log.h"

#include "util.h"
#include "qtutil.h"
#include "aboutdialog.h"
#include "sessionframe.h"
#include "deviceconfigdialog.h"
#include "decoderconfigdialog.h"
#include "triggerconfigdialog.h"
#include "settings.h"
#include "settingsdialog.h"
#include "version.h"



using namespace mtreefile;



//-------------------------------------------------------------------------
//
//
//
//-------------------------------------------------------------------------


MainWindow::MainWindow(QWidget *parent)
     : QMainWindow(parent)
    ,m_dev(nullptr)
{

    m_ui.setupUi(this);

    setWindowTitle(PROGRAM_NAME + QString::asprintf(" v%d.%d.%d", APP_MAJOR, APP_MINOR,APP_PATCH));

    loadConfig();

    m_model = new EventTableModel();

    createUi();




    addSession("test");


    //
    connect(&m_newDecodeEventTimer, &QTimer::timeout, this, &MainWindow::onUpdateDecodeEventList);


    updateRecentFileActions();


}

MainWindow::~MainWindow()
{
    for(QAction *recentFileActions : m_recentFileActions)
    {
        delete recentFileActions;
    }

    saveConfig();
    delete m_model;

}


void MainWindow::saveConfig()
{
    Settings &cfg = Settings::getSettings();
    QString configFilename = QDir::homePath() + "/"  CONFIG_DIR  "/" CONFIG_FILENAME;

    cfg.save(configFilename);
}

void MainWindow::loadConfig()
{
    Settings &cfg = Settings::getSettings();

    // Ensure that the config dir exist
    QDir d;
    d.mkdir(QDir::homePath() + "/" + CONFIG_DIR);

    // Load config file
    QString configFilename = QDir::homePath() + "/"  CONFIG_DIR  "/" CONFIG_FILENAME;
    cfg.load(configFilename);
    cfg.save(configFilename);

}

void MainWindow::addSession(QString name)
{
    SessionFrame *sessionFrame = new SessionFrame;
    SignalView *sigView = sessionFrame->m_ui->widget;
    Session *session = &sessionFrame->m_session;

    sessionFrame->setSession(&sessionFrame->m_session);
    int tabIdx = m_ui.tabWidget->addTab(sessionFrame, name);
    connect(sigView, &SignalView::onCycleHovering, this, &MainWindow::onCycleHovering );
    connect(sigView, &SignalView::onMarkerMoved, this, &MainWindow::onMarkerMoved);
    connect(sigView, &SignalView::onCursorChanged, this, &MainWindow::onCursorChanged);


    connect(session, &Session::dataChanged, this, &MainWindow::onNewData );

    m_ui.tabWidget->setCurrentIndex(tabIdx);

    m_model->setSession(session);

}

void MainWindow::onEncoderTriggered()
{
    assert(m_dev != nullptr);

    m_dev->forceTrigger();

}


void MainWindow::onNewData()
{
    //static int idx = 0;
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;
    //Session *session = &sessionFrame->m_session;





    //for(SrDevice::Channel *ch : m_dev->m_enabledChannels)
    {
        //DigitalChannel *diCh = m_channelInfo[ch->getChannelIndex()];



    }

    /*
    for(int i = 0;i  < 512;i++)
    {
        for(int channelIdx = 0;channelIdx < sessionFrame->m_session.getChannelCount();channelIdx++)
        {
            char v;
            if((((idx+(channelIdx*30))%100)) < 50)
                v = 1;
            else
                v = 0;
            if(sessionFrame->m_session.isDigitalChannel(channelIdx))
                sessionFrame->m_session.appendSample(channelIdx, v);
        }
        idx++;
    }
*/

    sigView->onNewData();

    showStatistics();
}




void MainWindow::createUi()
{
    Settings &cfg = Settings::getSettings();

    // Apply special style for read only QPlainTextEdit
    setStyleSheet("QPlainTextEdit[readOnly=\"true\"] {"
                  // "color: #808080;"
                  "background-color: #F0F0F0;"
                  "border: 1px solid #B0B0B0;"
                  "border-radius: 2px;}");




    // Setup the TreeWidget for showing decoder events
    QTreeView *decoderEventsWidget = m_ui.treeView_encoderEvents;
    decoderEventsWidget->setColumnWidth(0, 80);
    decoderEventsWidget->setColumnWidth(1, 70);
    decoderEventsWidget->setModel(m_model);
    decoderEventsWidget->setAlternatingRowColors(true);
    connect(decoderEventsWidget->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &MainWindow::onDecoderCurrentChanged);


    connect(m_ui.actionQuit, SIGNAL(triggered()), SLOT(onQuit()));
    connect(m_ui.actionAbout, SIGNAL(triggered()), SLOT(onAbout()));
    connect(m_ui.actionLoad, SIGNAL(triggered()), SLOT(onLoad()));
    connect(m_ui.actionSave, SIGNAL(triggered()), SLOT(onSave()));
    connect(m_ui.actionSaveAs, SIGNAL(triggered()), SLOT(onSaveAs()));

    connect(m_ui.actionProgSettings, &QAction::triggered, this, &MainWindow::onProgramSettings);


    connect(m_ui.actionStart, &QAction::triggered, this, &MainWindow::onStart);
    connect(m_ui.actionStop, &QAction::triggered, this, &MainWindow::onStop);
    connect(m_ui.actionZoom_toFit, &QAction::triggered, this, &MainWindow::onZoomFit);
    connect(m_ui.actionZoom_follow, &QAction::triggered, this, &MainWindow::onZoomFollow);
    connect(m_ui.actionAutofitAllChannels, &QAction::triggered, this, &MainWindow::onAutofitAllChannels);


    connect(m_ui.actionCaptureSettings, &QAction::triggered, this, &MainWindow::onCaptureSettings);
    connect(m_ui.actionDecoders, &QAction::triggered, this, &MainWindow::onDecodersSettings);
    connect(m_ui.actionTriggers, &QAction::triggered, this, &MainWindow::onTriggerSettings);

    connect(m_ui.checkBox_enableMarker1, &QCheckBox::stateChanged, this, &MainWindow::onMarker1Enable);
    connect(m_ui.checkBox_enableMarker2, &QCheckBox::stateChanged, this, &MainWindow::onMarker2Enable);

    m_ui.groupBox_cursor->setChecked(cfg.m_enableCursor);
    connect(m_ui.groupBox_cursor, &QGroupBox::clicked, this, &MainWindow::onEnableCursor);



    // Add buttons to QTabWidget
    QPushButton *btn = new QPushButton("+");
  //  btn->setFixedSize(24,m_ui.tabWidget->tabBar()->height()-3);
   // btn->setFlat(true);
    btn->setFixedWidth(32);
    btn->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred); // Use a fixed size policy
    connect(btn, &QPushButton::clicked, this, &MainWindow::onAddSession);



    // Set corner widget
    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->setContentsMargins(2,0,2,2);
    hlayout->addWidget(btn);
    QWidget *cornerWidget = new QWidget;
    cornerWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred); // Use a fixed size policy
    cornerWidget->setLayout(hlayout);
    m_ui.tabWidget->setCornerWidget(cornerWidget,Qt::TopLeftCorner);


    connect(m_ui.tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::onSessionTabCloseRequest);
    connect(m_ui.tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onCurrentSessionChanged);


    connect(m_ui.lineEdit_decoderFilter, &QLineEdit::textChanged, this, &MainWindow::onDecoderFilterChanged);




    m_ui.actionStop->setEnabled(false);


    // Setup splitter
    QList<int> slist;
    slist.append(500);
    slist.append(100);
    m_ui.splitter->setHandleWidth(4);
    m_ui.splitter->setSizes(slist);

    updateRecentFileActions();


}



void MainWindow::updateRecentFileActions()
{
    QMenu *recentFilesMenu = m_ui.menuRecent_files;
    Settings &cfg = Settings::getSettings();
    QStringList recentFilepathList = cfg.m_recentFileList;


    recentFilesMenu->clear();

    for(QAction *recentFileActions : m_recentFileActions)
    {
        delete recentFileActions;
    }
    m_recentFileActions.clear();

    // Add the items
    int numRecentFiles = std::min((int)recentFilepathList.size(), (int)cfg.m_maxRecentFiles);
    for (int i = 0; i < numRecentFiles; i++)
    {
        QString filename = recentFilepathList[i];
        QAction *action = new QAction(this);

        m_recentFileActions.append(action);

        // Display nicely as "&1 filename.cap"
        QString filenameShown = filename; // QFileInfo(filename).fileName();
        QString text = tr("&%1 %2").arg(i + 1).arg(filenameShown);

        connect(action, &QAction::triggered,
                this, &MainWindow::openRecentFile);
        action->setText(text);
        action->setData(filename); // Store full path in data
        action->setVisible(true);
        recentFilesMenu->addAction(action);
    }


    recentFilesMenu->setEnabled(numRecentFiles > 0);
}


void MainWindow::openRecentFile()
{
    if (auto *action = qobject_cast<QAction *>(sender()))
    {
        QString filePath = action->data().toString();
        loadFile(filePath);
    }
}
void MainWindow::onDecoderFilterChanged(const QString &text)
{
    Q_UNUSED(text);

    //QTreeView *decoderEventsWidget = m_ui.treeView_encoderEvents;
    QString filterText = m_ui.lineEdit_decoderFilter->text();
    filterText = filterText.trimmed();


    // Update the models filter
    m_model->setFilter(filterText);

    onUpdateDecodeEventList();
}


void MainWindow::onCurrentSessionChanged(int index)
{
    Q_UNUSED(index);
    onNewData();
    onMarkerMoved();
}



void MainWindow::onSessionTabCloseRequest(int index)
{
    if(m_ui.tabWidget->count() <= 1)
        return;
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->widget(index);
    m_ui.tabWidget->removeTab(index);

    delete sessionFrame;
}



void MainWindow::onDecoderCurrentChanged(const QModelIndex &current, const QModelIndex &previous)
{
    Q_UNUSED(previous);
    if (!current.isValid())
        return;

    //QTreeWidget *decoderEventsWidget = m_ui.treeWidget_encoderEvents;
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;
    //Session *session = &sessionFrame->m_session;

    // Get selected item
    {
        const ItemData* device = m_model->getEvent(current.row());

        MTime startT = device->start;
        MTime endT = device->end;

        // Zoom
        MTime extra = MTime(endT-startT).divideBy(3);
        sigView->zoom(startT-extra, endT+extra);

    }

}




void MainWindow::onMarker1Enable(int state)
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;

    sigView->enableMarker1(state == Qt::Unchecked ? false : true);

}

void MainWindow::onMarker2Enable(int state)
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;

    sigView->enableMarker2(state == Qt::Unchecked ? false : true);

}


void MainWindow::onEnableCursor(bool checked)
{
    Settings &cfg = Settings::getSettings();
    cfg.m_enableCursor = checked;
    cfg.signalSettingsChanged();
}


void MainWindow::onAddSession()
{
    addSession("New session");
}


void MainWindow::onZoomFit()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;

    sigView->resetZoom();
}


void MainWindow::onAutofitAllChannels()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();

    sessionFrame->autofitAllChannels();
}

void MainWindow::onZoomFollow()
 {
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
     SignalView *sigView = sessionFrame->m_ui->widget;

     sigView->setFollow();
}



void MainWindow::setupConnections()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    //SignalView *sigView = sessionFrame->ui->widget;

    //
    Session *session = &sessionFrame->m_session;


    if(m_dev)
    {
        for(SrDevice::Channel *ch : m_dev->m_enabledDigChannels)
        {
            ch->m_outStream.clearAllDest();
        }
    }

    for(Decoder *decoder : m_decoders)
    {

        for(int inIdx = 0;inIdx < decoder->getInputChannelCount();inIdx++)
        {
            // Get the digital input channel
            QString channelName = decoder->getInputChannelValue(inIdx);
            DigitalChannel *diCh = session->getDigitalChannelByName(channelName);
            if(diCh != nullptr)
            {

            // Add existing data from the digital channel
            decoder->setOrigoIdx(inIdx, diCh->getOrigoIdx());
            decoder->setInputSampleRate(inIdx, diCh->getSampleRate());
            HugeRleBinBuffer &hugeBuffer = diCh->getBuffer();

            for(int pageIdx = 0;pageIdx < hugeBuffer.getPageCount();pageIdx++)
            {
                RleBinBuffer *buff = hugeBuffer.toRleBinBuffer(pageIdx);
                decoder->addInput(inIdx, buff);
                decoder->dispatchData();
            }


            // Connect to the device
            if(m_dev)
            {
                SrDevice::Channel *ch = m_dev->getChannelByName(diCh->getChannelName());
                assert(ch != nullptr);
                if(ch)
                {
                    ch->m_outStream.addDest(decoder->getInputStream(inIdx));

                }
            }
            }
        }


    }

    //
    if(m_dev)
    {
        // Map sigrok digital channel with session channel
        for(SrDevice::Channel *ch : m_dev->m_enabledDigChannels)
        {
            int chIdx = ch->getChannelIndex();
            QString channelName = m_dev->getChannelName(chIdx);

            DigitalChannel *diCh = session->getDigitalChannelByName(channelName);
            if(diCh != nullptr)
            {

            ch->m_outStream.addDest(&diCh->m_inStream);
            }
        }

        // Map sigrok analog channel with session channel
        for(SrDevice::Channel *ch : m_dev->m_enabledAnalogChannels)
        {
            int chIdx = ch->getChannelIndex();
            QString channelName = m_dev->getChannelName(chIdx);

            AnalogChannel *anCh = session->getAnalogChannelByName(channelName);
            if(anCh != nullptr)
            {

            ch->m_analogChannel = anCh;
            }
        }

    }

}



void MainWindow::onNewDecodeData()
{
    if(!m_newDecodeEventTimer.isActive())
        m_newDecodeEventTimer.start(100);




}



/**
 * @brief Fills in the list of Decoder events.
 */
void MainWindow::onUpdateDecodeEventList()
{
    QTreeView *decoderEventsWidget = m_ui.treeView_encoderEvents;

    // Check if the scrollbar is currently near the bottom (within 20 pixels)
    QScrollBar* vBar = decoderEventsWidget->verticalScrollBar();
    bool isAtBottom = (vBar->maximum() - vBar->value()) <= 20;

    // Update the model
    if(m_model->update())
    {

        // Auto scroll the events list
        if(isAtBottom)
            decoderEventsWidget->scrollToBottom();
    }

}



void MainWindow::onProgramSettings()
{
    Settings &cfg = Settings::getSettings();
    SettingsStore store;
    cfg.fillInStorage(&store);

    //
    SettingsDialog dlg(&store);
    if (dlg.exec() == QDialog::Accepted)
    {
        dlg.save();

        cfg.signalSettingsChanged();

        saveConfig();

        showStatistics();
    }
}


void MainWindow::onTriggerSettings()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    Session *session = &sessionFrame->m_session;
    if(!m_dev)
    {
        QMessageBox::information(this,"Error", "Select device first");
        return;
    }
    //
    TriggerDialog dlg(m_dev, &m_decoders, session);
    if (dlg.exec() == QDialog::Accepted)
    {
        dlg.save();


        showStatistics();
    }

}


void MainWindow::onDecodersSettings()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;

    //
    Session *session = &sessionFrame->m_session;
    DecoderDialog dlg(&m_decoders, session);
    if (dlg.exec() == QDialog::Accepted)
    {
        dlg.save();

        session->removeDecodedChannels();

        for(Decoder *decoder : m_decoders)
        {
            decoder->start();

            // Connect Decoder with the DecoderChannel
            for(int outIdx = 0;outIdx < decoder->getOutputChannelCount();outIdx++)
            {
                QString name;
                if(decoder->getLabel() == "")
                    name = decoder->getOutputName(outIdx);
                else
                    name = decoder->getLabel() + "-" + decoder->getOutputName(outIdx);
                DecodeChannel *deCh = session->addDecodeChannel(name, decoder);
                decoder->setDecodeChannel(outIdx, deCh);

                connect(deCh, &DecodeChannel::onNewData, this, &MainWindow::onNewDecodeData);
            }

            connect(decoder, &Decoder::onTriggered, this, &MainWindow::onEncoderTriggered);

        }





        setupConnections();

        sigView->resetDisplay();
        m_ui.checkBox_enableMarker1->setCheckState(Qt::Unchecked);
        m_ui.checkBox_enableMarker2->setCheckState(Qt::Unchecked);
    }

}


void MainWindow::onCaptureSettings()
{
    if(m_dev)
    {
        m_dev->sendStop();
        while(m_dev->isRunning())
        {
            QCoreApplication::processEvents();
        }
    }

    DeviceConfigDialog cfg(this, &m_sr);
    if(m_dev)
    {
        cfg.selectDevice(m_dev);

        QVector<int> enabledChannels = m_dev->getEnabledChannels();
        cfg.setEnabledChannels(enabledChannels);

        cfg.setSelectedSampleRate(m_dev->getSampleRate());
    }

    if (cfg.exec() == QDialog::Accepted)
    {
        SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
        Session *session = &sessionFrame->m_session;

        // Clear old
        disconnect(m_dev);
        session->removeAllChannels();

        m_dev = cfg.getDevice();

        connect(m_dev, &SrDevice::onNewData, this, &MainWindow::onNewData );
        connect(m_dev, &SrDevice::onStateChanged, this, &MainWindow::onDeviceStateChanged );


        // Select channels
        m_dev->disableAllChannels();
        QVector<int> enabledChannels = cfg.getEnabledChannels();
        std::sort(enabledChannels.begin(), enabledChannels.end());
        for(int chIdx : enabledChannels)
        {
            m_dev->enableChannel(chIdx, true);
        }

        // Set samplerate
        int64_t sampleRate = cfg.getSelectedSampleRate();
        m_dev->setSampleRate(sampleRate);


        //
        QString windowText = QString::asprintf("%s - %s - %s",
                                               PROGRAM_NAME,
                                               qPrintable(m_dev->getModelName()),
                                                 qPrintable(sampleRateToText(m_dev->getSampleRate())));
        setWindowTitle(windowText);


        // Add the digital channels
        for(SrDevice::Channel *ch : m_dev->m_enabledDigChannels)
        {
            int chIdx = ch->getChannelIndex();
            DigitalChannel *diCh = session->addDigitalChannel(m_dev->getChannelName(chIdx), 0);
            diCh->setSampleRate(sampleRate);
        }

        // Add the analog channels
        for(SrDevice::Channel *ch : m_dev->m_enabledAnalogChannels)
        {
            int chIdx = ch->getChannelIndex();
            AnalogChannel *anCh = session->addAnalogChannel(m_dev->getChannelName(chIdx), 0);
            anCh->setUnit(ch->getChannelUnit());

            anCh->setSampleRate(sampleRate);
        }


        // Add decoder channels
        session->removeDecodedChannels();
        for(Decoder *decoder : m_decoders)
        {
            // Connect Decoder with the DecoderChannel
            DecodeChannel *deCh = session->addDecodeChannel(decoder->getName(), decoder);
            decoder->setDecodeChannel(0, deCh);
        }


        setupConnections();


        // Update signal view
        SignalView *sigView = sessionFrame->m_ui->widget;
        sigView->resetDisplay();
        m_ui.checkBox_enableMarker1->setCheckState(Qt::Unchecked);
        m_ui.checkBox_enableMarker2->setCheckState(Qt::Unchecked);

        sigView->autoSizeChannels();

        QDateTime now = QDateTime::currentDateTime();
        QString sessionName = now.toString("yyyyMMdd_HHmmss");
        sessionFrame->setName(sessionName);
        m_ui.tabWidget->setTabText(m_ui.tabWidget->currentIndex(), sessionName);


    }
    else
    {
        // Cancel was pressed
        //QApplication::instance()->quit();

    }
}



void MainWindow::onCursorChanged(int channelIdx, int64_t sampleIdx)
{
    Session *session = getActiveSession();
    MTime t;
    DigitalChannel *diCh = session->getDigitalChannel(channelIdx);
    if(diCh)
        t = diCh->getSampleT(sampleIdx);
    AnalogChannel *anCh = session->getAnalogChannel(channelIdx);
    if(anCh)
        t = anCh->getSampleT(sampleIdx);

    if(anCh || diCh)
    {
        m_ui.label_cursorPos->setText(t.toString());
        //statusBar()->showMessage(msg);
    }

}



void MainWindow::onCycleHovering(int channelIdx, int64_t firstSampleIdx, int64_t secondSampleIdx, int64_t lastSampleIdx)
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();

    if(firstSampleIdx == -1 || secondSampleIdx == -1 || lastSampleIdx == -1)
    {
        m_ui.label_frequency->setText("");
        m_ui.label_dutyCycle->setText("");
    }
    else
    {
        //statusBar()->clearMessage();

        int64_t sampleRate = sessionFrame->m_session.getSampleRate(channelIdx);
        int delta = lastSampleIdx -  firstSampleIdx;
        double deltaT = (double)delta / (double)sampleRate;
        double freq = 1/deltaT;
        m_ui.label_frequency->setText(freqToString(freq));

        double dutyCycle = (double)(secondSampleIdx-firstSampleIdx)/(double)(lastSampleIdx-firstSampleIdx);
        m_ui.label_dutyCycle->setText(QString::asprintf("%.2f%%", dutyCycle*100.0));
        //m_ui.label_dutyCycle->;
    }
}






void MainWindow::onMarkerMoved()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;
    MTime marker1T = sigView->m_marker1.m_markerT;
    MTime  marker2T = sigView->m_marker2.m_markerT;
    if(sigView->m_marker1.m_enabled)
        m_ui.label_marker1pos->setText(marker1T.toString());
    else
        m_ui.label_marker1pos->setText("---");

    if(sigView->m_marker2.m_enabled)
        m_ui.label_marker2pos->setText(marker2T.toString());
    else
        m_ui.label_marker2pos->setText("---");

    if(sigView->m_marker2.m_enabled && sigView->m_marker1.m_enabled)
    {
        MTime  deltaT = MTime(marker1T - marker2T).abs();
        double freq = 1.0 / deltaT.toSeconds();
        Session *session = &sessionFrame->m_session;
        QString text;
        if(!deltaT.isZero())
        {
            text = deltaT.toDeltaTimeString() + "\n";
            text += freqToString(freq) + "\n";
            text += QString::asprintf("%lld samples", (long long)(deltaT.multiplyToInt(session->getSampleRate())));
        }
        m_ui.label_markerDelta->setText(text);
    }
    else
        m_ui.label_markerDelta->setText("---");
}




void MainWindow::onDeviceStateChanged()
{
    m_ui.actionStart->setEnabled(m_dev->isRunning() ? false : true);
    m_ui.actionStop->setEnabled(m_dev->isRunning() ? true : false);
}


void MainWindow::onStart()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    SignalView *sigView = sessionFrame->m_ui->widget;
    if(!m_dev)
        return;

    // Clear the event widget
    //QTreeView *decoderEventsWidget = m_ui.treeView_encoderEvents;
    m_model->clear();

    Session *session = &sessionFrame->m_session;
    if(m_dev->isRunning())
        return;
    session->setStreaming(true);

    m_ui.actionStart->setEnabled(false);
    m_ui.actionStop->setEnabled(true);
    session->clearData();

    sessionFrame->setSession(&sessionFrame->m_session);

    for(Decoder *decoder : m_decoders)
    {
        /*
        QString channelName = decoder->getInputChannelValue(0);
        DigitalChannel *diCh = session->getDigitalChannelByName(channelName);
        assert(diCh != nullptr);
        int64_t sampleRate = diCh->getSampleRate();
        decoder->setInputSampleRate(sampleRate);
        */
        decoder->start();
    }

    m_dev->sendStart();

    // Update tab text
    QDateTime now = QDateTime::currentDateTime();
    QString title = now.toString("yyyyMMdd_HHmmss");
    m_ui.tabWidget->setTabText(m_ui.tabWidget->currentIndex(), title);


    sigView->resetOrigo();


    showStatistics();
}

void MainWindow::onStop()
{
    Session *session = getActiveSession();

    m_ui.actionStop->setEnabled(false);
    m_dev->sendStop();

    session->setStreaming(false);
}




void MainWindow::onQuit()
{
    QApplication::instance()->quit();
}


/**
 * @brief Called when user presses "Help->About". Shows the about box.
 */
void
MainWindow::onAbout()
{
    AboutDialog dlg(this);
    dlg.exec();
}




void MainWindow::showStatistics()
{
    Settings &cfg = Settings::getSettings();
    QString statText;
    Session *session = getActiveSession();

    QString sampleRateText = sampleRateToText(session->getSampleRate());
    QString bandwidthText = bandwidthToText(session->getBandwidth());
    statText = QString::asprintf("Sample rate: %s (%s)\n", qPrintable(sampleRateText), qPrintable(bandwidthText) );
    //statText += QString::asprintf("Memory used: %s\n", qPrintable(memorySizeToString(session->getTotalMemory())));
    statText += QString::asprintf("Duration: %s\n", qPrintable(session->getTotalDuration().toDeltaTimeString()));
    long long totalSamples = session->getTotalDuration().multiplyToInt(session->getSampleRate());
    statText += QString::asprintf("Total samples: %s\n", qPrintable(intToString(totalSamples)));

    m_ui.label_statistics->setText(statText);



    // Make sure we do not overuse memory
    size_t totMem = session->getTotalMemory();
    const size_t maxMem = cfg.m_maxMemory;
    m_ui.progressBar_memUsed->setValue((100LL * totMem) / maxMem);
    m_ui.progressBar_memUsed->setFormat(memorySizeToString(totMem) + " / " + memorySizeToString(maxMem));
    if(m_dev != nullptr && m_dev->isRunning())
    {
        while(totMem > maxMem)
        {
            session->trimLeft(session->getFirstSampleT()+MTime::fromSecondsDouble(0.1));
            totMem = session->getTotalMemory();
        }
    }

}




SessionFrame *MainWindow::getActiveSessionFrame()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    return sessionFrame;
}

Session *MainWindow::getActiveSession()
{
    // Set session to save
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    if(!sessionFrame)
        return nullptr;
    Session *session = &sessionFrame->m_session;
    return session;
}



void MainWindow::loadFile(QString filename)
{
    SessionFrame *sessionFrame = getActiveSessionFrame();


    QFileInfo info1(filename);

    sessionFrame->loadFile(filename);

    // Update tab text
    QString title;
        title += info1.fileName();
        title += " [" + memorySizeToString(info1.size()) + "]";
    m_ui.tabWidget->setTabText(m_ui.tabWidget->currentIndex(), title);

    showStatistics();

    updateRecentFileActions();

}



void MainWindow::onLoad()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    if(!sessionFrame)
        return;

    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Open File",
        QDir::currentPath(),
        "Capture Files (*.cap)"
        );

    if (!fileName.isEmpty())
    {
        loadFile(fileName);
    }
}

void MainWindow::onSave()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    if(!sessionFrame)
        return;

    QString fileName  = sessionFrame->m_filename;
    if(fileName.isEmpty())
    {
        onSaveAs();
        return;
    }
    if (QFileInfo(fileName).suffix().isEmpty())
        fileName = fileName.trimmed() + ".cap";


    sessionFrame->saveFile(fileName);


    // Update tab text
    m_ui.tabWidget->setTabText(m_ui.tabWidget->currentIndex(), QFileInfo(sessionFrame->m_filename).fileName());


    updateRecentFileActions();
}

void MainWindow::onSaveAs()
{
    SessionFrame *sessionFrame = (SessionFrame *)m_ui.tabWidget->currentWidget();
    if(!sessionFrame)
        return;

    QString defaultFileName  = sessionFrame->m_filename;
    if(defaultFileName.isEmpty())
        defaultFileName = sessionFrame->m_name;
    if(defaultFileName.isEmpty())
        defaultFileName = "New session";

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Save File",
        QDir::currentPath() + "/" + defaultFileName,
        "Capture Files (*.cap)"
        );

    if (!fileName.isEmpty())
    {

        if (QFileInfo(fileName).suffix().isEmpty())
            fileName = fileName.trimmed() + ".cap";


        sessionFrame->saveFile(fileName);
    }



    updateRecentFileActions();
}




