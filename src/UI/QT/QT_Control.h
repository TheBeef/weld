/*******************************************************************************
 * FILENAME:
 *    QT_Control.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the helper the Qt dialogs use to turn their widgets into
 *    the handles the program uses (see UIControl.h).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __QT_CONTROL_H_
#define __QT_CONTROL_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
/*******************************************************************************
 * NAME:
 *    QTControl
 *
 * SYNOPSIS:
 *    template<class t_Ctrl>
 *    t_Ctrl *QTControl(QWidget *Widget);
 *
 * PARAMETERS:
 *    Widget [I] -- The Qt widget
 *
 * FUNCTION:
 *    Converts a Qt widget into a widget handle.  This always goes through a
 *    QWidget pointer so QT_Control.cpp can convert it back.
 *
 * RETURNS:
 *    The handle.
 *
 * SEE ALSO:
 *    UI/UIControl.h
 ******************************************************************************/
template<class t_Ctrl>
t_Ctrl *QTControl(QWidget *Widget)
{
    return reinterpret_cast<t_Ctrl *>(Widget);
}

#endif   /* end of "#ifndef __QT_CONTROL_H_" */
