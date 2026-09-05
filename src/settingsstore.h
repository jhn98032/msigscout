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

#ifndef SETTINGSSTORE_H
#define SETTINGSSTORE_H

#include <QVector>
#include <QVariant>
#include <QString>
#include <QStringList>

#include <mqtutil/ini.h>

class SettingsStore
{
public:
    SettingsStore();
    virtual ~SettingsStore();

    typedef enum { COLOR, BOOL, DOUBLE, INT, INT64, MEMSIZE, STRINGLIST, STRING, ENUM} EntryType;

    struct Entry
    {
    public:
        Entry();

        void setValue(QVariant v);
        QVariant getValue() const;

    public:
        QString m_group;
        QString m_name;
        QString m_description;
        EntryType m_type;
      //  union
      //  {
        QColor *varColor;
            bool *varBool;
            int *varInt;
            double *varDouble;
            int64_t *varInt64;
            size_t *varMemSize;
            QString *varString;
            QStringList *varStringList;
    //    };
        QStringList m_enumList;
        QVariant m_defaultValue;
        bool m_userSettable;
    };

    void toIni(mqtutil::Ini *ini) const;
    void fromIni(mqtutil::Ini &ini);
    void restoreDefaults();

private:
    QString _entryToIniPath(const Entry &entry) const;

public:

    void addColor(QColor *var, QColor defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addBool(bool *var, bool defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addInt(int *var, int defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addString(QString*var, QString defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addDouble(double*var, double defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addEnum(int *var, int defaultValue, QStringList enumList, QString group, QString name, bool userSettable, QString description = "");
    void addInt64(int64_t *var, int64_t defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addMemSize(size_t *var, size_t defaultValue, QString group, QString name, bool userSettable, QString description = "");
    void addStringList(QStringList *var, QStringList defaultValue, QString group, QString name, bool userSettable, QString description = "");

public:
    Entry *addEntry(EntryType type, QString group, QString name, bool userSettable, QString description);


public:
    QVector <Entry*> m_entries;

};

#endif // SETTINGSSTORE_H
