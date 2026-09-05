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

#ifndef EVENTTABLEMODEL_H
#define EVENTTABLEMODEL_H

#include <QAbstractTableModel>
#include <session.h>
#include "circularbuffer.h"
#include "util.h"


struct ItemData {

    MTime start;
    MTime end;
    QString channelName;
    QString event;
};

class EventTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit EventTableModel(QObject* parent = nullptr);

    // Replace data vector
    void setSession(Session *session);

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;


    ItemData* getEvent(int rowNr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override ;


    int columnCount(const QModelIndex& parent = QModelIndex()) const override ;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    void setFilter(QString filterText);


    void clear();

    bool update();

private:
    CircularBuffer <ItemData*> m_data;
    Session *m_session;
    QHash <DecodeChannel *, MTime> m_decodeEventListCount;
    QString m_decodeFilter; // The filter active for the decode event list

};



#endif // EVENTTABLEMODEL_H
