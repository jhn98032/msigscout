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

#ifndef FILE__COLORBUTTON_H
#define FILE__COLORBUTTON_H

#include <QPushButton>

/**
* @brief A button used to select colors. Pressing the button triggers a color select dialog.
*
* The button will have a square in the selected color drawn on top of the button.
*/
class MColorButton : public QPushButton
{
    Q_OBJECT

public:

    MColorButton(QWidget *parent);
    virtual ~MColorButton();

    void setColor(QColor clr);
    QColor getColor();

private:
    virtual void paintEvent ( QPaintEvent * e );
    void showColorSelectDialog(QColor *color);

private slots:
    void onButtonClicked();
    
private:
    QColor m_clr;
};

#endif // FILE__COLORBUTTON_H
