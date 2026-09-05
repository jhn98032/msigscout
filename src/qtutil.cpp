/*
 * Copyright (C) 2018-2023 Johan Henriksson.
 * All rights reserved.
 *
 * This software may be modified and distributed under the terms
 * of the BSD license.  See the LICENSE file for details.
 */
#include "qtutil.h"

#include <QPalette>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <math.h>

#include "util.h"


void *variantToVoidPtr(QVariant v)
{
    return v.value<void*>();
}


void voidPtrToVariant(QVariant *v, void *ptr)
{
    *v = QVariant::fromValue(ptr);
}


