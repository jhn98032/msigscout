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
