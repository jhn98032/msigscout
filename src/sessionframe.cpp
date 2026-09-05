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

#include "sessionframe.h"
#include "ui_sessionframe.h"

#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>

#include "log.h"
#include "settings.h"


SessionFrame::SessionFrame(QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::SessionFrame)
{
    m_ui->setupUi(this);


}

SessionFrame::~SessionFrame()
{
    delete m_ui;
}

void SessionFrame::setSession(Session *session)
{
    m_ui->widget->setSession(session);

}










void SessionFrame::loadFile(QString fileName)
{
    SessionFrame *sessionFrame = this;
    // Set session to save
    Session *session = &sessionFrame->m_session;
    SignalView *sigView = sessionFrame->m_ui->widget;


    mtreefile::MQTreeFile file;

    infoMsg("Loading from '%s'", qPrintable(fileName));

    if(file.load(fileName))
    {
        QMessageBox::critical(
            this,
            tr("Error"),
            tr("Unable to load file :\n%1").arg(fileName)
            );

    }
    else
    {
        session->load(&file);



        sigView->resetDisplay();
        sigView->autoSizeChannels();
        sigView->resetZoom();

        setCurrentFile(fileName);

    }



}

void SessionFrame::autofitAllChannels()
{
    SignalView *sigView = m_ui->widget;
    sigView->autoSizeChannels();
}




void SessionFrame::setCurrentFile(QString fileName)
{

    fileName = QFileInfo(fileName).absoluteFilePath();
    m_filename = fileName;

    if(fileName.isEmpty())
        return;
    Settings &cfg = Settings::getSettings();


    // Remove duplicates, then place current file at the top of the list of recent files
    QStringList files = cfg.m_recentFileList;
    files.removeAll(fileName);
    files.prepend(fileName);

    // Make sure that the recent file list is not to long
    while (files.size() > cfg.m_maxRecentFiles)
    {
        files.removeLast();
    }

    cfg.m_recentFileList = files;
}

void SessionFrame::setName(QString name)
{
    m_filename = "";
    m_name = name;
}



void SessionFrame::saveFile(QString fileName)
{
    SessionFrame *sessionFrame = this;

    mtreefile::MQTreeFile file;

    // Set session to save
    Session *session = &sessionFrame->m_session;


    session->save(&file);

    infoMsg("Saving to '%s'", qPrintable(fileName));
    if(file.save(fileName))
    {
        QMessageBox::critical(
            this,
            tr("Error"),
            tr("Unable to save file :\n%1").arg(fileName)
            );
    }
    else
    {
        setCurrentFile(fileName);

    }

}

