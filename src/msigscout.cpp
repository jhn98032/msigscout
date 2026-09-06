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


#include "mainwindow.h"

#include <QScreen>
#if QT_VERSION < 0x050000
#include <QtGui/QApplication>
#endif
#include <QDir>
#include <QDebug>

#include "config.h"  


void center(QWidget &widget ,int WIDTH , int HEIGHT)
{
    int x, y;
    int screenWidth;
    int screenHeight;

    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) 
    {
        qWarning() << "Unable to access the primary screen.";
    }
    
    QRect area = screen->geometry();
    screenWidth = area.width();
    screenHeight = area.height();

    x = (screenWidth - WIDTH) / 2;
    y = (screenHeight - HEIGHT) / 2;
 
    widget.setGeometry(x, y, WIDTH, HEIGHT);
}


int showGui(QApplication &app)
{
    MainWindow w(NULL);

    w.show();

    //center(w, 1200,600);
    QStringList args = app.arguments();
    if(args.size() >= 2)
    {
        QString filename = args[1];
        w.loadFile(filename);

    }

    return app.exec();
}

int dumpUsage()
{
    printf("Usage: %s \n", PROGRAM_NAME);
    return 1;
}


        
/**
 * @brief Main program entry.
 */
int main(int argc, char *argv[])
{

    QApplication app(argc, argv);
    app.setStyle("cleanlooks");

    return showGui(app);
}
