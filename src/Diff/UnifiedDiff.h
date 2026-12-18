/*******************************************************************************
 * FILENAME:
 *    UnifiedDiff.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for making a unified diff (patch) between two
 *    lists of lines.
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
#ifndef __UNIFIEDDIFF_H_
#define __UNIFIEDDIFF_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::string MakeUnifiedDiff(const std::vector<std::string> &A,
        const std::vector<std::string> &B,const std::string &NameA,
        const std::string &NameB,int Context);

#endif   /* end of "#ifndef __UNIFIEDDIFF_H_" */
