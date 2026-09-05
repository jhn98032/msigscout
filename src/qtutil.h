/*
 * Copyright (C) 2018 Johan Henriksson.
 * All rights reserved.
 *
 * This software may be modified and distributed under the terms
 * of the BSD license.  See the LICENSE file for details.
 */
#ifndef FILE__QTUTIL_H
#define FILE__QTUTIL_H

#include <QCheckBox>
#include <QColor>
#include <QStringList>
#include <QPointF>

#include <mqtutil/mqtutil.h>

using namespace mqtutil;

void *variantToVoidPtr(QVariant v);
void voidPtrToVariant(QVariant *v, void *ptr);


#endif




