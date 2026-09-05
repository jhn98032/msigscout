#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QStringList>

#include "settingsstore.h"


class Settings : public QObject
{
    Q_OBJECT
private:
    explicit Settings(QObject *parent = nullptr);
public:

    static Settings &getSettings();

    int save(QString configFilename);
    int load(QString configFilename);

    void signalSettingsChanged();

    void fillInStorage(SettingsStore *store);

    QColor getChannelBackground(int idx);


signals:
    void settingsChanged();

public:
    QStringList m_recentFileList;
    bool m_enableCursor; // Highlight the samples under the mouse cursor
    QColor m_dotColor;
    QColor m_highColor;
    QColor m_lowColor;
    QColor m_bothColor;
    QColor m_analogColor;
    QColor m_gridColor;
    QColor m_backgroundColor;
    QColor m_markerAreaColor;
    QColor m_cursorColor;
    QColor m_markerColor1;
    QColor m_markerColor2;
    QColor m_channelSeperationLineColor;
    QVector<QColor> m_channelBgColors;
    QColor m_annotationColor;
    size_t m_maxMemory; // Maximum number of bytes to use for storing data.
    int m_maxRecentFiles;// Max number of files in the recent file list
    double m_wheelSpeed; // Speed factor of mouse wheel



};

#endif // SETTINGS_H
