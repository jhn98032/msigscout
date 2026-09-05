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

#include "eventtablemodel.h"


EventTableModel::EventTableModel(QObject* parent)
    : QAbstractTableModel(parent)
    ,m_session(nullptr)
{}

// Replace data vector
void EventTableModel::setSession(Session *session)
{
    beginResetModel();
    m_session = session;
    endResetModel();
}

QVariant EventTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case 0: return "Time";
        case 1: return "Encoder";
        case 2: return "Event";
        default: return QVariant();
        }
    }

    return QVariant();
}

ItemData*EventTableModel::getEvent(int rowNr)
{
    return m_data[rowNr];
}

int EventTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_data.size());
}

int EventTableModel::columnCount(const QModelIndex& parent ) const
{
    return parent.isValid() ? 0 : 3;
}

QVariant EventTableModel::data(const QModelIndex& index, int role ) const
{
    if (!index.isValid() || role != Qt::DisplayRole) return QVariant();

    const ItemData* item = m_data[index.row()];
    switch (index.column()) {
    case 0: return item->start.sampleTimeToString();
    case 1: return item->channelName;
    case 2: return item->event;
    default: return QVariant();
    }
}


void EventTableModel::clear()
{
    m_data.clear();
    m_decodeEventListCount.clear();
}


bool EventTableModel::update()
{
    Session *session = m_session;


    // Remove old items
    MTime startT = session->getFirstSampleT();
    // QTreeWidgetItem *root = decoderEventsWidget->invisibleRootItem();
    // QVector<QTreeWidgetItem *> toRemove;
    bool modified = false;
    for(int i = 0;i < m_data.size();i++)
    {
        ItemData *child = m_data.getFirst();
        MTime t = child->start;
        if(t < startT)
        {
            if(!modified)
                beginResetModel();
            modified = true;
            delete child;
            m_data.removeFirst();
        }
        else
            break;
    }


    // Loop through all decode channels
    QList<ItemData*> newItems;
    QVector<DecodeChannel *> channels = session->getDecodeChannels();

    for(int deIdx = 0;deIdx < channels.size();deIdx++)
    {
        DecodeChannel *deCh = channels[deIdx];


        for(int sectIdx = deCh->getSectionCount()-1;sectIdx >= 0;sectIdx--)
        {
            // Get the event
            int64_t startIdx;
            int64_t endIdx;
            QString text;
            deCh->getSection(sectIdx, &startIdx, &endIdx, &text);
            MTime start = MTime(startIdx, deCh->getSampleRate());
            MTime end = MTime(endIdx, deCh->getSampleRate());


            MTime oldT = MTime::fromSecondsInt(-1);
            if(m_decodeEventListCount.contains(deCh))
                oldT = m_decodeEventListCount[deCh];
            if(oldT < start)
            {

                // Filter it
                if(!m_decodeFilter.isEmpty())
                {
                    if(!text.contains(m_decodeFilter))
                        text.clear();
                }


                // Add it
                if(!text.isEmpty())
                {

                    // Create the columns describing the event
                    ItemData *item = new ItemData();
                    item->start  = (start);
                    item->channelName = deCh->getChannelName();
                    item->event = text;
                    item->end = end;

                    newItems.append(item);
                }
            }
            else
                break;

        }

        if(!newItems.isEmpty())
        {
            modified = true;

            // Sort ascending by time
            std::sort(newItems.begin(), newItems.end(), [](const ItemData* a, const ItemData* b) {
                return a->start < b->start;
            });

            //
            m_decodeEventListCount[deCh] = newItems.last()->start;
        }


    }

    // Add the new list
    for(ItemData *item : newItems)
        m_data.append(item);



    if(modified)
        endResetModel();

    return modified;
}


void EventTableModel::setFilter(QString filterText)
{
    if(m_decodeFilter == filterText)
        return;

    beginResetModel();

    m_decodeEventListCount.clear();
    m_decodeFilter = filterText;
    endResetModel();

}


