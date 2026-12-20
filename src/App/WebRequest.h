/*******************************************************************************
 * FILENAME:
 *    WebRequest.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for reading a small page from a web site (HTTP
 *    only, not HTTPS).  The request runs in the background and the caller is
 *    told how it is going with a callback.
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
#ifndef __WEBREQUEST_H_
#define __WEBREQUEST_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_WebRequestEvent_Connected=0,  // Connected, reading the page
    e_WebRequestEvent_Done,         // The whole page has been read
    e_WebRequestEvent_Error,        // It didn't work
    e_WebRequestEventMAX
} e_WebRequestEventType;

/* Opaque handle for a web request */
struct WebRequest;
typedef struct WebRequest t_WebRequest;

/* Called as the request runs (see StartWebRequest()) */
typedef void (*t_WebRequestCallback)(e_WebRequestEventType Event,
        const std::string &Page);

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_WebRequest *StartWebRequest(const std::string &Host,unsigned int Port,
        const std::string &Path,int TimeoutMS,t_WebRequestCallback Callback);
void FreeWebRequest(t_WebRequest *Req);

#endif   /* end of "#ifndef __WEBREQUEST_H_" */
