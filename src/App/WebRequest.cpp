/*******************************************************************************
 * FILENAME:
 *    WebRequest.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file reads a small page from a web site using a socket.
 *
 *    The work is done in a thread because looking up the host name,
 *    connecting, and reading can all take a while.  The thread never touches
 *    the GUI or calls the callback.  It only changes the WebRequestJob, and a
 *    timer in the GUI thread watches that and calls the callback.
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
/*** HEADER FILES TO INCLUDE  ***/
#include "App/WebRequest.h"
#include "OS/OSSocket.h"
#include "UI/UISystem.h"
#include <atomic>
#include <memory>
#include <stdint.h>
#include <stdlib.h>
#include <thread>

/*** DEFINES                  ***/
/* How often to look at how the thread is doing (in ms) */
#define POLL_TIME           100
/* How often the thread checks if it should stop (in ms) */
#define READ_WAIT_TIME      100
#define READ_BUFFER_SIZE    1024
/* Any more than this (with the headers) is an error */
#define MAX_REPLY_SIZE      16000

#define HTTP_OK             200

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
typedef enum
{
    e_JobState_Connecting=0,
    e_JobState_Reading,
    e_JobState_Done,
    e_JobState_Error,
    e_JobStateMAX
} e_JobStateType;

/* This is shared between the GUI and the thread.  It is freed when both of
   them are done with it, so the GUI never has to wait for the thread. */
struct WebRequestJob
{
    /* Set before the thread starts and never changed */
    std::string Host;
    unsigned int Port;
    std::string Path;
    int TimeoutMS;

    std::atomic<bool> Abort;        // Set by the GUI to stop the thread
    std::atomic<bool> Connected;    // Set by the thread when it connects
    std::atomic<e_JobStateType> State;
    std::string Page;               // Only valid when State is Done
};
typedef std::shared_ptr<struct WebRequestJob> t_WebRequestJob;

struct WebRequest
{
    t_WebRequestJob Job;
    t_UITimer *Timer;
    bool SentConnected;             // Sent e_WebRequestEvent_Connected
    t_WebRequestCallback Callback;
};

/*** FUNCTION PROTOTYPES      ***/
static void WebRequestPoll(uintptr_t UserData);
static void WebRequestThread(t_WebRequestJob Job);
static bool ReadPage(struct WebRequestJob &Job);
static bool ReadReply(struct WebRequestJob &Job,t_OSSocket *Sock,
        std::string &Reply);
static bool ParseReply(const std::string &Reply,std::string &Page);
static bool GetContentLength(const std::string &Headers,size_t &Length);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    StartWebRequest
 *
 * SYNOPSIS:
 *    t_WebRequest *StartWebRequest(const std::string &Host,
 *          unsigned int Port,const std::string &Path,int TimeoutMS,
 *          t_WebRequestCallback Callback);
 *
 * PARAMETERS:
 *    Host [I] -- The web site ("www.example.com")
 *    Port [I] -- The port to connect to (normally 80)
 *    Path [I] -- The page to read ("/index.html?x=1").  Any values in it must
 *                already be URL encoded.
 *    TimeoutMS [I] -- Give up if nothing happens for this long (in ms)
 *    Callback [I] -- See below
 *
 * FUNCTION:
 *    Starts reading a page from a web site.  This returns right away and
 *    'Callback' is called from the GUI's main loop as things happen.
 *
 * RETURNS:
 *    The new request or NULL if there was an error.  It must be freed with
 *    FreeWebRequest() (even after it is done).
 *
 * LIMITATIONS:
 *    Only does HTTP (not HTTPS) and doesn't follow redirects.  A redirect is
 *    an error.
 *
 * CALLBACKS:
 *==============================================================================
 * NAME:
 *    Callback
 *
 * SYNOPSIS:
 *    void Callback(e_WebRequestEventType Event,const std::string &Page);
 *
 * PARAMETERS:
 *    Event [I] -- What happened:
 *                   e_WebRequestEvent_Connected -- Connected to the web site
 *                   e_WebRequestEvent_Done -- The page has been read
 *                   e_WebRequestEvent_Error -- There was an error (this
 *                          includes the web site sending an error page)
 *    Page [I] -- The page (only for e_WebRequestEvent_Done)
 *
 * FUNCTION:
 *    This function is called to say how the request is going.  Nothing more
 *    is sent after e_WebRequestEvent_Done or e_WebRequestEvent_Error.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The callback may free the request.
 *==============================================================================
 *
 * SEE ALSO:
 *    FreeWebRequest()
 ******************************************************************************/
t_WebRequest *StartWebRequest(const std::string &Host,unsigned int Port,
        const std::string &Path,int TimeoutMS,t_WebRequestCallback Callback)
{
    t_WebRequestJob Job;
    struct WebRequest *Req;

    Req=NULL;
    try
    {
        Job=std::make_shared<struct WebRequestJob>();
        Job->Host=Host;
        Job->Port=Port;
        Job->Path=Path;
        Job->TimeoutMS=TimeoutMS;
        Job->Abort=false;
        Job->Connected=false;
        Job->State=e_JobState_Connecting;

        Req=new struct WebRequest;
        Req->Job=Job;
        Req->Timer=NULL;
        Req->SentConnected=false;
        Req->Callback=Callback;

        /* We don't wait for the thread to end because it can be stuck looking
           up the host name (which can't be stopped) */
        std::thread(WebRequestThread,Job).detach();
    }
    catch(...)
    {
        delete Req;
        return NULL;
    }

    Req->Timer=UIAllocTimer(WebRequestPoll,(uintptr_t)Req);
    UITimerStart(Req->Timer,POLL_TIME,true);
    return Req;
}

/*******************************************************************************
 * NAME:
 *    FreeWebRequest
 *
 * SYNOPSIS:
 *    void FreeWebRequest(t_WebRequest *Req);
 *
 * PARAMETERS:
 *    Req [I] -- The request to free
 *
 * FUNCTION:
 *    Frees a web request.  If it is still running it is stopped (and the
 *    callback is not called again).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    StartWebRequest()
 ******************************************************************************/
void FreeWebRequest(t_WebRequest *Req)
{
    /* The thread ends by itself when it sees this */
    Req->Job->Abort=true;
    UIFreeTimer(Req->Timer);
    delete Req;
}

/*******************************************************************************
 * NAME:
 *    WebRequestPoll
 *
 * SYNOPSIS:
 *    static void WebRequestPoll(uintptr_t UserData);
 *
 * PARAMETERS:
 *    UserData [I] -- The request
 *
 * FUNCTION:
 *    This is called from a timer in the GUI thread.  It sees how the thread
 *    is doing and calls the callback if something happened.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The callback may free the request so it can not be used after calling
 *    it.
 *
 * SEE ALSO:
 *    WebRequestThread()
 ******************************************************************************/
static void WebRequestPoll(uintptr_t UserData)
{
    struct WebRequest *Req=(struct WebRequest *)UserData;
    t_WebRequestJob Job;

    /* If it's already done we will send that the next time we are called */
    if(Req->Job->Connected && !Req->SentConnected)
    {
        Req->SentConnected=true;
        Req->Callback(e_WebRequestEvent_Connected,"");
        return;
    }

    /* Keep our own pointer so 'Page' is good if the request is freed */
    Job=Req->Job;
    switch(Job->State.load())
    {
        case e_JobState_Done:
            UITimerStop(Req->Timer);
            Req->Callback(e_WebRequestEvent_Done,Job->Page);
        break;
        case e_JobState_Error:
            UITimerStop(Req->Timer);
            Req->Callback(e_WebRequestEvent_Error,"");
        break;
        case e_JobState_Connecting:
        case e_JobState_Reading:
        case e_JobStateMAX:
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    WebRequestThread
 *
 * SYNOPSIS:
 *    static void WebRequestThread(t_WebRequestJob Job);
 *
 * PARAMETERS:
 *    Job [I/O] -- What to read and where to put it
 *
 * FUNCTION:
 *    This is the thread that does the request.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The program can exit while this is running so it must not use any
 *    global vars.
 *
 * SEE ALSO:
 *    WebRequestPoll()
 ******************************************************************************/
static void WebRequestThread(t_WebRequestJob Job)
{
    bool Worked;

    Worked=false;
    try
    {
        Worked=ReadPage(*Job);
    }
    catch(...)
    {
    }

    /* This must be last, the GUI uses 'Page' after this is set */
    Job->State=Worked?e_JobState_Done:e_JobState_Error;
}

/*******************************************************************************
 * NAME:
 *    ReadPage
 *
 * SYNOPSIS:
 *    static bool ReadPage(struct WebRequestJob &Job);
 *
 * PARAMETERS:
 *    Job [I/O] -- What to read.  'Page' is filled in.
 *
 * FUNCTION:
 *    Connects to the web site, asks for the page, and reads it.
 *
 * RETURNS:
 *    true -- 'Job.Page' has the page
 *    false -- There was an error or it was aborted
 *
 * NOTES:
 *    This asks for HTTP 1.0 so that the web site sends the page as is (1.1
 *    lets it split the page into chunks).
 *
 * SEE ALSO:
 *    ReadReply(), ParseReply()
 ******************************************************************************/
static bool ReadPage(struct WebRequestJob &Job)
{
    t_OSSocket *Sock;
    std::string Request;
    std::string Reply;
    bool Worked;

    Request="GET "+Job.Path+" HTTP/1.0\r\n"
            "Host: "+Job.Host+"\r\n"
            "User-Agent: Weld\r\n"
            "Connection: close\r\n"
            "\r\n";

    Sock=OS_OpenSocket(Job.Host,Job.Port,Job.TimeoutMS,Job.Abort);
    if(Sock==NULL)
        return false;
    Job.State=e_JobState_Reading;
    Job.Connected=true;

    Worked=OS_WriteSocket(Sock,Request.c_str(),(int)Request.size()) &&
            ReadReply(Job,Sock,Reply);
    OS_CloseSocket(Sock);

    return Worked && ParseReply(Reply,Job.Page);
}

/*******************************************************************************
 * NAME:
 *    ReadReply
 *
 * SYNOPSIS:
 *    static bool ReadReply(struct WebRequestJob &Job,t_OSSocket *Sock,
 *          std::string &Reply);
 *
 * PARAMETERS:
 *    Job [I] -- The request
 *    Sock [I] -- The connection to the web site
 *    Reply [O] -- Everything the web site sent (with the headers)
 *
 * FUNCTION:
 *    Reads from the web site until it closes the connection.
 *
 * RETURNS:
 *    true -- 'Reply' has the whole reply
 *    false -- There was an error, it took too long, the reply was too big,
 *             or it was aborted
 *
 * SEE ALSO:
 *    ReadPage()
 ******************************************************************************/
static bool ReadReply(struct WebRequestJob &Job,t_OSSocket *Sock,
        std::string &Reply)
{
    char Buffer[READ_BUFFER_SIZE];
    int Waited;
    int Bytes;

    Waited=0;
    while(!Job.Abort)
    {
        Bytes=OS_ReadSocket(Sock,Buffer,sizeof(Buffer),READ_WAIT_TIME);
        if(Bytes==OS_SOCKET_CLOSED)
            return true;
        if(Bytes<0)
            return false;
        if(Bytes==0)
        {
            Waited+=READ_WAIT_TIME;
            if(Waited>=Job.TimeoutMS)
                return false;
            continue;
        }

        Waited=0;
        Reply.append(Buffer,Bytes);
        if(Reply.size()>MAX_REPLY_SIZE)
            return false;
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    ParseReply
 *
 * SYNOPSIS:
 *    static bool ParseReply(const std::string &Reply,std::string &Page);
 *
 * PARAMETERS:
 *    Reply [I] -- Everything the web site sent
 *    Page [O] -- The page without the headers
 *
 * FUNCTION:
 *    Checks that the web site sent the page (and not an error) and removes
 *    the HTTP headers.
 *
 * RETURNS:
 *    true -- 'Page' has the page
 *    false -- It was an error, wasn't HTTP, or part of the page is missing
 *
 * SEE ALSO:
 *    ReadReply()
 ******************************************************************************/
static bool ParseReply(const std::string &Reply,std::string &Page)
{
    std::string Headers;
    size_t HeaderEnd;
    size_t Pos;
    size_t Length;

    /* The first line is like "HTTP/1.1 200 OK" */
    if(Reply.compare(0,5,"HTTP/")!=0)
        return false;
    HeaderEnd=Reply.find("\r\n\r\n");
    if(HeaderEnd==std::string::npos)
        return false;
    Headers=Reply.substr(0,HeaderEnd);
    Pos=Headers.find(' ');
    if(Pos==std::string::npos || atoi(&Headers[Pos])!=HTTP_OK)
        return false;

    Page=Reply.substr(HeaderEnd+4);

    /* If the connection was lost part way "1.2.0.10" could look like
       "1.2.0.1", so make sure we have all of it */
    if(GetContentLength(Headers,Length))
    {
        if(Page.size()<Length)
            return false;
        Page.resize(Length);
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    GetContentLength
 *
 * SYNOPSIS:
 *    static bool GetContentLength(const std::string &Headers,size_t &Length);
 *
 * PARAMETERS:
 *    Headers [I] -- The HTTP headers
 *    Length [O] -- The size of the page
 *
 * FUNCTION:
 *    Finds the "Content-Length" header.
 *
 * RETURNS:
 *    true -- 'Length' has the size of the page
 *    false -- The web site didn't say how big the page is
 *
 * SEE ALSO:
 *    ParseReply()
 ******************************************************************************/
static bool GetContentLength(const std::string &Headers,size_t &Length)
{
    static const char Name[]="\r\ncontent-length:";
    std::string Lower;
    size_t Pos;

    /* Header names can be any mix of upper and lower case */
    Lower=Headers;
    for(char &c : Lower)
        if(c>='A' && c<='Z')
            c+='a'-'A';

    Pos=Lower.find(Name);
    if(Pos==std::string::npos)
        return false;
    Length=strtoul(&Lower[Pos+sizeof(Name)-1],NULL,10);
    return true;
}
