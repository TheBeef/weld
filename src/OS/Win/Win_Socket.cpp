/*******************************************************************************
 * FILENAME:
 *    Win_Socket.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Windows version of the OS socket functions (using
 *    Winsock).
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
#include "OS/OSSocket.h"
#include <string.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
/* winsock2.h has to be before windows.h */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

/*** DEFINES                  ***/
#define ABORT_CHECK_TIME        100     // How often to look at 'Abort' (ms)

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct OSSocket
{
    SOCKET Handle;
};

/*** FUNCTION PROTOTYPES      ***/
static bool ConnectSocket(SOCKET Handle,const struct addrinfo *Addr,
        int TimeoutMS,const std::atomic<bool> &Abort);
static void SetTimeVal(struct timeval &Time,int TimeMS);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    OS_OpenSocket
 *
 * SYNOPSIS:
 *    t_OSSocket *OS_OpenSocket(const std::string &Host,unsigned int Port,
 *          int TimeoutMS,const std::atomic<bool> &Abort);
 *
 * PARAMETERS:
 *    Host [I] -- The name of the computer to connect to
 *    Port [I] -- The TCP port to connect to
 *    TimeoutMS [I] -- How long to wait for the connection (in ms).  If the
 *                     host has more than one address then this is for each
 *                     one.
 *    Abort [I] -- Another thread can set this to true to give up early
 *
 * FUNCTION:
 *    Connects to another computer.  This waits for the connection so don't
 *    call it from the GUI thread.
 *
 * RETURNS:
 *    The new connection or NULL if there was an error.  Free it with
 *    OS_CloseSocket().
 *
 * LIMITATIONS:
 *    Looking up the host name can't be aborted and uses the OS's timeout.
 *
 * SEE ALSO:
 *    OS_CloseSocket(), OS_ReadSocket(), OS_WriteSocket()
 ******************************************************************************/
t_OSSocket *OS_OpenSocket(const std::string &Host,unsigned int Port,
        int TimeoutMS,const std::atomic<bool> &Abort)
{
    struct addrinfo Hints;
    struct addrinfo *List;
    struct addrinfo *Addr;
    struct OSSocket *Sock;
    WSADATA Data;
    SOCKET Handle;
    u_long NonBlocking;

    /* Windows counts these, so each connection does its own */
    if(WSAStartup(MAKEWORD(2,2),&Data)!=0)
        return NULL;

    memset(&Hints,0,sizeof(Hints));
    Hints.ai_family=AF_UNSPEC;      // IPv4 or IPv6
    Hints.ai_socktype=SOCK_STREAM;
    if(getaddrinfo(Host.c_str(),std::to_string(Port).c_str(),&Hints,
            &List)!=0)
    {
        WSACleanup();
        return NULL;
    }

    /* Use the first address that works */
    Sock=NULL;
    for(Addr=List;Addr!=NULL && Sock==NULL && !Abort;Addr=Addr->ai_next)
    {
        /* Don't give the socket to the programs we run (git, etc) */
        Handle=WSASocketW(Addr->ai_family,Addr->ai_socktype,
                Addr->ai_protocol,NULL,0,
                WSA_FLAG_OVERLAPPED|WSA_FLAG_NO_HANDLE_INHERIT);
        if(Handle==INVALID_SOCKET)
            continue;

        NonBlocking=1;
        if(ioctlsocket(Handle,FIONBIO,&NonBlocking)==0 &&
                ConnectSocket(Handle,Addr,TimeoutMS,Abort))
        {
            Sock=new struct OSSocket;
            Sock->Handle=Handle;
        }
        else
        {
            closesocket(Handle);
        }
    }
    freeaddrinfo(List);
    if(Sock==NULL)
        WSACleanup();
    return Sock;
}

/*******************************************************************************
 * NAME:
 *    ConnectSocket
 *
 * SYNOPSIS:
 *    static bool ConnectSocket(SOCKET Handle,const struct addrinfo *Addr,
 *          int TimeoutMS,const std::atomic<bool> &Abort);
 *
 * PARAMETERS:
 *    Handle [I] -- The OS's socket (must be non-blocking)
 *    Addr [I] -- The address to connect to
 *    TimeoutMS [I] -- How long to wait (in ms)
 *    Abort [I] -- Give up if this is true
 *
 * FUNCTION:
 *    Connects a socket to one address and waits for it to finish.
 *
 * RETURNS:
 *    true -- Connected
 *    false -- There was an error, it timed out, or was aborted
 *
 * SEE ALSO:
 *    OS_OpenSocket()
 ******************************************************************************/
static bool ConnectSocket(SOCKET Handle,const struct addrinfo *Addr,
        int TimeoutMS,const std::atomic<bool> &Abort)
{
    struct timeval Time;
    fd_set Connected;
    fd_set Failed;
    int Waited;
    int Ready;

    if(connect(Handle,Addr->ai_addr,(int)Addr->ai_addrlen)==0)
        return true;
    if(WSAGetLastError()!=WSAEWOULDBLOCK)
        return false;

    for(Waited=0;Waited<TimeoutMS && !Abort;Waited+=ABORT_CHECK_TIME)
    {
        /* Windows says the connect failed with the exception set */
        FD_ZERO(&Connected);
        FD_ZERO(&Failed);
        FD_SET(Handle,&Connected);
        FD_SET(Handle,&Failed);
        SetTimeVal(Time,ABORT_CHECK_TIME);
        Ready=select(0,NULL,&Connected,&Failed,&Time);
        if(Ready==SOCKET_ERROR)
            return false;
        if(Ready>0)
            return !FD_ISSET(Handle,&Failed);
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    SetTimeVal
 *
 * SYNOPSIS:
 *    static void SetTimeVal(struct timeval &Time,int TimeMS);
 *
 * PARAMETERS:
 *    Time [O] -- The time for select()
 *    TimeMS [I] -- The time in ms
 *
 * FUNCTION:
 *    Converts a time in ms to what select() needs.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void SetTimeVal(struct timeval &Time,int TimeMS)
{
    Time.tv_sec=TimeMS/1000;
    Time.tv_usec=(TimeMS%1000)*1000;
}

/*******************************************************************************
 * NAME:
 *    OS_CloseSocket
 *
 * SYNOPSIS:
 *    void OS_CloseSocket(t_OSSocket *Sock);
 *
 * PARAMETERS:
 *    Sock [I] -- The connection to close
 *
 * FUNCTION:
 *    Closes a connection and frees it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    OS_OpenSocket()
 ******************************************************************************/
void OS_CloseSocket(t_OSSocket *Sock)
{
    closesocket(Sock->Handle);
    delete Sock;
    WSACleanup();
}

/*******************************************************************************
 * NAME:
 *    OS_WriteSocket
 *
 * SYNOPSIS:
 *    bool OS_WriteSocket(t_OSSocket *Sock,const void *Buffer,int Bytes);
 *
 * PARAMETERS:
 *    Sock [I] -- The connection to send on
 *    Buffer [I] -- The data to send
 *    Bytes [I] -- The number of bytes in 'Buffer'
 *
 * FUNCTION:
 *    Sends data to the other end of the connection.
 *
 * RETURNS:
 *    true -- The OS has taken all the data
 *    false -- There was an error
 *
 * LIMITATIONS:
 *    This doesn't wait for space in the OS's send buffer, so it is only good
 *    for small amounts of data (a few K).
 *
 * SEE ALSO:
 *    OS_ReadSocket()
 ******************************************************************************/
bool OS_WriteSocket(t_OSSocket *Sock,const void *Buffer,int Bytes)
{
    return send(Sock->Handle,(const char *)Buffer,Bytes,0)==Bytes;
}

/*******************************************************************************
 * NAME:
 *    OS_ReadSocket
 *
 * SYNOPSIS:
 *    int OS_ReadSocket(t_OSSocket *Sock,void *Buffer,int MaxBytes,
 *          int TimeoutMS);
 *
 * PARAMETERS:
 *    Sock [I] -- The connection to read from
 *    Buffer [O] -- Where to put the data
 *    MaxBytes [I] -- The size of 'Buffer'
 *    TimeoutMS [I] -- How long to wait for some data (in ms)
 *
 * FUNCTION:
 *    Reads what ever data has come in, waiting for some if there isn't any.
 *
 * RETURNS:
 *    The number of bytes read, 0 if there was no data in time,
 *    OS_SOCKET_CLOSED if the other end has closed the connection, or
 *    OS_SOCKET_ERROR if there was an error.
 *
 * SEE ALSO:
 *    OS_WriteSocket()
 ******************************************************************************/
int OS_ReadSocket(t_OSSocket *Sock,void *Buffer,int MaxBytes,int TimeoutMS)
{
    struct timeval Time;
    fd_set Readable;
    int Ready;
    int Bytes;

    FD_ZERO(&Readable);
    FD_SET(Sock->Handle,&Readable);
    SetTimeVal(Time,TimeoutMS);
    Ready=select(0,&Readable,NULL,NULL,&Time);
    if(Ready==0)
        return 0;
    if(Ready==SOCKET_ERROR)
        return OS_SOCKET_ERROR;

    Bytes=recv(Sock->Handle,(char *)Buffer,MaxBytes,0);
    if(Bytes==0)
        return OS_SOCKET_CLOSED;
    if(Bytes==SOCKET_ERROR)
    {
        if(WSAGetLastError()==WSAEWOULDBLOCK)
            return 0;
        return OS_SOCKET_ERROR;
    }
    return Bytes;
}
