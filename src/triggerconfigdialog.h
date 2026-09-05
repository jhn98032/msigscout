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
