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

#include "settings.h"

#include "log.h"
#include <mqtutil/ini.h>

using namespace mqtutil;

QVector<QColor> defaultLightBackgrounds = {
    "#ECF7FD"
    ,"#F0F3FE"
    ,"#E8F7ED"
    ,"#FDF7E0"
    ,"#F6F4FE"
    ,"#E6FAFC"
    ,"#FBF0F6"
    ,"#E0F3EA"
    ,"#FFFAF4"
    ,"#DBDEE1"
    ,"#FEF2F3"
    ,"#F1F9E2"
};



Settings::Settings(QObject *parent)
    : QObject{parent}
{
    m_channelBgColors = defaultLightBackgrounds;


}


Settings &Settings::getSettings()
{
    static Settings cfg;
    return cfg;
}

void Settings::signalSettingsChanged()
{
    emit settingsChanged();
}

void Settings::fillInStorage(SettingsStore *store)
{
    store->addStringList(&m_recentFileList, QStringList(), "Misc", "Recent files", false);

    store->addBool(&m_enableCursor, true, "Misc", "Enable cursor", false, "Enable the cursor driven by the mouse");

    store->addColor(&m_dotColor, Qt::darkGray, "SignalView", "Dot color", true, "Sample dot color");
    store->addColor(&m_highColor, Qt::blue, "SignalView", "High level color", true, "Color for logic signal when it is high");
    store->addColor(&m_lowColor, Qt::green, "SignalView", "Low level color", true, "Color for logic signal when it is low");
    store->addColor(&m_bothColor, Qt::gray, "SignalView", "Both level color", true, "Color for logic signal when it is both high and low");

    store->addColor(&m_analogColor, Qt::black, "SignalView", "Analog color", true, "Color of the analog graph");

    store->addColor(&m_gridColor, QColor(200,200,200), "SignalView", "Grid color", true, "Color of the grid");

    store->addColor(&m_backgroundColor, QColor(230,230,230), "SignalView", "Background color", true, "Background color of the signal view");
    store->addColor(&m_markerAreaColor, m_backgroundColor.darker(10), "SignalView", "Marker area color", true, "Color for the area between the markers");

    store->addColor(&m_cursorColor, Qt::red, "SignalView", "Cursor color", true, "Color for the cursor");

    store->addColor(&m_markerColor1, Qt::red, "SignalView", "Marker1 color", true, "Color for the first marker");
    store->addColor(&m_markerColor2, Qt::blue, "SignalView", "Marker2 color", true, "Color for the second marker");

    store->addColor(&m_channelSeperationLineColor, Qt::darkGray, "SignalView", "Channel seperation line color", true, "Color for the vertical line seperating channels");

    for(int bgColorIdx = 0;bgColorIdx < m_channelBgColors.size();bgColorIdx++)
    {
        QColor defaultClr = defaultLightBackgrounds[bgColorIdx];
        QString fieldName = QString::asprintf("Signal background color %d", bgColorIdx);
        store->addColor(&m_channelBgColors[bgColorIdx], defaultClr, "SignalView/Background Colors", fieldName, true, "Background color for the signal view");

    }
    store->addColor(&m_annotationColor, Qt::gray, "SignalView", "Annotation color", true, "Color for the annotation arrows");

    store->addMemSize(&m_maxMemory, 1000*1024*1024, "Capture", "Max memory", true, "Max number of megabytes of memory to use for capture buffer");

    store->addInt(&m_maxRecentFiles, 10, "Misc", "Max number of recent files", true, "Max number of files in the recent file list");

    store->addDouble(&m_wheelSpeed, 1.0, "Misc", "Mouse wheel speed", true, "Speed factor of mouse wheel (1.0=normal, <1.0=slower >1.0=faster)");


}




/**
 * @brief Adds a filename to the list of recent opened files.
 */
void Settings::appendRecentFilename(QString fileName)
{
    // Remove duplicates, then place current file at the top of the list of recent files
    m_recentFileList.removeAll(fileName);
    m_recentFileList.prepend(fileName);


    // Make sure that the recent file list is not to long
    while (m_recentFileList.size() > m_maxRecentFiles)
    {
        m_recentFileList.removeLast();
    }
}



/**
* @brief Loads settings from a file
*/
int Settings::load(QString configFilename)
{
    SettingsStore store;
    fillInStorage(&store);
    store.restoreDefaults();

    Ini ini;
    if(ini.load(configFilename))
        return -1;

    store.fromIni(ini);
    return 0;
}



/**
* @brief Settings to a file
*/
int Settings::save(QString configFilename)
{
    Ini ini;


    SettingsStore store;
    fillInStorage(&store);

    store.toIni(&ini);

    return ini.save(configFilename);
}


QColor Settings::getChannelBackground(int idx)
{
    return m_channelBgColors[idx%m_channelBgColors.size()];
}


