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

#define ENABLE_DEBUGMSG

#include "decoderconfigdialog.h"
#include "ui_decoderconfigdialog.h"

#include <QInputDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QGroupBox>



#include "qtutil.h"
#include "log.h"
#include "decoderfactory.h"
#include "colorbutton.h"
#include "util.h"




DecoderSettingsTab::DecoderSettingsTab(Decoder* decoder, Session *session, QWidget *parent)
    : QWidget(parent)
    ,m_decoder(decoder)
    ,m_session(session)
{
    QGridLayout *layout = new QGridLayout(this);


    // Iterate through all settings
    for(SettingsStore::Entry *entry : decoder->getSettings()->m_entries)
    {

        QString key = entry->m_name;

        // Create the input widget
        QLabel *label = new QLabel();
        label->setText(entry->m_name);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        label->setSizePolicy(sizePolicy);

        if(!entry->m_userSettable)
            continue;
        QWidget *widget = nullptr;
        switch(entry->m_type)
        {
        case SettingsStore::BOOL: widget =  new QCheckBox();break;
        case SettingsStore::STRING: widget = new QLineEdit(entry->getValue().toString());break;
        case SettingsStore::COLOR:
        {
            widget = new MColorButton(this);
            widget->setMinimumWidth(100);
        };break;
        case SettingsStore::INT: widget =  new QLineEdit(entry->getValue().toString());break;
        case SettingsStore::INT64: widget =  new QLineEdit(entry->getValue().toString());break;
        case SettingsStore::MEMSIZE: widget =  new QLineEdit(memorySizeToString(entry->getValue().toLongLong()));break;
        case SettingsStore::ENUM:
        {
           QComboBox *boxWidget =  new QComboBox();
            for(QString choice : entry->m_enumList)
            {
                boxWidget->addItem(choice);
            }
            boxWidget->setCurrentIndex(entry->getValue().toInt());
            widget = boxWidget;

        };break;
        default:assert(0);break;
        }

        widget->setProperty("settingKey", key);

        widget->setToolTip(entry->m_description);

        int rowIdx = layout->count();
        layout->addWidget(label, rowIdx, 0);
        layout->addWidget(widget, rowIdx, 1);

        m_editWidgetMapping[entry] = widget;

    }

    // Get a list of all channels
    QVector<DigitalChannel *> list = m_session->getDigitalChannels();
    QStringList channelNames;
    for(int i = 0;i < list.size();i++)
    {
        DigitalChannel * diCh = list[i];
        QString item = diCh->getChannelName();
        channelNames += item;
    }

    QGroupBox * groupBox_channels = new QGroupBox("Input channels");
    layout->addWidget(groupBox_channels, layout->rowCount(), 0,1,2);
    QFormLayout * gridLayout_3 = new QFormLayout(groupBox_channels);


    // Fill in the channel entries
    for(int inIdx = 0;inIdx < decoder->getInputChannelCount();inIdx++)
    {
        QString name = decoder->getInputChannelLabel(inIdx);
        QString currentValue = decoder->getInputChannelValue(inIdx);
        QLabel *label = new QLabel(name);
        QComboBox *comboBox = new QComboBox();

        for(QString name : channelNames)
        {
            comboBox->addItem(name, name);
        }
        comboBox->setCurrentText(currentValue);
        gridLayout_3->addRow(label, comboBox);

        comboBox->setProperty("settingKey", QString::number(inIdx));


        connect(comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &DecoderSettingsTab::onSettingChangedChannel);
        //comboBox->setCurrentIndex( comboBox->findData(setting.getChannel()));

        m_inChannelWidgets.append(comboBox);

    }


    setLayout(layout);




}



DecoderSettingsTab::~DecoderSettingsTab()
{
    debugMsg("DecoderSettingsTab::%s()", __func__);
}





void DecoderSettingsTab::save()
{
    for (auto i = m_editWidgetMapping.cbegin(), end = m_editWidgetMapping.cend(); i != end; ++i)
    {

        SettingsStore::Entry *entry = i.key();
        QWidget *widget = i.value();
        QVariant value = _widgetToEntry(widget, entry->m_type);
        entry->setValue(value);

    }
    for(int inIdx = 0;inIdx < m_decoder->getInputChannelCount();inIdx++)
    {
        //QString name = decoder->getInputChannelName(inIdx);
        QString channelName = m_inChannelWidgets[inIdx]->currentData().toString();
        m_decoder->setInputChannelValue(inIdx, channelName);

    }
}


QVariant DecoderSettingsTab::_widgetToEntry(QWidget *widget, SettingsStore::EntryType type)
{
    switch(type)
    {
    case SettingsStore::BOOL:
    {
        QCheckBox *checkbox = static_cast<QCheckBox*>(widget);
        return checkbox->checkState() == Qt::Checked ? true  : false;;
    };break;
    case SettingsStore::INT:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return checkbox->text().toInt();
    };break;
    case SettingsStore::INT64:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return checkbox->text().toLongLong();
    };break;
    case SettingsStore::MEMSIZE:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return (qlonglong)stringToMemorySize(checkbox->text());
    };break;
    case SettingsStore::COLOR:
    {
        MColorButton *checkbox = static_cast<MColorButton*>(widget);
        return checkbox->getColor();
    };break;
    case SettingsStore::STRING:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return checkbox->text();
    };break;
    case SettingsStore::ENUM:
    {
        QComboBox *checkbox = static_cast<QComboBox*>(widget);
        return checkbox->currentIndex();
    };break;
    default:assert(0);break;
    }
    return QVariant();
}



QString DecoderSettingsTab::getKey(QWidget &widget)
{
    QString key = widget.property("settingKey").toString();
    assert(!key.isEmpty());
    return key;
}


void DecoderSettingsTab::onSettingChangedChannel(int idx)
{
    QComboBox *comboBox = qobject_cast<QComboBox*>(sender());
    assert(comboBox != nullptr);
    if (comboBox)
    {
        int inIdx = getKey(*comboBox).toInt();
        if (m_decoder && inIdx >= 0)
        {
            QString channelName  = comboBox->itemData(idx).toString();
            m_decoder->setInputChannelValue(inIdx, channelName);
        }
    }



}





DecoderDialog::DecoderDialog(QVector<Decoder *> *decoders, Session *session, QWidget *parent)
    : QDialog(parent)
    ,m_ui(new Ui::DecoderDialog)
    ,m_decoders(decoders)
    ,m_session(session)
{
    m_ui->setupUi(this);

    setupUi();
}



void DecoderDialog::setupUi()
{
    for(Decoder *decoder : *m_decoders)
    {
        DecoderSettingsTab *newTab = new DecoderSettingsTab(decoder, m_session, m_ui->tabWidget);

        //
        m_ui->tabWidget->addTab(newTab, decoder->getName());


    }

    connect(m_ui->pushButton_add, &QPushButton::clicked, this, &DecoderDialog::onAdd);
    connect(m_ui->pushButton_remove, &QPushButton::clicked, this, &DecoderDialog::onRemove);

}

void DecoderDialog::save()
{
    for(int tabIdx = 0;tabIdx < m_ui->tabWidget->count();tabIdx++)
    {
        QWidget *widget = m_ui->tabWidget->widget(tabIdx);
        DecoderSettingsTab *newTab = static_cast<DecoderSettingsTab*>(widget);
        newTab->save();

    }
}

DecoderDialog::~DecoderDialog()
{
    delete m_ui;
}

static QString showNameSelectionDialog(QWidget *parent, const QStringList &nameOptions)
{
    bool ok = false;

    // Displays a modal dialog with a dropdown list
    QString selectedName = QInputDialog::getItem(
        parent,                     // Parent widget
        "Choose decoder type",           // Window Title
        "Available decoders:",       // Label text inside the dialog
        nameOptions,                // The QStringList of choices
        0,                          // Which index is selected by default (0 = first)
        false,                      // Is editable? (false = user must choose from list)
        &ok                         // Will be set to true if user clicks OK, false if Cancel
        );

    // If the user clicked OK and actually selected something, return it
    if (ok && !selectedName.isEmpty()) {
        return selectedName;
    }

    return QString();
}






void DecoderDialog::onAdd()
{
    QStringList decoderList;
    DecoderFactory *df = DecoderFactory::getFactory();

    decoderList = df->getDecoderNames();

    QString decoderName = showNameSelectionDialog(this, decoderList);

    Decoder *decoder = df->createDecoder(decoderName);
    if(decoder)
    {
        DecoderSettingsTab *newTab = new DecoderSettingsTab(decoder, m_session, m_ui->tabWidget);

        //
        int idx = m_ui->tabWidget->addTab(newTab, decoder->getName());
        if(idx != -1)
            m_ui->tabWidget->setCurrentIndex(idx);


        m_decoders->append(decoder);
    }

}

void DecoderDialog::onRemove()
{
    int currentIndex = m_ui->tabWidget->currentIndex();
    if(currentIndex < 0)
        return;

    DecoderSettingsTab *newTab = qobject_cast<DecoderSettingsTab *>(m_ui->tabWidget->widget(currentIndex));

    //
    m_ui->tabWidget->removeTab(currentIndex);
    delete newTab;

    m_decoders->removeAt(currentIndex);
}




