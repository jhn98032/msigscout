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

#ifndef SIGNALVIEW_H
#define SIGNALVIEW_H

#include <QWidget>
#include <QTimer>
#include <QMenu>
#include <QSet>


#include "session.h"

class SignalView;

class SignalViewObject
{
public:

    virtual bool hitTest(QPoint pos) = 0;
    virtual void newMouseDrag(QPoint mousePos, QPoint change) = 0;
    virtual void paint(QPainter &painter) = 0;
    virtual void showDragCursor(){}

public:

    SignalView *m_view;


    friend class SignalView;
};


class SignalViewMarker : public SignalViewObject
{
public:
    SignalViewMarker(int markerNr);


    bool hitTest(QPoint pos);
    void newMouseDrag(QPoint mousePos, QPoint change);
    void paint(QPainter &painter);
    void showDragCursor();
    void moveTo(QPoint wndPos);


    QColor getColor();

    bool isEnabled() const { return m_enabled; }

public:

    bool m_enabled;
    MTime m_markerT; // Marker X position (in time)
    int m_markerNr;
    friend class SignalView;
};





class SignalView : public QWidget
{
    Q_OBJECT
public:
    struct ChannelSettings
    {
        double yScaleBox; // values between widget horizontel grid lines
        double yGridOrigo; // grid value of the upper pixel position (0=upper pixel is zero grid line, 1=upper pixel is first positive grid line)
        double yOrigo() const { return yGridOrigo*yScaleBox; }
        bool m_autoFitY;    // True if autofit should be used on this channel
        double m_lastAutoFitMaxY;   // The max y value the last time autofit was called
        double m_lastAutoFitMinY;   // The min y value the last time autofit was called
    };

public:
    explicit SignalView(QWidget *parent = nullptr);
    ~SignalView();

public:

    void setSession(Session *session);

    void onNewData();

    int getChannelOrigoY(int channelIdx);

    void resetOrigo();
    void resetZoom();
    void autoFit(AnalogChannel *anCh);
    void setFollow();
    void zoom(MTime startT, MTime endT);

    void enableMarker1(bool enable);
    void enableMarker2(bool enable);


    void queueUpdate();
    void resetDisplay();
    void autoSizeChannels();

protected:
    QPoint samplePosToViewPos(int channelIdx, int64_t sampleIdx, bool v);
    QPoint samplePosToViewPos(int channelIdx, int64_t sampleIdx, double v);
    void wndPosToSampleValue(int channelIdx, QPoint pos, int64_t *sampleIdx, double *v);
    void wndPosToSampleIdx(QPoint wndPos, int *channelIdx, int64_t *sampleIdx);
    int wndPosToChannelIdx(QPoint wndPos);
    MTime wndPosToTimeX(int x);
    int timeToWndPos(const MTime &t);
    int sampleDeltaWndPos(int channelIdx,int sample1Idx, int sample2Idx);


private:
    void drawChannelArrow(QPainter &painter, QString text, QColor color, QPoint pos);
    void drawPeriod(QPainter &painter, QRect rect, QString text, QColor = Qt::black);
    void callUpdate();
    void showPopupMenu(QPoint pos);

    int hitTestChannelBorder(QPoint mousePos);

    double getValuePerPixel(AnalogChannel *anCh);
    int getYGridCount(AnalogChannel *anCh);



    void drawMarker(QPainter &painter, int channelIdx, GenericChannel *gh, int channelOrigoY);
    void drawAnnotations(QPainter &painter);
    void drawHorzMeasure(QPainter &painter, QRect area);
    void drawTextWithBackground(QPainter &painter, QPoint pos,QString text, QBrush brush);
    void drawXgrid(QPainter &painter);

    void clearAnnotions();

    int getTotalChannelsHeight();
    int getChannelYPos(int channelIdx);

    void paintAnalogChannel(QPainter &painter, int channelOrigoY, int channelIdx, AnalogChannel *ach);
    void paintDecodeChannel(QPainter &painter, int channelOrigoY, int channelIdx, DecodeChannel *dh);
    void paintDigitalChannel(QPainter &painter, int channelOrigoY, int channelIdx, DigitalChannel *dh);

    ChannelSettings *getChannelConfig(AnalogChannel *anCh);

    void drawTextBox(QPainter &painter, QColor textColor, bool alignLeft, QPoint pos, QStringList textList);
    void paintChannel(QPainter &painter, int channelIdx, int y);
    void paintChannelBackground(QPainter &painter, int channelIdx, int y);



public:
    static QString sampleValueToString(AnalogChannel *anCh, double v, int precision);
    static QString sampleValueToString(bool v);

    int calcPrecision(AnalogChannel *anCh);


public:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override ;

    void keyReleaseEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event);

    void wheelEvent(QWheelEvent *event);

    void mouseDoubleClickEvent(QMouseEvent *event);


signals:
    void onCursorChanged(int channelIdx, int64_t sampleIdx);
    void onCycleHovering(int channelIdx, int64_t firstSampleIdx, int64_t middleSampleIdx, int64_t lastSampleIdx);
    void onMarkerMoved();

public slots:
    void onCrop();
    void onTrimLeft();
    void onTrimRight();
    void onSetChannelLabel();
    void onSettingsChanged();
    void onRemoveChannel();
    void onResetMarkers();


public:
    Session *m_session;
    QFont m_font;
    QFont m_boldFont;
    QPoint m_mouseDownPos;
    QPoint m_currentMousePos;
    enum {PANNING, ZOOMING, CHANNEL_RESIZE, CHANNEL_MOVE, NORMAL} m_mode;
    int m_borderIdx;        //!< The channel border that the user is currently moving (or -1 if none)
    QPoint m_zoomOrigo; //!< The first widget pixel position of the zoom rectangle
    MTime m_origoTime; //!< The time in seconds of the first pixel position.
    double m_scaleX;//!<   Scale factor for display. Time in seconds between widget pixels position.
    int m_channelOrigoY; //!< The y pixel offset of the first channel
    QTimer m_updateTimer; //!< Timer to restrict update() calls and thereby fps

    struct Annotation
    {
        enum {TOP_DELTA, BOTTOM_DELTA} type;
        int64_t startSampleIdx;
        int channelIdx;
        int64_t endSampleIdx;
        int yPos;
        QString text;
    };


    QVector <Annotation*>m_temporaryAnnotation;

    SignalViewMarker m_marker1;
    SignalViewMarker m_marker2;

    QVector<SignalViewObject*> m_objects;
    SignalViewObject* m_dragObject;

    QHash<AnalogChannel*, ChannelSettings> m_channelConfig;

    QVector<int> m_displayChannels; // The idx of the channels to show

    QMenu m_popupMenu;

    friend class SignalViewObject;
    friend class SignalViewMarker;

    MTime m_lastSampleT; //!< The time of the last sample that we know.
    int m_channelDownIdx; // The channel index that the left mouse was pressed down on
    int64_t m_cursorSampleIdx; //!< The sample that the mouse is over
};

#endif // SIGNALVIEW_H
