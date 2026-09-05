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

#include "settingsstore.h"


using namespace mqtutil;


SettingsStore::Entry::Entry()
    :
    varBool(nullptr)
    ,varInt(nullptr)
    ,varString(nullptr)
    ,varStringList(nullptr)
{
}

void SettingsStore::Entry::setValue(QVariant v)
{
    switch(m_type)
    {
    case SettingsStore::COLOR:
        *varColor = v.value<QColor>();break;
    case SettingsStore::BOOL:
        *varBool = v.toBool();break;
    case SettingsStore::INT:
         *varInt = v.toInt();break;
    case SettingsStore::DOUBLE:
        *varDouble = v.toDouble();break;
    case SettingsStore::INT64:
        *varInt64 = v.toULongLong();break;
    case SettingsStore::MEMSIZE:
        *varMemSize = v.toULongLong();break;
    case SettingsStore::STRINGLIST:assert(0);break;
    case SettingsStore::STRING:
        *varString = v.toString();break;
    case SettingsStore::ENUM:
        *varInt = v.toInt();break;
    default:assert(0);break;
    }
}


QVariant SettingsStore::Entry::getValue() const
{
    switch(m_type)
    {
    case SettingsStore::COLOR:
        return *varColor;
    case SettingsStore::BOOL:
        return *varBool;
    case SettingsStore::INT:
        return *varInt;
    case SettingsStore::DOUBLE:
        return *varDouble;
    case SettingsStore::INT64:
        return QVariant((qulonglong)*varInt64);
    case SettingsStore::MEMSIZE:
        return QVariant((qulonglong)*varMemSize);
    case SettingsStore::STRINGLIST:
        assert(0);
        break;
    case SettingsStore::STRING:
        return *varString;
    case SettingsStore::ENUM:
        return *varInt;
    default:assert(0);
    }
    return QVariant();
}


SettingsStore::SettingsStore()
{

}

SettingsStore::~SettingsStore()
{
    for(Entry *entry : m_entries)
    {
        delete entry;
    }
}


void SettingsStore::addColor(QColor *var, QColor defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::COLOR, group, name, userSettable, description);
    entry->varColor = var;
    entry->m_defaultValue = defaultValue;
}


void SettingsStore::addBool(bool *var, bool defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::BOOL, group, name, userSettable, description);
    entry->varBool = var;
    entry->m_defaultValue = defaultValue;
}

void SettingsStore::addEnum(int *var, int defaultValue, QStringList enumList, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::ENUM, group, name, userSettable, description);
    entry->varInt = var;
    entry->m_defaultValue = defaultValue;
    entry->m_enumList = enumList;
}



void SettingsStore::addInt(int *var, int defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::INT, group, name, userSettable, description);
    entry->varInt = var;
    entry->m_defaultValue = defaultValue;
}


void SettingsStore::addString(QString *var, QString defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::STRING, group, name, userSettable, description);
    entry->varString = var;
    entry->m_defaultValue = defaultValue;
}


void SettingsStore::addDouble(double *var, double defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::DOUBLE, group, name, userSettable, description);
    entry->varDouble = var;
    entry->m_defaultValue = defaultValue;
}

void SettingsStore::addInt64(int64_t *var, int64_t defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::INT64, group, name, userSettable, description);
    entry->varInt64 = var;
    entry->m_defaultValue = (qulonglong)defaultValue;
}


void SettingsStore::addMemSize(size_t *var, size_t defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(SettingsStore::MEMSIZE, group, name, userSettable, description);
    entry->varMemSize = var;
    entry->m_defaultValue = (qulonglong)defaultValue;
}


void SettingsStore::addStringList(QStringList *var, QStringList defaultValue, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = addEntry(STRINGLIST, group, name, userSettable, description);
    entry->varStringList = var;
    entry->m_defaultValue = defaultValue;
}


SettingsStore::Entry *SettingsStore::addEntry(EntryType type, QString group, QString name, bool userSettable, QString description)
{
    Entry *entry = new Entry;
    entry->m_type = type;
    entry->m_group = group;
    entry->m_name = name;
    entry->m_userSettable = userSettable;
    entry->m_description = description;
    m_entries += entry;
    return entry;
}


QString SettingsStore::_entryToIniPath(const SettingsStore::Entry &entry) const
{
    QString path;
    path = entry.m_group;
    if(!path.isEmpty())
        path += "/";
    path += entry.m_name;

    path = path.trimmed();

    QString fixedPath;
    bool toUppercase = false;
    for(int i = 0;i < path.length();i++)
    {
        QChar c = path[i];
        if(c == '/')
        {
            fixedPath += c;
            toUppercase = true;
        }
        else if(c == ' ')
            toUppercase = true;
        else
        {
            if(toUppercase || i == 0)
                fixedPath += c.toUpper();
            else
                fixedPath += c;
            toUppercase = false;
        }
    }


    return fixedPath;
}


void SettingsStore::toIni(Ini *ini) const
{
    const SettingsStore &store = *this;

    for(SettingsStore::Entry* entry : store.m_entries)
    {
        QString path = _entryToIniPath(*entry);

        switch(entry->m_type)
        {
        case SettingsStore::COLOR:
        {
            ini->setColor(path, (*entry->varColor));
        };break;
        case SettingsStore::BOOL:
        {
            ini->setBool(path, (*entry->varBool));
        };break;
        case SettingsStore::INT:
        {
            ini->setInt(path, (*entry->varInt));
        };break;
        case SettingsStore::DOUBLE:
        {
            ini->setDouble(path, (*entry->varDouble));
        };break;
        case SettingsStore::INT64:
        {
            ini->setInt64(path, (*entry->varInt64));
        };break;
        case SettingsStore::MEMSIZE:
        {
            ini->setInt64(path, (*entry->varMemSize));
        };break;
        case SettingsStore::STRINGLIST:
        {
            ini->setStringList(path, (*entry->varStringList));
        };break;
        case SettingsStore::STRING:
        {
            ini->setString(path, (*entry->varString));
        };break;
        default:assert(0);break;
        }

    }
}


void SettingsStore::fromIni(Ini &ini)
{
    SettingsStore &store = *this;
    for(SettingsStore::Entry* entry : store.m_entries)
    {
        // Create path
        QString path = _entryToIniPath(*entry);

        switch(entry->m_type)
        {
        case SettingsStore::COLOR:
        {
            (*entry->varColor) = ini.getColor(path, entry->m_defaultValue.value<QColor>());
        };break;
        case SettingsStore::BOOL:
        {
            (*entry->varBool) = ini.getBool(path, entry->m_defaultValue.toBool());
        };break;
        case SettingsStore::INT:
        {
            (*entry->varInt) = ini.getInt(path, entry->m_defaultValue.toInt());
        };break;
        case SettingsStore::DOUBLE:
        {
            (*entry->varDouble) = ini.getDouble(path, entry->m_defaultValue.toDouble());
        };break;
        case SettingsStore::INT64:
        {
            (*entry->varInt64) = ini.getInt64(path, entry->m_defaultValue.toLongLong());
        };break;
        case SettingsStore::MEMSIZE:
        {
            (*entry->varMemSize) = ini.getInt64(path, entry->m_defaultValue.toLongLong());
        };break;
        case SettingsStore::STRINGLIST:
        {
            (*entry->varStringList) = ini.getStringList(path, entry->m_defaultValue.toStringList());
        };break;
        case SettingsStore::STRING:
        {
            (*entry->varString) = ini.getString(path, entry->m_defaultValue.toString());
        };break;
        default:assert(0);break;
        }

    }
}


void SettingsStore::restoreDefaults()
{
    SettingsStore *m_store = this;
    for(SettingsStore::Entry *entry : m_store->m_entries)
    {

        switch(entry->m_type)
        {
        case SettingsStore::COLOR:
        {
            *entry->varColor = entry->m_defaultValue.value<QColor>();
        };break;
        case SettingsStore::BOOL:
        {
            *entry->varBool = entry->m_defaultValue.toBool();
        };break;
        case SettingsStore::INT:
        {
            *entry->varInt = entry->m_defaultValue.toInt();
        };break;
        case SettingsStore::DOUBLE:
        {
            *entry->varDouble = entry->m_defaultValue.toDouble();
        };break;
        case SettingsStore::INT64:
        {
            *entry->varInt64 = entry->m_defaultValue.toULongLong();
        };break;
        case SettingsStore::MEMSIZE:
        {
            *entry->varMemSize = entry->m_defaultValue.toULongLong();
        };break;
        case SettingsStore::STRINGLIST:
        {
            *entry->varStringList = entry->m_defaultValue.toStringList();
        };break;
        case SettingsStore::STRING:
        {
            *entry->varString =  entry->m_defaultValue.toString();
        };break;
        case SettingsStore::ENUM:
        {
            *entry->varInt =  entry->m_defaultValue.toInt();
        };break;
        default:assert(0);break;
        }
    }
}
