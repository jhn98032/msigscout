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
