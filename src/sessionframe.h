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

#ifndef SESSIONFRAME_H
#define SESSIONFRAME_H

#include <QWidget>

#include "session.h"
#include "ui_sessionframe.h"

namespace Ui {
class SessionFrame;
}

class SessionFrame : public QWidget
{
    Q_OBJECT

public:
    explicit SessionFrame(QWidget *parent = nullptr);
    ~SessionFrame();


    void autofitAllChannels();


    void setName(QString name);
    void setCurrentFile(QString fileName);


    void saveFile(QString fileName);

        void loadFile(QString fileName);

public:
    void setSession(Session *session);

public:
    Session m_session;
    QString m_filename;
    QString m_name;
    Ui::SessionFrame *m_ui;
};

#endif // SESSIONFRAME_H
