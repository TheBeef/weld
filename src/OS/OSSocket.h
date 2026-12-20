/*******************************************************************************
 * FILENAME:
 *    OSSocket.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for talking to another computer over the network
 *    (TCP).  There is a version of these functions for each OS.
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
#ifndef __OSSOCKET_H_
#define __OSSOCKET_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <atomic>
#include <string>

/***  DEFINES                          ***/
/* Errors from OS_ReadSocket() */
#define OS_SOCKET_CLOSED    (-1)    // The other end closed the connection
#define OS_SOCKET_ERROR     (-2)

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Opaque handle for a connection */
struct OSSocket;
typedef struct OSSocket t_OSSocket;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_OSSocket *OS_OpenSocket(const std::string &Host,unsigned int Port,
        int TimeoutMS,const std::atomic<bool> &Abort);
void OS_CloseSocket(t_OSSocket *Sock);
bool OS_WriteSocket(t_OSSocket *Sock,const void *Buffer,int Bytes);
int OS_ReadSocket(t_OSSocket *Sock,void *Buffer,int MaxBytes,int TimeoutMS);

#endif   /* end of "#ifndef __OSSOCKET_H_" */
