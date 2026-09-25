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

//#define ENABLE_DEBUGMSG

#include "signalview.h"


#include <QPainter>
#include <QKeyEvent>
#include <QElapsedTimer>
#include <QInputDialog>

#include <cmath>


#include "log.h"
#include <mqtutil/mqtutil.h>

#include "config.h"
#include "util.h"
#include "scale.h"
#include "settings.h"



#define BORDER_LEFT     80
#define FIRST_CHANNEL_Y_POS  70
#define DIG_CHANNEL_MARGIN  15 // Distance between top of channel row and top of signal trace.
#define MINOR_GRID_STEPS 10




//
//#define MEASURE_PERF


SignalViewMarker::SignalViewMarker(int markerNr)
    : m_enabled(false)
    ,m_markerNr(markerNr)
{
}

void SignalViewMarker::showDragCursor()
{
    m_view->setCursor(Qt::SizeHorCursor);
}


bool SignalViewMarker::hitTest(QPoint pos)
{
    if(!m_enabled)
        return false;
    int x = m_view->timeToWndPos(m_markerT);
    if(abs(x-pos.x()) < MIN_HIT_DIST)
        return true;
    return false;
}


void SignalViewMarker::moveTo(QPoint wndPos)
{
    int channelIdx = 0;
    int64_t sampleIdx = 0;
    m_view->wndPosToSampleIdx(wndPos, &channelIdx, &sampleIdx);
    if(sampleIdx < 0 || channelIdx == -1)
    {
        wndPos.setY(m_view->m_channelOrigoY+FIRST_CHANNEL_Y_POS+1);
        m_view->wndPosToSampleIdx(wndPos, &channelIdx, &sampleIdx);
    }
    if(sampleIdx < 0 || channelIdx == -1)
        return;
    DigitalChannel *diCh = m_view->m_session->getDigitalChannel(channelIdx);
    AnalogChannel *anCh = m_view->m_session->getAnalogChannel(channelIdx);
    if(diCh)
        m_markerT = diCh->getSampleT(std::min(diCh->getLastValidIdx(),sampleIdx));
    else if(anCh)
        m_markerT = anCh->getSampleT(std::min(anCh->getLastValidIdx(),sampleIdx));

}


void SignalViewMarker::newMouseDrag(QPoint mousePos, QPoint change)
{
    Q_UNUSED(change);
    if(m_enabled)
    {

        moveTo(mousePos);
    }

}

QColor SignalViewMarker::getColor()
{
    Settings &cfg = Settings::getSettings();
    QColor color;
    if(m_markerNr == 1)
        color = cfg.m_markerColor1;
    else
        color = cfg.m_markerColor2;
    return color;
}


void SignalViewMarker::paint(QPainter &painter)
{
    if(m_enabled)
    {
        // Draw vertical cursor
        painter.setPen(getColor());
        int x = m_view->timeToWndPos(m_markerT);
        if(x > BORDER_LEFT)
            painter.drawLine(x, FIRST_CHANNEL_Y_POS, x, m_view->height());
    }

}


//-----------------------------------------------------------------------------------
//
//
//
//
//
//-----------------------------------------------------------------------------------





SignalView::SignalView(QWidget *parent)
    : QWidget{parent}
    ,m_session(nullptr)
    ,m_channelOrigoY(0)
    ,m_marker1(1)
    ,m_marker2(2)
    ,m_dragObject(nullptr)
    ,m_cursorSampleIdx(-1)
 {
    m_mode = NORMAL;
    m_scaleX = 1.0;
    m_borderIdx = -1;



    m_objects.append(&m_marker1);
    m_objects.append(&m_marker2);
    for(SignalViewObject *obj : m_objects)
    {
        obj->m_view = this;
    }


   // setFixedSize(800, 600);


    setFocusPolicy(Qt::StrongFocus);


    m_font = QFont("Arial",8);
    m_boldFont = QFont("Arial",8, QFont::ExtraBold);

    setFocus();
    setMouseTracking(true);
    connect(&m_updateTimer, &QTimer::timeout, this, &SignalView::callUpdate);

    m_updateTimer.setSingleShot(true);

    Settings &cfg = Settings::getSettings();
    connect(&cfg, &Settings::settingsChanged, this, &SignalView::onSettingsChanged);


}


void SignalView::onSettingsChanged()
{
    queueUpdate();
}




void SignalView::callUpdate()
{
    update();
}


void SignalView::queueUpdate()
{
    if(!m_updateTimer.isActive())
        m_updateTimer.start(25);
}



SignalView::~SignalView()
{
    clearAnnotions();
}


int SignalView::getChannelOrigoY(int channelIdx)
{
    int origoY = (m_channelOrigoY+FIRST_CHANNEL_Y_POS);
    for(int i = 0;i < m_displayChannels.size();i++)
    {
        int otherChannelIdx = m_displayChannels[i];
        if(channelIdx == otherChannelIdx)
            return origoY;
        origoY += m_session->getChannelHeight(otherChannelIdx);
    }
    return origoY;
}



void SignalView::setSession(Session *session)
{
    int w = width();
    if(m_session == nullptr)
    {
        // An entire screen represents three seconds of samples
        m_scaleX = 3.0/((double)w);
    }
    m_origoTime = MTime::fromSecondsDouble(-m_scaleX*w*0.05);

    m_session = session;

}


/**
 * @brief Draws a period with a text (for example decoded channels).
 */
void SignalView::drawPeriod(QPainter &painter, QRect rect, QString text, QColor color)
{
    QPoint points[7];

    if(rect.width() < 15)
    {
        painter.setPen(color);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect);
        return;
    }

    points[0].setX(rect.left());
    points[0].setY(rect.center().y());

    points[1].setX(rect.left()+5);
    points[1].setY(rect.top());

    points[2].setX(rect.right()-5);
    points[2].setY(rect.top());

    points[3].setX(rect.right());
    points[3].setY(rect.center().y());

    points[4].setX(rect.right()-5);
    points[4].setY(rect.bottom());

    points[5].setX(rect.left()+5);
    points[5].setY(rect.bottom());

    points[6].setX(rect.left());
    points[6].setY(rect.center().y());


    painter.setPen(color); //  Qt::darkGray);
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(points, sizeof(points)/sizeof(points[0]));

    //QFontMetrics metrics = painter.fontMetrics();

    painter.setFont(m_font);

    painter.setPen(Qt::black);


    painter.drawText(rect, Qt::AlignHCenter | Qt::AlignVCenter, text);

}



void SignalView::drawChannelArrow(QPainter &painter, QString text, QColor color, QPoint pos)
{
    QPoint points[5];
    int height = 15;
    int width = BORDER_LEFT-10;

    int pointyWidth = std::min((width*1)/3, height/2);

    pos.rx() -= width;
    pos.ry() -= height/2;

    points[0].setX(0);
    points[0].setY(0);

    points[1].setX(width-pointyWidth);
    points[1].setY(0);

    points[2].setX(width);
    points[2].setY(height/2);

    points[3].setX(width-pointyWidth);
    points[3].setY(height);

    points[4].setX(0);
    points[4].setY(height);

    for(int idx = 0;idx < 5;idx++)
    {
        points[idx].ry() += pos.y();
        points[idx].rx() += pos.x();
    }
    painter.setPen(Qt::darkGray);
    painter.setBrush(color);
    painter.drawPolygon(points, sizeof(points)/sizeof(points[0]));

    //QFontMetrics metrics = painter.fontMetrics();

    painter.setFont(m_font);

    painter.setPen(Qt::black);
    QRect rect(1,0,width-2,height);
    rect.translate(pos);
    painter.drawText(rect, Qt::AlignLeft | Qt::AlignVCenter, text);
}





/**
 * @brief Returns the distance in widget pixels between two samples.
 * @return Distance in pixels
 */
int SignalView::sampleDeltaWndPos(int channelIdx,int sample1Idx, int sample2Idx)
{
    QPoint pos1 = samplePosToViewPos(channelIdx, sample1Idx, true);
    QPoint pos2 = samplePosToViewPos(channelIdx, sample2Idx, true);
    return abs(pos1.x() - pos2.x());
}



QPoint SignalView::samplePosToViewPos(int channelIdx, int64_t sampleIdx, bool v)
{
    const int signalYMargin = DIG_CHANNEL_MARGIN;
    DigitalChannel *diCh = m_session->getDigitalChannel(channelIdx);
    assert(m_session->isDigitalChannel(channelIdx));

    MTime t = diCh->getSampleT(sampleIdx) - m_origoTime;
    int x = t.divideToInt(m_scaleX);

    x += BORDER_LEFT;

    int y = 0;
    if(v)
        y += signalYMargin;
    else
        y += (m_session->getChannelHeight(channelIdx)-signalYMargin);

    return QPoint(x,y);
}


/**
 * @brief Returns the number of y-grid lines to display
 */
int SignalView::getYGridCount(AnalogChannel *anCh)
{
    int cnt =  anCh->getChannelHeight() / 40;
    return cnt;
}


double SignalView::getValuePerPixel(AnalogChannel *anCh)
{
    ChannelSettings *chanCfg = getChannelConfig(anCh);

    double gridHeight = anCh->getChannelHeight() / (double)(getYGridCount(anCh));
    return chanCfg->yScaleBox / gridHeight;
}


void SignalView::wndPosToSampleValue(int channelIdx, QPoint pos, int64_t *sampleIdx, double *v)
{
    AnalogChannel *anCh = m_session->getAnalogChannel(channelIdx);
    assert(anCh != nullptr);

    ChannelSettings *chanCfg = getChannelConfig(anCh);

    int y = pos.y();

    MTime t = wndPosToTimeX(pos.x());

    MTime sampleT = t + m_origoTime;


    *sampleIdx = anCh->getSampleIndexAtTime(sampleT);


    int yoffset = y - (getChannelOrigoY(channelIdx));

    *v =  (chanCfg->yOrigo()-yoffset*getValuePerPixel(anCh));


}


QPoint SignalView::samplePosToViewPos(int channelIdx, int64_t sampleIdx, double v)
{
    AnalogChannel *anCh = m_session->getAnalogChannel(channelIdx);
    assert(anCh != nullptr);

    ChannelSettings *chanCfg = getChannelConfig(anCh);

    // Calculate x
    MTime t = anCh->getSampleT(sampleIdx) - m_origoTime;
    int x = t.divideToInt(m_scaleX);
    x += BORDER_LEFT;

    // Calculate y pixel position
    int y = 0;

    //double p = (v-anCh->getMinY()) / (anCh->getMaxY()-anCh->getMinY());
    //y += ((double)(m_session->getChannelHeight(channelIdx)-2*signalYMargin)*p);
    y -= (v-chanCfg->yOrigo())/getValuePerPixel(anCh);

    return QPoint(x,y);
}


/**
 * @brief Returns the time for a specific x-pixel position in the widget.
 */
MTime SignalView::wndPosToTimeX(int x)
{
    MTime t;

    x -= BORDER_LEFT;
    t = MTime::fromSecondsDouble(x*m_scaleX);
    t += m_origoTime;
    return t;
}

/**
 * @brief Returns the widget X position for a specific time.
 */
int SignalView::timeToWndPos(const MTime &t)
{
    int x = (t-m_origoTime).divideToInt(m_scaleX);
    x += BORDER_LEFT;
    return x;
}



/**
 * @brief Returns the channel in a specific widget pixel coordinate
 * @return The index of the channel or -1 if no channel is drawn on the specific pixel cordinate.
*/
int SignalView::wndPosToChannelIdx(QPoint wndPos)
{
    int channelIdx = -1;
    wndPosToSampleIdx(wndPos, &channelIdx, nullptr);
    return channelIdx;
}



/**
 * @brief Returns the sample index of a widget coordinate
 */
void SignalView::wndPosToSampleIdx(QPoint wndPos, int *channelIdx, int64_t *sampleIdx)
{
    int y = (int)wndPos.y()-(m_channelOrigoY+FIRST_CHANNEL_Y_POS);

    // Which channel?
    int chIdx = -1;
    if(0 <= y)
    {
        for(int i = 0;chIdx == -1 && i < m_displayChannels.size();i++)
        {
            int otherChannelIdx = m_displayChannels[i];
            int channelHeight = m_session->getChannelHeight(otherChannelIdx);
            if(y < channelHeight)
            {
                chIdx = otherChannelIdx;
                break;
            }
            else
                y -= channelHeight;
        }

        if(chIdx >= m_session->getChannelCount())
            chIdx = -1;
    }

    // Which sample?
    int64_t foundSampleIdx = -1;
    if(chIdx != -1 && (m_session->isDigitalChannel(chIdx) || m_session->isAnalogChannel(chIdx)))
    {
        int x = wndPos.x();
        MTime t = MTime::fromSecondsDouble((double)(x-BORDER_LEFT)*m_scaleX);
        t += m_origoTime;
        DigitalChannel *diCh = m_session->getDigitalChannel(chIdx);
        if(diCh)
            foundSampleIdx = diCh->getSampleIndexAtTime(t);
        AnalogChannel *anCh = m_session->getAnalogChannel(chIdx);
        if(anCh)
            foundSampleIdx = anCh->getSampleIndexAtTime(t);
    }

    // Return the data
    if(channelIdx)
        *channelIdx = chIdx;
    if(sampleIdx)
        *sampleIdx = foundSampleIdx;
}


void SignalView::drawHorzMeasure(QPainter &painter, QRect area)
{

    QPoint pos1;
    pos1.setX(area.topLeft().x());
    pos1.setY(area.topLeft().y() + area.height()/2);
    QPoint pos2 = pos1;
    pos2.setX(area.topRight().x());
    painter.drawLine(pos1, pos2);


    // Start arrow
    QPoint points[4];
    points[0].setX(pos1.x());
    points[0].setY(pos1.y());
    points[1].setX(pos1.x()+4);
    points[1].setY(pos1.y()-3);
    points[2].setX(pos1.x()+4);
    points[2].setY(pos1.y()+3);
    points[3] = points[0];
    painter.drawPolygon(points, 4);

    // end arrow
    points[0].setX(pos2.x());
    points[0].setY(pos2.y());
    points[1].setX(pos2.x()-4);
    points[1].setY(pos2.y()-3);
    points[2].setX(pos2.x()-4);
    points[2].setY(pos2.y()+3);
    points[3] = points[0];
    painter.drawPolygon(points, 4);

    // Start vert line
    painter.drawLine(area.topLeft(), area.bottomLeft());
    // End vert line
    painter.drawLine(area.topRight(), area.bottomRight());


}

void SignalView::drawTextWithBackground(QPainter &painter, QPoint pos,QString text, QBrush brush)
{
    QFontMetrics fm = fontMetrics();

    QRect rect = fm.boundingRect(text);
    rect.moveTo(pos.x(), pos.y()-fm.ascent());
    painter.fillRect(rect, brush);
    painter.drawText(pos, text);
}


/**
 * @brief Returns the total height in pixels of all channels
 */
int SignalView::getTotalChannelsHeight()
{
    int totalHeight = 0;
    for(int i = 0;i <  m_displayChannels.size();i++)
    {
        int channelIdx = m_displayChannels[i];
        GenericChannel *gh = m_session->getGenericChannel(channelIdx);
        int channelHeight = gh->getChannelHeight();
        totalHeight += channelHeight;

    }
    return totalHeight;
}




void SignalView::drawXgrid(QPainter &painter)
{
    Settings &cfg = Settings::getSettings();
    double optimalTimePerDiv = m_scaleX*200.0;
    MTime gridDeltaX = MTime::fromSecondsDouble(scopeScale(findScale(optimalTimePerDiv)));
    MTime lastVisibleT = wndPosToTimeX(width()) + gridDeltaX;
    MTime firstVisibleT = wndPosToTimeX(BORDER_LEFT)-gridDeltaX;

    int precision = 1;
    if (gridDeltaX < MTime::fromSecondsInt(1)) {
        precision = (int)ceil(-log10(gridDeltaX.toSeconds()));
    }


    painter.save();
    painter.setClipRect(QRect(QPoint(BORDER_LEFT,0), QPoint(width(), height())));
    QList <MTime>gridList;
    MTime firstGridPostT = firstVisibleT.roundUsing(gridDeltaX);

    // Get a list of grid positions
    for(MTime gridPosT = -gridDeltaX; firstGridPostT <= gridPosT;gridPosT-=gridDeltaX)
    {
        gridList.append(gridPosT);
    }
    MTime secondStart;
    if(secondStart < firstGridPostT)
        secondStart = firstGridPostT;
    for(MTime gridPosT = secondStart;gridPosT < lastVisibleT;gridPosT+=gridDeltaX)
    {
        gridList.append(gridPosT);
    }
    //std::sort(gridList.begin(), gridList.end());
    assert(gridList.size() < 400);

    for(MTime gridPosT : gridList)
    {
        painter.setPen(Qt::black);
        int x = timeToWndPos(gridPosT);
        QFontMetrics metrics = painter.fontMetrics();
        QString label;
        label = gridPosT.toDeltaTimeString(precision);
        painter.drawText(x-metrics.horizontalAdvance(label)/2, FIRST_CHANNEL_Y_POS-40, label);
        painter.drawLine(x,FIRST_CHANNEL_Y_POS-2,x,FIRST_CHANNEL_Y_POS-30);

        // Draw minor grid line
        for(int step = 1;step < MINOR_GRID_STEPS;step++)
        {
            MTime minorOffset = MTime::fromSecondsDouble(step*gridDeltaX.toSeconds() / MINOR_GRID_STEPS);
            int minorX = timeToWndPos(gridPosT+minorOffset);
            if(step == 5)
                painter.drawLine(minorX,FIRST_CHANNEL_Y_POS-2,minorX,FIRST_CHANNEL_Y_POS-20);
            else
                painter.drawLine(minorX,FIRST_CHANNEL_Y_POS-2,minorX,FIRST_CHANNEL_Y_POS-10);
        }



        // Draw major grid line
        painter.setPen(cfg.m_gridColor);
        painter.drawLine(x,FIRST_CHANNEL_Y_POS,x,height());

    }
    painter.setPen(Qt::black);
    painter.drawLine(0,FIRST_CHANNEL_Y_POS-1,width(),FIRST_CHANNEL_Y_POS-1);
    painter.restore();

}


void SignalView::paintDigitalChannel(QPainter &painter, int channelOrigoY, int channelIdx, DigitalChannel *ch)
{
    Settings &cfg = Settings::getSettings();

    // Draw one or more samples on each pixel?
    if((1.0/m_session->getSampleRate(channelIdx)) < m_scaleX)
    {
        int y = channelOrigoY;
        int signalYMargin = DIG_CHANNEL_MARGIN;
        int highY = y+signalYMargin;
        int lowY = y+(m_session->getChannelHeight(channelIdx)-signalYMargin);


        SigState prevV = None;
        QPoint prevPos;
        for(int x = BORDER_LEFT;x < width();x++)
        {
            MTime firstSampleT = MTime::fromSecondsDouble((double)(x-BORDER_LEFT)*m_scaleX) + m_origoTime;
            int64_t firstSampleIdx = ch->getSampleIndexAtTime(firstSampleT);
            MTime lastSampleT = MTime::fromSecondsDouble((double)((x+1)-BORDER_LEFT)*m_scaleX) + m_origoTime;
            int64_t lastSampleIdx = ch->getSampleIndexAtTime(lastSampleT)-1;
            if(lastSampleIdx < ch->getFirstValidIdx())
                continue;
            lastSampleIdx = std::min(lastSampleIdx, ch->getLastValidIdx());
            firstSampleIdx = std::max(firstSampleIdx, ch->getFirstValidIdx());
            if(firstSampleIdx > lastSampleIdx)
                break;

            // Get the state to draw for the current pixel
            SigState thisState = ch->getSample(firstSampleIdx, lastSampleIdx);

            //int y = samplePosToViewPos(channelIdx, firstSampleIdx, thisState == High ? true : false).y();
            //y += channelOrigoY;
            QPoint p(x, thisState == High ? highY : lowY);

            if(prevV == None)
                prevPos = p;

            if(prevV != thisState)
            {
                painter.setPen(cfg.m_bothColor);
                painter.drawLine(p.x(), prevPos.y(), p.x(), p.y());


                if(thisState == Both)
                {
                    painter.setPen(cfg.m_bothColor);
                    painter.drawLine(p.x(), lowY, p.x(), highY);
                }
                else
                {
                    if(thisState == High)
                        painter.setPen(cfg.m_highColor);
                    else
                        painter.setPen(cfg.m_lowColor);
                    painter.drawPoint(p);
                }
            }
            else
            {
                if(thisState == Both)
                    painter.drawLine(p.x(), lowY, p.x(), highY);
                else
                    painter.drawPoint(p);
            }





            prevV = thisState;
            prevPos = p;

        }



    }
    else    // ... or one or more pixels between each samples
    {

        bool drawDots = false;
        if((1.0/m_session->getSampleRate(channelIdx))/(SAMPLE_DOT_WIDTH+4) > m_scaleX)
            drawDots = true;

        // Calculate the first and last sample index to start to draw
        int64_t startSampleIdx = ch->getSampleIndexAtTime(wndPosToTimeX(BORDER_LEFT))-2;
        int64_t endSampleIdx = ch->getSampleIndexAtTime(wndPosToTimeX(width()))+2;
        endSampleIdx = std::min(endSampleIdx, ch->getLastValidIdx());

        startSampleIdx -= 10;
        startSampleIdx = std::max(startSampleIdx, ch->getFirstValidIdx());


        QPoint prevPos;
        char prevV = -1;
        for(int64_t sampleIdx = startSampleIdx;sampleIdx <= endSampleIdx;sampleIdx++)
        {
            bool v = ch->getSample(sampleIdx);

            QPoint p = samplePosToViewPos(channelIdx, sampleIdx, v);
            p.setY(p.y() + channelOrigoY);
            if(sampleIdx == 0)
            {
            }
            else
            {
                if(prevV)
                    painter.setPen(cfg.m_highColor);
                else
                    painter.setPen(cfg.m_lowColor);


                painter.drawLine(prevPos.x()+1, prevPos.y(), p.x(),prevPos.y());
                if(p.y() != prevPos.y())
                {
                    painter.setPen(cfg.m_bothColor);
                    painter.drawLine(p.x(), prevPos.y(), p.x(),p.y());
                }

                // Draw dot around the sample
                if(drawDots)
                {

                    painter.setPen(cfg.m_dotColor);
                    painter.setBrush(cfg.m_dotColor);

                    painter.drawPie(prevPos.x()-SAMPLE_DOT_WIDTH/2,
                                    prevPos.y()-SAMPLE_DOT_WIDTH/2, SAMPLE_DOT_WIDTH,SAMPLE_DOT_WIDTH,0,5760);
                }

            }

            prevV = v;
            prevPos = p;
        }

        // Draw last dot
        if(drawDots)
        {
            painter.setPen(cfg.m_dotColor);
            painter.setBrush(cfg.m_dotColor);
            painter.drawPie(prevPos.x()-SAMPLE_DOT_WIDTH/2,
                            prevPos.y()-SAMPLE_DOT_WIDTH/2, SAMPLE_DOT_WIDTH,SAMPLE_DOT_WIDTH,0,5760);
        }
    }


    // Draw cursor sample
    if(ch->getFirstValidIdx() <= m_cursorSampleIdx && m_cursorSampleIdx <= ch->getLastValidIdx() && cfg.m_enableCursor)
    {
        bool selVal;
        selVal = ch->getSample(m_cursorSampleIdx);
        QPoint p2 = samplePosToViewPos(channelIdx, m_cursorSampleIdx, selVal);
        p2.setY(p2.y() + getChannelOrigoY(channelIdx));
        QRect selRect;
        selRect = QRect(p2.x(), p2.y(), 0,0);
        selRect.adjust(-3,-3,3,3);
        painter.setPen(cfg.m_cursorColor);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(selRect);
    }

}



void SignalView::paintDecodeChannel(QPainter &painter, int channelOrigoY, int channelIdx, DecodeChannel *dh)
{
    Q_UNUSED(channelIdx);

    int startIdx = std::max(dh->findSectionByTime(wndPosToTimeX(0))-2, 0);
    int endIdx = std::min(dh->findSectionByTime(wndPosToTimeX(width()-1))+2, dh->getSectionCount()-1);
    int lastX = -1;
    const int topY = channelOrigoY+10;
    const int bottomY = channelOrigoY+(dh->getChannelHeight()-1)-10;
    const int midY = (bottomY+topY)/2;
    for(int sIdx = startIdx;sIdx <= endIdx;sIdx++)
    {
        MTime start,end;


#ifdef ENABLE_DEBUGMSG
        QString text2;
        dh->getSection(sIdx, &start, &end, &text2);
        debugMsg("Sec %d -> start:%d (%f) end:%d (%f) text:'%s'", sIdx, timeToWndPos(start), start, timeToWndPos(end), end, qPrintable(text2));
#else
        dh->getSectionTime(sIdx, &start, &end);
#endif

        int endX = timeToWndPos(end);
        if(lastX != endX || lastX == -1)
        {
            int startX = timeToWndPos(start);

            QString text;
            dh->getSectionTime(sIdx, &start, &end, &text);

            if(text.isEmpty())
            {
                painter.setPen(Qt::gray);
                painter.drawLine(QPoint(startX, midY), QPoint(endX, midY));
            }
            else
            {
                drawPeriod(painter, QRect(QPoint(startX, topY), QPoint(endX, bottomY)), text);

                lastX = endX;

            }
        }
    }
}


void SignalView::paintAnalogChannel(QPainter &painter, int channelOrigoY, int channelIdx, AnalogChannel *anCh)
{
    Settings &cfg = Settings::getSettings();
    ChannelSettings *chanCfg = getChannelConfig(anCh);

    painter.save();

    int yOrigo = channelOrigoY;
    QRect clipRect = QRect(
                        QPoint(BORDER_LEFT,std::max(FIRST_CHANNEL_Y_POS, yOrigo+1)),
                        QPoint(width(), yOrigo+anCh->getChannelHeight()-2));
    painter.setClipRect(clipRect);



    painter.setPen(cfg.m_gridColor);

    // Draw vertical grid
    const int firstGridNr = floor(chanCfg->yGridOrigo);
    for(int gridNr = firstGridNr;;gridNr--)
    {
        double pixPerGridLine = anCh->getChannelHeight() / (double)getYGridCount(anCh);
        int y = pixPerGridLine * (chanCfg->yGridOrigo - (double)gridNr);
        //y = y * pixPerGridLine;
        //int y = yOrigo + ((i+1) * anCh->getChannelHeight()) / (getYGridCount(anCh));
        if(y >= anCh->getChannelHeight())
            break;
        y += channelOrigoY;
        if(gridNr == 0)
        {
            painter.setPen(cfg.m_gridColor.darker(150));
            painter.drawLine(0,y,width()-1,y);
        }
        else
        {
            painter.setPen(QPen(cfg.m_gridColor, 1, Qt::DashLine));
            painter.drawLine(0,y,width()-1,y);
        }
    }


    painter.setPen(cfg.m_analogColor);


    // Draw one or more samples on each pixel?
    if((1.0/anCh->getSampleRate()) < m_scaleX)
    {
        QPoint prevPos;
        for(int x = BORDER_LEFT;x < width();x++)
        {
            MTime firstSampleT = MTime::fromSecondsDouble((double)(x-BORDER_LEFT)*m_scaleX) + m_origoTime;
            int64_t firstSampleIdx = anCh->getSampleIndexAtTime(firstSampleT);
            MTime lastSampleT = MTime::fromSecondsDouble((double)((x+1)-BORDER_LEFT)*m_scaleX) + m_origoTime;
            int64_t lastSampleIdx = anCh->getSampleIndexAtTime(lastSampleT);
            if(lastSampleIdx < 0)
                continue;
            lastSampleIdx = std::min(lastSampleIdx, anCh->getLastValidIdx());
            firstSampleIdx = std::max(firstSampleIdx, (int64_t)anCh->getFirstValidIdx());
            if(firstSampleIdx > lastSampleIdx)
                break;

            // Get the state to draw for the current pixel
            float minV, maxV;
            anCh->getSample(firstSampleIdx, lastSampleIdx, &minV, &maxV);

            QPoint p1 = samplePosToViewPos(channelIdx, firstSampleIdx, minV);
            QPoint p2 = samplePosToViewPos(channelIdx, firstSampleIdx, maxV);

            painter.drawLine(p1.x(), p1.y()+channelOrigoY, p2.x(), p2.y()+channelOrigoY);



        }
    }
    else
    {
        bool drawDots = false;
        if((1.0/anCh->getSampleRate())/(SAMPLE_DOT_WIDTH+4) > m_scaleX)
            drawDots = true;

        // Calculate the first and last sample index to start to draw
        int64_t startSampleIdx = anCh->getSampleIndexAtTime(wndPosToTimeX(BORDER_LEFT))-2;
        int64_t endSampleIdx = anCh->getSampleIndexAtTime(wndPosToTimeX(width()))+2;
        endSampleIdx = std::min(endSampleIdx, (int64_t)anCh->getLastValidIdx());

        startSampleIdx -= 10;
        if(startSampleIdx < 0)
            startSampleIdx = 0;

        // Draw lines connecting samples
        QPoint prevPos;
        painter.setPen(cfg.m_analogColor);
        QPolygon lineList;
        for(int64_t sampleIdx = startSampleIdx;sampleIdx <= endSampleIdx;sampleIdx++)
        {
            float v = anCh->getSample(sampleIdx);
            QPoint p = samplePosToViewPos(channelIdx, sampleIdx, v);
            lineList += p + QPoint(0,channelOrigoY);
        }
        painter.drawPolyline(lineList);



        // Draw dot around the samples?
        if(drawDots)
        {
            painter.setPen(cfg.m_dotColor);
            painter.setBrush(cfg.m_dotColor);
            for(int64_t sampleIdx = startSampleIdx;sampleIdx <= endSampleIdx;sampleIdx++)
            {
                float v = anCh->getSample(sampleIdx);

                QPoint p = samplePosToViewPos(channelIdx, sampleIdx, v);

                painter.drawPie(p.x()-SAMPLE_DOT_WIDTH/2,
                                p.y()-SAMPLE_DOT_WIDTH/2 + channelOrigoY,
                                SAMPLE_DOT_WIDTH,SAMPLE_DOT_WIDTH,0,5760);

            }
        }

    }

    // Draw vertical grid
    for(int gridNr = firstGridNr;;gridNr--)
    {
        double pixPerGridLine = anCh->getChannelHeight() / (double)getYGridCount(anCh);
        int y = pixPerGridLine * (chanCfg->yGridOrigo - (double)gridNr);
        //y = y * pixPerGridLine;
        //int y = yOrigo + ((i+1) * anCh->getChannelHeight()) / (getYGridCount(anCh));
        if(y >= anCh->getChannelHeight())
            break;
        y += channelOrigoY;

        // Draw the grid y value
        painter.setPen(Qt::black);
        QPoint pos(BORDER_LEFT+5, y);
        QFontMetrics fm = fontMetrics();
        pos += QPoint(0, fm.ascent()/2);
        QString text = sampleValueToString(anCh, gridNr*chanCfg->yScaleBox, calcPrecision(anCh));

        drawTextWithBackground(painter, pos, text, QBrush(cfg.getChannelBackground(channelIdx)));

        //painter.drawText(pos, text);

    }



    // Draw cursor sample
    if(anCh->getFirstValidIdx() <= m_cursorSampleIdx && m_cursorSampleIdx <= anCh->getLastValidIdx() && cfg.m_enableCursor)
    {
        double selVal;
        selVal = anCh->getSample(m_cursorSampleIdx);
        QPoint p2 = samplePosToViewPos(channelIdx, m_cursorSampleIdx, selVal);
        QRect selRect;
        selRect = QRect(p2.x(), p2.y()+channelOrigoY, 0,0);
        selRect.adjust(-3,-3,3,3);
        painter.setPen(cfg.m_cursorColor);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(selRect);
    }

    painter.restore();

}



/**
 * @brief Create text describing a y-value.
 * @param v          The value to convert.
 * @param precision  The exact number of digits to appear after the decimal point character).
 */
QString SignalView::sampleValueToString(AnalogChannel *anCh, double v,int precision)
{
    QString text = QString::asprintf("%.*f", precision, v);
    int zeros = 0;
    for(int i = text.length()-1;i >= 0;i--)
    {
        if(text[i] == "0")
            zeros++;
        else
            break;
    }
    if(zeros > 0)
        text.chop(zeros);
    if(text.endsWith('.'))
        text.chop(1);
    text = insertDividersInString(text);
    text += anCh->getUnit();
    return text;
}





QString SignalView::sampleValueToString(bool v)
{
    return v ? "H" : "L";
}



/**
 * @brief Calculate a suitable precision to use when converting y-value to text.
 * @param anCh      The analog channel to get values from.
 * @return A precision (the exact number of digits to appear after the decimal point character).
 */
int SignalView::calcPrecision(AnalogChannel *anCh)
{
    const ChannelSettings *chanCfg = getChannelConfig(anCh);
    double yRange = (chanCfg->yScaleBox * getYGridCount(anCh));
    yRange /= anCh->getChannelHeight();
    int precision = 0;
    if (yRange < 1.0)
    {
        precision = (int)ceil(-log10(yRange));
    }
    precision += 1;
    return precision;
}



void SignalView::paintChannelBackground(QPainter &painter, int channelIdx, int channelOrigoY)
{
    Settings &cfg = Settings::getSettings();
    GenericChannel *gh = m_session->getGenericChannel(channelIdx);
    int channelHeight = gh->getChannelHeight();
    QString name = m_session->getChannelName(channelIdx);

    // Draw background
    painter.setPen(Qt::NoPen);
    painter.setBrush(cfg.m_backgroundColor);
    painter.drawRect(QRect(QPoint(0,channelOrigoY), QPoint(BORDER_LEFT-1, channelOrigoY+channelHeight)));
    painter.setBrush(cfg.getChannelBackground(channelIdx));
    painter.drawRect(QRect(QPoint(BORDER_LEFT,channelOrigoY), QPoint(width(), channelOrigoY+channelHeight)));
}


void SignalView::paintChannel(QPainter &painter, int channelIdx, int channelOrigoY)
{
    Settings &cfg = Settings::getSettings();
    GenericChannel *gh = m_session->getGenericChannel(channelIdx);
    int channelHeight = gh->getChannelHeight();
    QString name = m_session->getChannelName(channelIdx);

    painter.setRenderHint(QPainter::Antialiasing, false);


    // Draw borders
    painter.setPen(Qt::black);
    painter.drawLine(QPoint(BORDER_LEFT-1,channelOrigoY),QPoint(BORDER_LEFT-1,channelOrigoY+channelHeight));

    painter.setRenderHint(QPainter::Antialiasing);


    // Draw vertical channel seperator line
    painter.setBrush(cfg.m_backgroundColor);
    painter.setPen(QPen(cfg.m_channelSeperationLineColor, 1));
    if(channelIdx != 0)
        painter.drawLine(QPointF(0,channelOrigoY),QPointF(width(),channelOrigoY));
    painter.drawLine(QPointF(0,channelOrigoY+channelHeight),QPointF(width(),channelOrigoY+channelHeight));


    // Draw channel name
    painter.setFont(m_font);
    painter.setPen(Qt::black);
    QRect textRect(2,channelOrigoY+2,width()-2,channelHeight);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignTop, name);
    //drawChannelArrow(painter, name, Qt::red, QPoint(BORDER_LEFT, channelOrigoY + channelHeight/2));

    // Draw channel label
    textRect = QRect(2,channelOrigoY+1*channelHeight/4,width()-2,channelHeight/4);
    painter.setFont(m_boldFont);
    QString label = m_session->getChannelLabel(channelIdx);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, label);



    // Draw cursor value
    DigitalChannel *diCh = gh->getDigitalChannel();
    AnalogChannel *anCh = gh->getAnalogChannel();
    painter.setFont(m_font);
    if(cfg.m_enableCursor && (diCh || anCh))
    {
        QString text;
        textRect = QRect(2,channelOrigoY+1,BORDER_LEFT-4,channelHeight-1);
        if(diCh)
        {
            if(diCh->getFirstValidIdx() <= m_cursorSampleIdx && m_cursorSampleIdx <= diCh->getLastValidIdx())
                text = sampleValueToString(diCh->getSample(m_cursorSampleIdx));
        }
        if(anCh)
        {
            if(anCh->getFirstValidIdx() <= m_cursorSampleIdx && m_cursorSampleIdx <= anCh->getLastValidIdx())
                text = sampleValueToString(anCh, anCh->getSample(m_cursorSampleIdx), calcPrecision(anCh));
        }
        if(!text.isEmpty())
        {
            painter.setPen(cfg.m_cursorColor);

#ifdef DISPLAY_VALUE_NEXT_TO_SAMPLE
            QPoint pos;
            if(diCh)
            {
                bool thisState = diCh->getSample(m_cursorSampleIdx);
                pos = samplePosToViewPos(channelIdx, m_cursorSampleIdx, thisState);

            }
            else if(anCh)
            {
                double thisState = anCh->getSample(m_cursorSampleIdx);
                pos = samplePosToViewPos(channelIdx, m_cursorSampleIdx, thisState);
            }
            pos += QPoint(0, channelOrigoY);
            pos -= QPoint(10, -10);
            drawTextWithBackground(painter, pos, text, QBrush(cfg.getChannelBackground(channelIdx)));
#else
            painter.drawText(textRect, Qt::AlignLeft | Qt::AlignBottom, text);
#endif
        }
    }

    // Draw y scale
    if(anCh)
    {
        textRect = QRect(2,channelOrigoY+2*channelHeight/4,width()-2,channelHeight/4);
        painter.setPen(Qt::black);

        ChannelSettings *chanCfg = getChannelConfig(anCh);
        QString label = QString::asprintf("%g%s/grid", chanCfg->yScaleBox, qPrintable(anCh->getUnit()));
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, label);

    }

    // Draw signal
    painter.save();
    painter.setPen(Qt::red);
    painter.setClipRect(QRect(QPoint(BORDER_LEFT,FIRST_CHANNEL_Y_POS), QPoint(width(), height())));

    if(diCh)
        paintDigitalChannel(painter, channelOrigoY, channelIdx, diCh);
    else
    {
        DecodeChannel *dh = m_session->getDecodedChannel(channelIdx);
        if(dh)
            paintDecodeChannel(painter, channelOrigoY, channelIdx, dh);
        else
        {
            AnalogChannel *anCh = m_session->getAnalogChannel(channelIdx);
            if(anCh)
                paintAnalogChannel(painter, channelOrigoY, channelIdx, anCh);
        }
    }


    // Draw marker values
    painter.setFont(m_font);
    if(diCh || anCh)
    {
        drawMarker(painter, channelIdx, gh, channelOrigoY);
    }
    painter.restore();

}


void SignalView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    Settings &cfg = Settings::getSettings();

#ifdef MEASURE_PERF
    QElapsedTimer dbgDrawTimer;
    dbgDrawTimer.start();
#endif

    QPainter painter(this);

    // Draw Background
    painter.fillRect(QRect(0,0, width(), FIRST_CHANNEL_Y_POS), cfg.m_backgroundColor);


    // Draw channel backgrounds
    int channelOrigoY = m_channelOrigoY+FIRST_CHANNEL_Y_POS;
    for(int i2 = 0;i2 <  m_displayChannels.size();i2++)
    {
        int channelIdx = m_displayChannels[i2];
        GenericChannel *gh = m_session->getGenericChannel(channelIdx);
        int channelHeight = gh->getChannelHeight();

        if(m_mode == CHANNEL_MOVE)
        {
            if(channelIdx != m_channelDownIdx)
                paintChannelBackground(painter, channelIdx, channelOrigoY);
        }
        else
            paintChannelBackground(painter, channelIdx, channelOrigoY);
        channelOrigoY += channelHeight;
    }

    // Draw background below the signals
    painter.setBrush(cfg.m_backgroundColor);
    painter.setPen(Qt::NoPen);
    painter.drawRect(QRect(QPoint(BORDER_LEFT,channelOrigoY), QPoint(width(), height())));

    // Draw x grid
    drawXgrid(painter);

    // Draw borders
    painter.setPen(Qt::black);
    painter.drawLine(QPoint(0,FIRST_CHANNEL_Y_POS-1),QPoint(width(),FIRST_CHANNEL_Y_POS-1));
    painter.drawLine(QPoint(BORDER_LEFT-1,FIRST_CHANNEL_Y_POS),QPoint(BORDER_LEFT-1,height()-1));


    // Draw marker area
    painter.setClipRect(QRect(QPoint(BORDER_LEFT+1,FIRST_CHANNEL_Y_POS), QPoint(width(), height())));
    if(m_marker1.m_enabled && m_marker2.m_enabled)
    {
        int x1 = timeToWndPos(m_marker1.m_markerT);
        int x2 = timeToWndPos(m_marker2.m_markerT);
        painter.setBrush(cfg.m_markerAreaColor);
        painter.setPen(Qt::NoPen);
        painter.drawRect(QRect(QPoint(x1,FIRST_CHANNEL_Y_POS), QPoint(x2, height())));

    }
    for(SignalViewObject *obj : m_objects)
    {
        obj->paint(painter);
    }



    painter.setClipRect(QRect(QPoint(0,FIRST_CHANNEL_Y_POS), QPoint(width(), height())));


    painter.setRenderHint(QPainter::Antialiasing);


    //
    channelOrigoY = m_channelOrigoY+FIRST_CHANNEL_Y_POS;
    for(int i2 = 0;i2 <  m_displayChannels.size();i2++)
    {
        int channelIdx = m_displayChannels[i2];
        GenericChannel *gh = m_session->getGenericChannel(channelIdx);
        int channelHeight = gh->getChannelHeight();

        if(m_mode == CHANNEL_MOVE)
        {
            if(channelIdx != m_channelDownIdx)
                paintChannel(painter, channelIdx, channelOrigoY);
        }
        else
            paintChannel(painter, channelIdx, channelOrigoY);


        channelOrigoY += channelHeight;

    }


    if(m_mode == CHANNEL_MOVE)
    {
        int yOffset = getChannelYPos(m_channelDownIdx)-m_mouseDownPos.y();

        paintChannelBackground(painter, m_channelDownIdx, m_currentMousePos.y() + yOffset);
        paintChannel(painter, m_channelDownIdx, m_currentMousePos.y() + yOffset);
    }


    // Draw annotations
    if(m_mode == NORMAL)
        drawAnnotations(painter);


    // Draw zoom rect
    if(m_mode == ZOOMING)
    {
        painter.setPen(QPen(Qt::black, 1, Qt::DashLine, Qt::RoundCap));

        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRect(m_zoomOrigo, m_currentMousePos));
    }

#ifdef MEASURE_PERF
    static int dbg_i2 = 0;
    dbg_i2++;
    if(dbg_i2%10 == 0)
    {
        int msecElapsed = dbgDrawTimer.nsecsElapsed()/1000000L;
        if(msecElapsed > 0)
            infoMsg("Drawing took %d msec (%d fps)",
                msecElapsed, msecElapsed > 1 ? 1000/msecElapsed : 0);
        else
            infoMsg("Drawing took %d usec", msecElapsed);

    }
#endif
}

void SignalView::drawTextBox(QPainter &painter,  QColor textColor, bool alignLeft, QPoint pos, QStringList textList)
{
    QFontMetrics fm = fontMetrics();
    painter.setPen(textColor);
    QColor bgColor(255, 255, 255, 180);
    QRect textRect = fm.boundingRect(textList[0]);
    for(int i = 1;i < textList.size();i++)
    {
        QString text = textList[i];
        QRect lineRect = fm.boundingRect(text);
        textRect.setWidth(std::max(lineRect.width(), textRect.width()));
    }
    textRect.setHeight(textList.size() * fm.lineSpacing());
    //int yPos = p.y()-textRect.height()/2;
    if(alignLeft)
    {
        textRect.moveTo(pos.x()+7, pos.y());
        painter.fillRect(textRect, bgColor);
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, textList.join('\n'));
    }
    else
    {
        textRect.moveTo(pos.x()-textRect.width()-7, pos.y());
        painter.fillRect(textRect, bgColor);
        painter.drawText(textRect, Qt::AlignRight | Qt::AlignVCenter, textList.join('\n'));
    }


}


void SignalView::drawMarker(QPainter &painter, int channelIdx, GenericChannel *gh, int channelOrigoY)
{
    // Which is to the left and which is to the left?
    int rightMost = -1;
    if(m_marker1.m_enabled && m_marker2.m_enabled)
    {
        if(m_marker1.m_markerT < m_marker2.m_markerT)
            rightMost = 2;
        else
            rightMost = 1;
    }

    for(int markerNr =1; markerNr <= 2;markerNr++)
    {
        SignalViewMarker &marker = markerNr == 1 ? m_marker1 : m_marker2;
        if(!marker.m_enabled)
            continue;

        // Get text to draw
        QPoint p_ (timeToWndPos(marker.m_markerT), channelOrigoY);
        QStringList textList;
        DigitalChannel *diCh = gh->getDigitalChannel();
        if(diCh)
        {

            int64_t sampleIdx = diCh->getSampleIndexAtTime(marker.m_markerT);
            if(diCh->getFirstValidIdx() <= sampleIdx && sampleIdx <= diCh->getLastValidIdx())
            {
                bool v = diCh->getSample(sampleIdx);
                p_ = samplePosToViewPos(channelIdx, sampleIdx, v);
                textList += sampleValueToString(v);
            }
        }

        AnalogChannel *anCh = gh->getAnalogChannel();
        if(anCh)
        {
            int64_t sampleIdx = anCh->getSampleIndexAtTime(marker.m_markerT);
            if(anCh->getFirstValidIdx() <= sampleIdx && sampleIdx <= anCh->getLastValidIdx())
            {
                double v = anCh->getSample(sampleIdx);
                p_ = samplePosToViewPos(channelIdx, sampleIdx, v);
                textList += sampleValueToString(anCh, v, calcPrecision(anCh));

                if(markerNr == rightMost)
                {
                    double diffV = anCh->getSampleAtTime(m_marker1.m_markerT) - anCh->getSampleAtTime(m_marker2.m_markerT);
                    textList += "\u0394" + sampleValueToString(anCh, diffV, 6);
                }
            }
        }

        // Draw text
        if(!textList.isEmpty())
        {
            int x = timeToWndPos(marker.m_markerT);
            int y = channelOrigoY+5;
            drawTextBox(painter, marker.getColor(), markerNr == rightMost, QPoint(x,y), textList);
            //painter.drawText(textRect, Qt::AlignRight | Qt::AlignBottom, text);
        }
    }
}


void SignalView::drawAnnotations(QPainter &painter)
{
    Settings &cfg = Settings::getSettings();

    painter.save();
    painter.setClipRect(QRect(QPoint(BORDER_LEFT,0), QPoint(width(), height())));
    QFontMetrics fm = fontMetrics();
    for(Annotation *anno : m_temporaryAnnotation)
    {
        int channelIdx = anno->channelIdx;
        DigitalChannel* digCh = m_session->getDigitalChannel(channelIdx);

        painter.setPen(cfg.m_annotationColor);
        painter.setBrush(cfg.m_annotationColor);
        //int textWidth = fm.horizontalAdvance(anno->text);
        int yChannelStartPos = getChannelOrigoY(channelIdx);

        int channelHeight = digCh->getChannelHeight();

        // Get the sample positions
        QPoint pos1 = samplePosToViewPos(0, anno->startSampleIdx, false);
        QPoint pos2 = samplePosToViewPos(0, anno->endSampleIdx+1, false);

        // Draw the arrows
        if(anno->type == Annotation::TOP_DELTA)
            drawHorzMeasure(painter, QRect(QPoint(pos1.x(), yChannelStartPos), QPoint(pos2.x(), yChannelStartPos+ DIG_CHANNEL_MARGIN)));
        else if(anno->type == Annotation::BOTTOM_DELTA)
            drawHorzMeasure(painter, QRect(QPoint(pos1.x(), yChannelStartPos + channelHeight - DIG_CHANNEL_MARGIN), QPoint(pos2.x(), yChannelStartPos + channelHeight )));

        // Draw text label
        painter.setPen(Qt::black);
        if(anno->type == Annotation::TOP_DELTA)
            drawTextWithBackground(painter, QPoint(pos2.x()+10, yChannelStartPos+fm.height()),anno->text, QBrush(cfg.getChannelBackground(channelIdx)));
        else if(anno->type == Annotation::BOTTOM_DELTA)
            drawTextWithBackground(painter, QPoint(pos2.x()+10, yChannelStartPos+channelHeight-fm.descent()),anno->text, QBrush(cfg.getChannelBackground(channelIdx)));

    }
    painter.restore();
}



void SignalView::onCrop()
{
    MTime leftT = std::min(m_marker1.m_markerT, m_marker2.m_markerT);
    MTime rightT = std::max(m_marker1.m_markerT, m_marker2.m_markerT);
    m_session->trimRight(rightT);
    m_session->trimLeft(leftT);
    queueUpdate();
}



void SignalView::onTrimLeft()
{
    MTime leftT = std::min(m_marker1.m_markerT, m_marker2.m_markerT);
    m_session->trimLeft(leftT);

    queueUpdate();
}



void SignalView::onTrimRight()
{
    MTime rightT = std::max(m_marker1.m_markerT, m_marker2.m_markerT);
    m_session->trimRight(rightT);

    queueUpdate();
}



void SignalView::showPopupMenu(QPoint pos)
{

    m_popupMenu.clear();

    bool enableCrop = false;
    if(m_marker1.m_enabled && m_marker2.m_enabled)
        enableCrop = true;
    if(m_session->isStreaming())
        enableCrop = false;


    // 'Reset markers' action
    QAction *action;

    action = m_popupMenu.addAction(tr("Set channel label"));
    action->setEnabled(m_channelDownIdx == -1 ? false : true);
    connect(action, &QAction::triggered, this, &SignalView::onSetChannelLabel);

    action = m_popupMenu.addAction(tr("Remove channel"));
    if(m_session->isStreaming() || m_channelDownIdx == -1)
        action->setEnabled(false);
    else
        action->setEnabled(true);
    connect(action, &QAction::triggered, this, &SignalView::onRemoveChannel);

    m_popupMenu.addSeparator();

    action = m_popupMenu.addAction(tr("Reset markers"));
    action->setEnabled((m_marker1.isEnabled() || m_marker2.isEnabled()) ? true : false);
    connect(action, &QAction::triggered, this, &SignalView::onResetMarkers);

    m_popupMenu.addSeparator();

    action = m_popupMenu.addAction(tr("Crop marker area"));
    action->setEnabled(enableCrop);
    connect(action, SIGNAL(triggered()), this, SLOT(onCrop()));

    action = m_popupMenu.addAction(tr("Trim left of markers"));
    action->setEnabled(enableCrop);
    connect(action, SIGNAL(triggered()), this, SLOT(onTrimLeft()));
    action = m_popupMenu.addAction(tr("Trim right of markers"));
    action->setEnabled(enableCrop);
    connect(action, SIGNAL(triggered()), this, SLOT(onTrimRight()));


    m_popupMenu.popup(pos);

}



void SignalView::onRemoveChannel()
{
    int channelIdx = m_channelDownIdx;
    m_session->removeChannel(channelIdx);
    resetDisplay();
}

void SignalView::onResetMarkers()
{
    m_marker1.moveTo(QPoint((width()/2 - 30), FIRST_CHANNEL_Y_POS+1));
    m_marker2.moveTo(QPoint((width()/2 + 30), FIRST_CHANNEL_Y_POS+1));

    emit onMarkerMoved();

    queueUpdate();

}


void SignalView::onSetChannelLabel()
{
    QString oldName = m_session->getChannelLabel(m_channelDownIdx);
    QString title;
    title = tr("Set label for ") + m_session->getChannelName(m_channelDownIdx);
    bool ok;
    QString name = QInputDialog::getText(
        this,                  // Parent widget
        title,      // Window title
        tr("Enter channel label:"),// Label text inside dialog
        QLineEdit::Normal,     // Input echo mode
        oldName,                    // Initial default text
        &ok                    // Output parameter set to true if user pressed OK
        );
    name = name.trimmed();
    if (ok)
    {


        m_session->setChannelLabel(m_channelDownIdx, name);

        queueUpdate();
    }

}


void SignalView::wheelEvent(QWheelEvent *event)
{
    Settings &cfg = Settings::getSettings();
    QPoint position = event->position().toPoint();
    int xpos = position.x();


    if((event->modifiers() & Qt::ControlModifier) )
    {
        // Get the channel under the mouse cursor
        AnalogChannel *anCh = nullptr;
        int channelIdx = wndPosToChannelIdx(position);
        if(channelIdx != -1)
        {
            anCh = m_session->getAnalogChannel(channelIdx);
        }
        if(anCh)
        {
            ChannelSettings *chanCfg = getChannelConfig(anCh);

            // Get the mouse cursor pixel position in relationship to channel offset
            int origoY = getChannelOrigoY(channelIdx);
            int offsetPos = position.y()-origoY;


            double mouseVbefore = chanCfg->yOrigo() - (getValuePerPixel(anCh) * (double)offsetPos);

            int n = findScale(chanCfg->yScaleBox);

            // Adjust scale
            int d = -event->angleDelta().y();
            if(d > 0)
                n++;
            else
                n--;

            chanCfg->yScaleBox = scopeScale(n);


            // Adjust offset
            double mouseVafter = chanCfg->yOrigo() - (getValuePerPixel(anCh) * (double)offsetPos);
            double yOrigo = mouseVafter-mouseVbefore;
            chanCfg->yGridOrigo -= yOrigo / chanCfg->yScaleBox;
        }
    }
    else
    {
        // Is pointing to the edge of the screen?
        if(width()-50 < xpos)
            xpos = width();


        MTime tOld = wndPosToTimeX(xpos);


        // Adjust scaling factor
        int d = -event->angleDelta().y();
        m_scaleX *= 1.0 + ((double)d/1000.0)*cfg.m_wheelSpeed;


        MTime tNew = wndPosToTimeX(xpos);

        m_origoTime -= tNew-tOld;
    }



    queueUpdate();

}



void SignalView::mouseDoubleClickEvent(QMouseEvent *event)
{
    Q_UNUSED(event);



    resetZoom();
}


/**
 * @brief Sets the mode to follow the last data
 */
void SignalView::setFollow()
{
    MTime lastT = m_session->getLastSampleT();
    MTime durationTime = MTime::fromSecondsDouble( 0.8*m_scaleX*width());
    m_origoTime = lastT - durationTime;



    queueUpdate();
}



/**
 * @brief Zooms in to show two time events.
 * @param t1        Time 1 to show.
 * @param t2        Time 2 to show.
 */

void SignalView::zoom(MTime t1, MTime t2)
{
    MTime t0;
    t0 = std::min(t1, t2);
    t1 = std::max(t1, t2);
    MTime dt = t1-t0;

    int widthInPixels = width()-BORDER_LEFT;
    m_origoTime = t0 - dt.multiplyBy(0.05);
    m_scaleX = dt.toSeconds()*1.1 / widthInPixels;

    assert(m_scaleX != 0.0);


    queueUpdate();
}


void SignalView::resetOrigo()
{
    m_origoTime = MTime::zero();
}



/**
 * @brief Auto sets the y-zoom so that the entire range is visible
 */
void SignalView::autoFit(AnalogChannel *anCh)
{
    ChannelSettings *chanCfg = getChannelConfig(anCh);
    double minY = anCh->getMinY();
    double maxY = anCh->getMaxY();
    if(chanCfg->m_lastAutoFitMaxY < maxY ||
        minY < chanCfg->m_lastAutoFitMinY)
    {
        chanCfg->m_lastAutoFitMaxY = maxY;
        chanCfg->m_lastAutoFitMinY = minY;

        //int h = anCh->getChannelHeight() - 2*CHANNEL_MARGIN;
        double optimalZoom = ((double)(maxY-minY)) / (getYGridCount(anCh));

        int n = findScale(optimalZoom);
        chanCfg->yScaleBox = scopeScale(n);
        if(chanCfg->yScaleBox <= optimalZoom)
            chanCfg->yScaleBox = scopeScale(n+1);


        chanCfg->yGridOrigo = maxY / chanCfg->yScaleBox;

        double visibleYValues = (getYGridCount(anCh)) * chanCfg->yScaleBox;
        double yValuesToShow = maxY-minY;
        chanCfg->yGridOrigo += ((visibleYValues-yValuesToShow)/2) / chanCfg->yScaleBox;
    }
}


/**
 * @brief Resets the zoom so that the entire session is visible.
 */
void SignalView::resetZoom()
{
    int pixelExtraXBorderMargin = 25;
    if(!m_session->hasSamples())
    {
        return;
    }

    // Auto fit all analog channels
    for(AnalogChannel *anCh : m_session->getAnalogChannels())
    {
        ChannelSettings *chanCfg = getChannelConfig(anCh);
        chanCfg->m_lastAutoFitMaxY = 0.0;
        chanCfg->m_lastAutoFitMinY = 0.0;
        chanCfg->m_autoFitY = true;

        autoFit(anCh);

    }


    double w = width()-BORDER_LEFT;
    m_scaleX =  (m_session->getTotalDuration().toSeconds())  / w;
    m_scaleX *= 1.0 + (double)(pixelExtraXBorderMargin*2.0)/w;
    m_origoTime = MTime::fromSecondsDouble(-m_scaleX*(double)pixelExtraXBorderMargin);
    m_origoTime += m_session->getFirstSampleT();

    assert(m_scaleX != 0.0);

    queueUpdate();
}



/**
 * @brief Returns the upper window y position of a specific channel.
 * @return The upper y position in widget coordinate (0 == top y pixel of the widget).
 */
int SignalView::getChannelYPos(int wantedChannelIdx)
{
    int channelY = FIRST_CHANNEL_Y_POS+m_channelOrigoY;
    for(int i = 0;i < m_displayChannels.size();i++)
    {
        int chIdx = m_displayChannels[i];
        int channelHeight = m_session->getChannelHeight(chIdx);
        if(wantedChannelIdx == chIdx)
        {
            return channelY;
        }
        channelY += channelHeight;
    }
    return channelY;
}


/**
 @brief Checks if the mousecursor is above a channel border
 @return The channel that is below the mouse cursor.
 */
int SignalView::hitTestChannelBorder(QPoint mousePos)
{
    for(int i = 0;i < m_displayChannels.size();i++)
    {
        int chIdx = m_displayChannels[i];
           int channelY = getChannelYPos(chIdx);
            int channelHeight = m_session->getChannelHeight(chIdx);

            int endY = channelY + channelHeight;

            int diff = endY - mousePos.y();
            if(diff > MIN_HIT_DIST)
                break;
            if(abs(diff) < MIN_HIT_DIST)
            {
                return chIdx;

            }


        }


        return -1;
}


void SignalView::mousePressEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
        //    QPointF mousePos = widgetToWorld(event->localPos().toPoint());

    m_mouseDownPos = event->pos();
    m_currentMousePos = m_mouseDownPos;


    m_channelDownIdx = wndPosToChannelIdx(m_mouseDownPos);


    // Pressing on a cursor?
    if(event->button() == Qt::LeftButton)
    {
        for(SignalViewObject* obj : m_objects)
        {
            if(obj->hitTest(m_mouseDownPos))
                m_dragObject = obj;
        }
    }

    // Press on a channel border?
    m_borderIdx = -1;
    if(event->button() == Qt::LeftButton && m_dragObject == nullptr )
    {
        m_borderIdx = hitTestChannelBorder(event->pos());

    }


    if(m_dragObject)
    {
    }
    else if(m_borderIdx != -1)
    {
        setCursor(Qt::SizeVerCursor);
        m_mode = CHANNEL_RESIZE;
    }
    else if(event->button() == Qt::LeftButton && BORDER_LEFT < m_mouseDownPos.x())
    {

        m_mode = ZOOMING;
        m_zoomOrigo = event->pos();

    }
    else if(event->button() == Qt::LeftButton && m_mouseDownPos.x() < BORDER_LEFT)
    {
        if(m_channelDownIdx != -1)
            m_mode = CHANNEL_MOVE;

    }
    else if(event->button() == Qt::MiddleButton)
    {
        m_mode = PANNING;
        setCursor(Qt::ClosedHandCursor);

    }
    if(event->button() == Qt::RightButton)
        showPopupMenu(mapToGlobal(event->pos()));



    queueUpdate();
}



void SignalView::clearAnnotions()
{
    // Clear old annotation
    for(Annotation *anno2 : m_temporaryAnnotation)
    {
        delete anno2;
    }
    m_temporaryAnnotation.clear();
}



void SignalView::mouseMoveEvent(QMouseEvent *event)
{
    Settings &cfg = Settings::getSettings();
    QPoint mousePos = event->pos();
    m_cursorSampleIdx = -1;

    if(m_dragObject)
    {
        m_dragObject->newMouseDrag(mousePos, m_mouseDownPos - mousePos);
        m_mouseDownPos = mousePos;

        emit onMarkerMoved();

        queueUpdate();
    }
    else if(m_mode == CHANNEL_RESIZE)
    {
        int channelY = getChannelYPos(m_borderIdx);
        int newChannelHeight = mousePos.y() - channelY;

        AnalogChannel *anCh = m_session->getAnalogChannel(m_borderIdx);
        if(anCh)
        {

            //int oldChannelHeight = anCh->getChannelHeight();
            ChannelSettings *chanCfg = getChannelConfig(anCh);

            double mouseVbefore = chanCfg->yOrigo() + getValuePerPixel(anCh) * ((double)anCh->getChannelHeight()/2.0);

            //cfg->yScaleBox *= (double)(oldChannelHeight-CHANNEL_MARGIN*2.0)/(newChannelHeight-2.0*CHANNEL_MARGIN);
            m_session->setChannelHeight(m_borderIdx, newChannelHeight);

            // Adjust offset
            double mouseVafter = chanCfg->yOrigo() + getValuePerPixel(anCh) * ((double)anCh->getChannelHeight()/2.0);
            double yOrigo = mouseVafter-mouseVbefore;
            chanCfg->yGridOrigo += yOrigo / chanCfg->yScaleBox;
        }
        else
        {
            m_session->setChannelHeight(m_borderIdx, newChannelHeight);

        }

        queueUpdate();

    }
    else if(m_mode == PANNING)
    {
        QPoint mousePos = event->pos();

        if((event->modifiers() & Qt::ControlModifier) )
        {
            AnalogChannel *anCh = nullptr;
            if(m_channelDownIdx != -1)
                anCh = m_session->getAnalogChannel(m_channelDownIdx);
            if(anCh)
            {
                ChannelSettings *chanCfg = getChannelConfig(anCh);
                int yDiff = m_mouseDownPos.y()-mousePos.y();
                double yOrigo = ((double)yDiff)*getValuePerPixel(anCh);
                chanCfg->yGridOrigo -=  yOrigo / chanCfg->yScaleBox;
            }

        }
        else
        {
            m_channelOrigoY = std::min(0,m_channelOrigoY-(m_mouseDownPos.y()-mousePos.y()));
            m_channelOrigoY = std::max(-std::max(0,getTotalChannelsHeight()-(height()-FIRST_CHANNEL_Y_POS-20) + height()/2), m_channelOrigoY);

        }
        m_origoTime += MTime::fromSecondsDouble((m_mouseDownPos.x()-mousePos.x())*m_scaleX);


        m_mouseDownPos = mousePos;


        queueUpdate();

    }
    else if(m_mode == ZOOMING)
    {
        queueUpdate();
    }
    else if(m_mode == CHANNEL_MOVE)
    {
        queueUpdate();
    }
    else
    {

        // Is the mouse cursor over an object (eg: logic cursors)?
        SignalViewObject *overObj = nullptr;
        for(SignalViewObject* obj : m_objects)
        {
            if(obj->hitTest(mousePos))
                overObj = obj;
        }


        clearAnnotions();

        if(overObj)
            overObj->showDragCursor();
        else if(hitTestChannelBorder(event->pos()) != -1)
            setCursor(Qt::SizeVerCursor);
        else if(cfg.m_enableCursor)
        {
            unsetCursor();

            // Calc new
            int firstIdx = -1;
            int nextIdx = -1;
            int nextNextIdx = -1;
            int channelIdx = 0;
            int64_t startSampleIdx;
            wndPosToSampleIdx(mousePos, &channelIdx, &startSampleIdx);
            m_cursorSampleIdx = startSampleIdx;
            DigitalChannel *diCh = nullptr;
            if(channelIdx != -1)
                m_session->getDigitalChannel(channelIdx);
            if(diCh)
            {
                if(channelIdx != -1 && 0 <= startSampleIdx && startSampleIdx < m_session->getSampleCount(channelIdx))
                {
                    int prevIdx_ = -1;
                    prevIdx_ = diCh->findValueChange(startSampleIdx, false);
                    if(prevIdx_ == -1)
                        firstIdx = 0;
                    else
                        firstIdx = prevIdx_+1;

                    nextIdx = diCh->findValueChange(startSampleIdx, true);
                    if(nextIdx != -1)
                    {
                        nextNextIdx = diCh->findValueChange(nextIdx, true);

                        if(sampleDeltaWndPos(channelIdx, firstIdx, nextIdx) > 15)
                        {
                            if(nextIdx>0)
                            {


                                Annotation *anno = new Annotation;
                                anno->startSampleIdx = firstIdx;
                                anno->endSampleIdx = nextIdx-1;
                                anno->channelIdx = channelIdx;
                                anno->type = Annotation::TOP_DELTA;
                                anno->text = deltaTimeToString((double)(nextIdx-firstIdx)/m_session->getSampleRate(channelIdx));
                                m_temporaryAnnotation.append(anno);

                            }


                            if(nextNextIdx>0)
                            {


                                Annotation *anno = new Annotation;
                                anno->startSampleIdx = firstIdx;
                                anno->endSampleIdx = nextNextIdx-1;
                                anno->channelIdx = channelIdx;
                                anno->type = Annotation::BOTTOM_DELTA;
                                anno->text = deltaTimeToString((double)(nextNextIdx-firstIdx)/m_session->getSampleRate(channelIdx));

                                m_temporaryAnnotation.append(anno);
                            }


                        }
                    }
                }
            }
            if(channelIdx != -1)
            {
                emit onCursorChanged(channelIdx, m_cursorSampleIdx);
            }


            emit onCycleHovering(channelIdx, firstIdx, nextIdx, nextNextIdx);
        }
        else
        {
            unsetCursor();
        }

        queueUpdate();

    }

    m_currentMousePos = event->pos();

}




void SignalView::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);

    m_dragObject = nullptr;

    if(m_mode == PANNING)
    {
        unsetCursor();
    }

    if(m_mode == ZOOMING)
    {
        // The zoom rectangle must be at least 20 pixels to be valid
        if(abs(m_zoomOrigo.y()-m_currentMousePos.y()) > 20)
        {
            // Zooming in on analog channel?
            int chIdx = wndPosToChannelIdx(m_zoomOrigo);
            int chIdx2 = wndPosToChannelIdx(m_currentMousePos);
            AnalogChannel *anCh = nullptr;
            if(chIdx != -1 && chIdx == chIdx2 ) // Both press and release must be the same channel
                anCh = m_session->getAnalogChannel(chIdx);

            if(anCh)
            {
                int64_t sampleIdx1, sampleIdx2;
                double v1, v2;
                ChannelSettings *chanCfg = getChannelConfig(anCh);

                chanCfg->m_autoFitY = false;

                wndPosToSampleValue(chIdx, m_zoomOrigo, &sampleIdx1, &v1);
                wndPosToSampleValue(chIdx, m_currentMousePos, &sampleIdx2, &v2);


                int h = anCh->getChannelHeight();

                int gridHeight = anCh->getChannelHeight() / (getYGridCount(anCh));

                chanCfg->yScaleBox  = (fabs(v1-v2)/(double)h)*gridHeight; // values between widget pixel positions
                double yOrigo = std::max(v1,v2); // value of the upper pixel position
                chanCfg->yGridOrigo = yOrigo / chanCfg->yScaleBox;
            }
        }

        if(QPoint(m_zoomOrigo-m_currentMousePos).manhattanLength() > 20)
        {
            // Get the time where the zoom starts and ends
            MTime t1, t2;
            t1 = wndPosToTimeX(m_zoomOrigo.x());
            t2 = wndPosToTimeX(m_currentMousePos.x());

            zoom(t1, t2);

        }
    }
    if(m_mode == CHANNEL_MOVE)
    {
        // Get the position to insert it into
        QPoint mouseUpPos = event->pos();
        int upYpos =  (getChannelYPos(m_channelDownIdx)-m_mouseDownPos.y());
        upYpos += mouseUpPos.y();
        upYpos += m_session->getChannelHeight(m_channelDownIdx)/2;
        if(upYpos < 0)
            upYpos = 0;

        int channelUpIdx = wndPosToChannelIdx(QPoint(0,upYpos));
        if(channelUpIdx == -1)
            channelUpIdx = m_displayChannels.size()-1;

        if(channelUpIdx != m_channelDownIdx)
        {
            int pivotY = getChannelOrigoY(channelUpIdx) + m_session->getChannelHeight(channelUpIdx)/2;

            // Insert it
            int idx2 = m_displayChannels.indexOf(m_channelDownIdx);
            m_displayChannels.erase(m_displayChannels.begin() + idx2);
            int idx1 = m_displayChannels.indexOf(channelUpIdx);
            if(pivotY < upYpos)
                m_displayChannels.insert(m_displayChannels.begin() + idx1+1, m_channelDownIdx);
            else
                m_displayChannels.insert(m_displayChannels.begin() + idx1, m_channelDownIdx);
        }
    }

    m_channelDownIdx = -1;
    queueUpdate();
    m_mode = NORMAL;

}


void SignalView::keyPressEvent(QKeyEvent *event)
{
    Q_UNUSED(event);

}

void SignalView::keyReleaseEvent(QKeyEvent *event)
{
    Q_UNUSED(event);

}


/**
 * @brief Resizes the channel heights so as much as possible of the available area is used.
 */
void SignalView::autoSizeChannels()
{
    if(m_session->getChannelCount() == 0)
        return;

    // Get number of different channels
    int anaCnt = 0;
    int digCnt = 0;
    int decCnt = 0;
    for(int i = 0;i < m_displayChannels.size();i++)
    {
        int chIdx = m_displayChannels[i];
        DigitalChannel *diCh = m_session->getDigitalChannel(chIdx);
        if(diCh)
            digCnt++;
        DecodeChannel *deCh = m_session->getDecodedChannel(chIdx);
        if(deCh)
            decCnt++;
        AnalogChannel *anCh = m_session->getAnalogChannel(chIdx);
        if(anCh)
            anaCnt++;
    }

    // Calculate minimum height needed to display all
    int minH = (anaCnt*DEFAULT_ANALOG_HEIGHT) + (digCnt*DEFAULT_DIGITAL_HEIGHT) + (decCnt*DEFAULT_DECODER_HEIGHT);


    // Calculate prefered height of each channel
    int availableHeight = height()-FIRST_CHANNEL_Y_POS-10;
    if(minH < availableHeight)
    {
        int anaHeight = DEFAULT_ANALOG_HEIGHT;
        int decHeight = DEFAULT_DECODER_HEIGHT;
        int digHeight = DEFAULT_DIGITAL_HEIGHT;
        if(anaCnt > 0)
        {
            anaHeight = (availableHeight - (decHeight*decCnt) - (digHeight*digCnt)) / anaCnt;
            anaHeight = std::min(anaHeight,  DEFAULT_ANALOG_HEIGHT*3);
        }
        else if(decCnt > 0)
        {
            int toAdd = (availableHeight-minH);
            digHeight += std::min(DEFAULT_DIGITAL_HEIGHT, (digCnt*toAdd)/(digCnt+decCnt));
            decHeight += std::min(DEFAULT_DECODER_HEIGHT, (decCnt*toAdd)/(digCnt+decCnt));
        }
        else
        {
            digHeight = std::max(DEFAULT_DIGITAL_HEIGHT, availableHeight / digCnt);
        }


        // Set height of all channels
        for(int i = 0;i < m_displayChannels.size();i++)
        {
            int chIdx = m_displayChannels[i];
            DigitalChannel *diCh = m_session->getDigitalChannel(chIdx);
            if(diCh)
                diCh->setChannelHeight(std::min(MAX_DIGITAL_CHANNEL_HEIGHT, digHeight));
            DecodeChannel *deCh = m_session->getDecodedChannel(chIdx);
            if(deCh)
                deCh->setChannelHeight(decHeight);
            AnalogChannel *anCh = m_session->getAnalogChannel(chIdx);
            if(anCh)
                anCh->setChannelHeight(anaHeight);
        }

    }


    queueUpdate();
}



SignalView::ChannelSettings *SignalView::getChannelConfig(AnalogChannel *anCh)
{
    assert(anCh != nullptr);

    if(!m_channelConfig.contains(anCh))
    {
        ChannelSettings chanCfg;
        chanCfg.m_lastAutoFitMaxY = 0.0;
        chanCfg.m_lastAutoFitMinY = 0.0;
        chanCfg.m_autoFitY = true;
        int h = anCh->getChannelHeight();
        int gridHeight = anCh->getChannelHeight() / (getYGridCount(anCh));

        chanCfg.yScaleBox = ((double)(anCh->getMaxY()-anCh->getMinY()) / h)*gridHeight;
        int n = findScale(chanCfg.yScaleBox);
        chanCfg.yScaleBox = scopeScale(n);

        chanCfg.yGridOrigo = anCh->getMaxY() / chanCfg.yScaleBox;

        m_channelConfig[anCh] = chanCfg;
    }
    return &m_channelConfig[anCh];
}



void SignalView::resetDisplay()
{
    m_origoTime.setToZero();
    m_channelConfig.clear();
    clearAnnotions();

    m_displayChannels.clear();
    for(int i = 0;i < m_session->getChannelCount();i++)
         m_displayChannels += i;

    queueUpdate();
}

void SignalView::onNewData()
{
    MTime lastSampleT = m_session->getLastSampleT();
    int lastX = width()-5;
    // Prevous last sample was inside the window?
    if(timeToWndPos(m_lastSampleT) < lastX)
    {
        // New last sample is outside the window
        if(timeToWndPos(lastSampleT) >= lastX)
        {
            m_origoTime += MTime::fromSecondsDouble(m_scaleX*(1+timeToWndPos(lastSampleT)-lastX));
        }
    }



    // Auto fit analog channels
    for(int i = 0;i < m_displayChannels.size();i++)
    {
        int chIdx = m_displayChannels[i];
        AnalogChannel *anCh = m_session->getAnalogChannel(chIdx);
        if(anCh)
        {
            ChannelSettings *chanCfg = getChannelConfig(anCh);

            if(chanCfg->m_autoFitY)
                autoFit(anCh);
        }
    }


    queueUpdate();


    m_lastSampleT = lastSampleT;
}



void SignalView::enableMarker1(bool enable)
{
    m_marker1.m_enabled = enable;
    m_marker1.moveTo(QPoint((width()/2), FIRST_CHANNEL_Y_POS+1));

    emit onMarkerMoved();

    queueUpdate();
}



void SignalView::enableMarker2(bool enable)
{
    m_marker2.m_enabled = enable;
    m_marker2.moveTo(QPoint((width()/2), FIRST_CHANNEL_Y_POS+1));

    emit onMarkerMoved();

    queueUpdate();
}





