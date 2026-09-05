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

#include "settingsdialog.h"
#include "ui_settingsdialog.h"

#include <QLineEdit>
#include <QLabel>
#include <QCheckBox>
#include <QSpacerItem>
#include <QPushButton>
#include <QScrollBar>
#include <QDoubleSpinBox>

#include "colorbutton.h"
#include "util.h"



SettingsDialog::SettingsDialog(SettingsStore *store, QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::SettingsDialog)
    ,m_store(store)
{
    m_ui->setupUi(this);

    QPushButton *resetBtn = m_ui->buttonBox->button(QDialogButtonBox::RestoreDefaults);
    connect(resetBtn, &QPushButton::clicked, this, &SettingsDialog::onRestoreDefaults);

    connect(m_ui->listWidget, &QListWidget::currentRowChanged, this, &SettingsDialog::onCurrentSectionChanged);



    for(const SettingsStore::Entry *entry : m_store->m_entries)
    {
        if(!entry->m_userSettable)
            continue;
        m_currentValue[entry] = entry->getValue();
    }

    fillInUi();
}


SettingsDialog::~SettingsDialog()
{
    delete m_ui;
}




static void setValue(QCheckBox &box, bool value)
{
    box.setCheckState(value ? Qt::Checked : Qt::Unchecked);
}

static bool getValue(QCheckBox &box)
{
    return box.checkState() == Qt::Checked ? true  : false;
}


static void setValue(QLineEdit &box, QString value)
{
    box.setText(value);
}



static QString getValue(QLineEdit &box)
{
    return box.text();
}

static void setValue(MColorButton &box, QColor value)
{
    box.setColor(value);
}

static QColor getValue(MColorButton &box)
{
    return box.getColor();
}


QString getSectionName(const SettingsStore::Entry &entry)
{
    QString entrySectionName = entry.m_group;
    if(entrySectionName.indexOf("/") != -1)
        entrySectionName = entrySectionName.left(entrySectionName.indexOf("/"));
    return entrySectionName;
}

QString getTabName(const SettingsStore::Entry &entry)
{
    QString entrySectionName = entry.m_group;
    if(entrySectionName.indexOf("/") != -1)
        entrySectionName = entrySectionName.left(entrySectionName.indexOf("/"));
    QString entryTabName;
    if(entry.m_group.length() <= entrySectionName.length()+1)
        entryTabName = "Misc";
    else
        entryTabName = entry.m_group.mid(entrySectionName.length()+1);
    return entryTabName;

}

void SettingsDialog::fillInUi()
{
    for(const SettingsStore::Entry *entry : m_store->m_entries)
    {

        if(!entry->m_userSettable)
            continue;

        // Get tab and section name for the entry
        QString entrySectionName = getSectionName(*entry);


        // Look for the section
        QListWidgetItem *foundListItem = nullptr;
        for(int listIdx = 0;listIdx < m_ui->listWidget->count();listIdx++)
        {
            QListWidgetItem *listItem = m_ui->listWidget->item(listIdx);
            if(listItem->text() == entrySectionName)
                foundListItem = listItem;
        }

        // If not found then create the section
        if(foundListItem == nullptr)
        {
            foundListItem  = new QListWidgetItem(entrySectionName);
            m_ui->listWidget->addItem(foundListItem);
        }
    }

    // Set the minimum size
    m_ui->listWidget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    m_ui->listWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    int contentWidth = m_ui->listWidget->sizeHintForColumn(0);
    int framePadding = m_ui->listWidget->frameWidth() * 2;
    m_ui->listWidget->setMinimumWidth(contentWidth + framePadding);


    m_ui->listWidget->setCurrentRow(0);

}



void SettingsDialog::onCurrentSectionChanged(int currentRow)
{
    Q_UNUSED(currentRow);
    m_ui->tabWidget->clear();
    QString currentSectionName = m_ui->listWidget->currentItem()->text();
    m_editWidgetMapping.clear();

    for(const SettingsStore::Entry *entry : m_store->m_entries)
    {
        if(!entry->m_userSettable)
            continue;

        QString entrySectionName = getSectionName(*entry);
        QString entryTabName = getTabName(*entry);

        if(currentSectionName != entrySectionName)
            continue;

        // Look for the tab
        int foundTabIdx = -1;
        for(int tabIdx = 0;tabIdx < m_ui->tabWidget->count();tabIdx++)
        {
            QString tabText = m_ui->tabWidget->tabText(tabIdx);
            if(entryTabName == tabText)
                foundTabIdx = tabIdx;
        }

        // Create it if it does not exist
        QWidget *parentWidget;
        if(foundTabIdx == -1)
        {
            parentWidget = new QWidget;
            m_ui->tabWidget->addTab(parentWidget, entryTabName);
            QGridLayout *layout = new QGridLayout(parentWidget);
            Q_UNUSED(layout);
        }
        else
            parentWidget = m_ui->tabWidget->widget(foundTabIdx);
        QGridLayout *layout = (QGridLayout*)parentWidget->layout();


        int rowIdx = layout->rowCount();


        // Create the input widget
        QLabel *label = new QLabel();
        label->setText(entry->m_name);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        label->setSizePolicy(sizePolicy);
        layout->addWidget(label, rowIdx, 0);

        if(!entry->m_userSettable)
            continue;
        QWidget *widget = nullptr;
        switch(entry->m_type)
        {
        case SettingsStore::BOOL: widget =  new QCheckBox();break;
        case SettingsStore::STRING: widget = new QLineEdit();break;
        case SettingsStore::COLOR:
        {
            widget = new MColorButton(this);
            widget->setMinimumWidth(100);
        };break;
        case SettingsStore::INT: widget =  new QLineEdit();break;
        case SettingsStore::INT64: widget =  new QLineEdit();break;
        case SettingsStore::DOUBLE:
        {
            QDoubleSpinBox *spinBox =  new QDoubleSpinBox();
            spinBox->setSingleStep(entry->m_defaultValue.toDouble()/10.0);
            widget =  spinBox;
        };break;
        case SettingsStore::MEMSIZE: widget =  new QLineEdit();break;
        default:assert(0);break;
        }
        widget->setToolTip(entry->m_description);
        _entryToWidget(entry->m_type, m_currentValue[entry], widget);
        m_editWidgetMapping[entry] = widget;
        layout->addWidget(widget, rowIdx, 1);

       // QSpacerItem * horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
       // layout->addItem(horizontalSpacer, rowIdx, 2, 1, 1);

        rowIdx++;
    }

    // Add spacer for each tab
    for(int tabIdx = 0;tabIdx < m_ui->tabWidget->count();tabIdx++)
    {
        QWidget *widget = m_ui->tabWidget->widget(tabIdx);
        QGridLayout *layout = (QGridLayout*)widget->layout();

        QSpacerItem* verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);
        layout->addItem(verticalSpacer, layout->rowCount(), 1, 1, 1);
    }

}




void SettingsDialog::_entryToWidget(SettingsStore::EntryType type, QVariant data, QWidget *widget)
{
    switch(type)
    {
    case SettingsStore::COLOR:
    {
        MColorButton *checkbox = static_cast<MColorButton*>(widget);
        QColor color = data.value<QColor>();
        setValue(*checkbox, color);
    };break;
    case SettingsStore::BOOL:
    {
        QCheckBox *checkbox = static_cast<QCheckBox*>(widget);
        setValue(*checkbox, data.toBool());
    };break;
    case SettingsStore::INT:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        setValue(*checkbox, QString::number(data.toInt()));
    };break;
    case SettingsStore::INT64:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        setValue(*checkbox, QString::number(data.toLongLong()));
    };break;
    case SettingsStore::DOUBLE:
    {
        QDoubleSpinBox *checkbox = static_cast<QDoubleSpinBox*>(widget);
        checkbox->setValue(data.toDouble());
    };break;
    case SettingsStore::MEMSIZE:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        setValue(*checkbox, memorySizeToString(data.toLongLong()));
    };break;
    case SettingsStore::STRINGLIST: assert(0);break;
    case SettingsStore::STRING:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        setValue(*checkbox, data.toString());
    };break;
    default:assert(0);break;
    }
}



QVariant SettingsDialog::_widgetToEntry(QWidget *widget, SettingsStore::EntryType type)
{
    switch(type)
    {
    case SettingsStore::BOOL:
    {
        QCheckBox *checkbox = static_cast<QCheckBox*>(widget);
        return getValue(*checkbox);
    };break;
    case SettingsStore::INT:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return getValue(*checkbox).toInt();
    };break;
    case SettingsStore::INT64:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return getValue(*checkbox).toLongLong();
    };break;
    case SettingsStore::DOUBLE:
    {
        QDoubleSpinBox *checkbox = static_cast<QDoubleSpinBox*>(widget);
        return checkbox->value();
    };break;
    case SettingsStore::MEMSIZE:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return (qlonglong)stringToMemorySize(getValue(*checkbox));
    };break;
    case SettingsStore::COLOR:
    {
        MColorButton *checkbox = static_cast<MColorButton*>(widget);
        return getValue(*checkbox);
    };break;
    case SettingsStore::STRING:
    {
        QLineEdit *checkbox = static_cast<QLineEdit*>(widget);
        return getValue(*checkbox);
    };break;
    default:assert(0);break;
    }
    return QVariant();
}



void SettingsDialog::save()
{
    for (auto i = m_editWidgetMapping.cbegin(), end = m_editWidgetMapping.cend(); i != end; ++i)
    {

        const SettingsStore::Entry *entry = i.key();
        QWidget *widget = i.value();
        m_currentValue[entry] = _widgetToEntry(widget, entry->m_type);

    }


    for(SettingsStore::Entry *entry : m_store->m_entries)
    {
        if(!entry->m_userSettable)
            continue;

        entry->setValue(m_currentValue[entry]);
    }

}




void SettingsDialog::onRestoreDefaults()
{
    for(const SettingsStore::Entry *entry : m_store->m_entries)
    {
        if(!entry->m_userSettable)
            continue;
        m_currentValue[entry] = entry->m_defaultValue;
    }


    onCurrentSectionChanged(m_ui->listWidget->currentRow());

}

