/*******************************************************************************
 * FILENAME:
 *    POSIX_Socket.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the POSIX version of the OS socket functions.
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
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/*** DEFINES                  ***/
#define ABORT_CHECK_TIME        100     // How often to look at 'Abort' (ms)

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct OSSocket
{
    int Handle;
};

/*** FUNCTION PROTOTYPES      ***/
static bool ConnectSocket(int Handle,const struct addrinfo *Addr,
        int TimeoutMS,const std::atomic<bool> &Abort);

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
    int Handle;

    memset(&Hints,0,sizeof(Hints));
    Hints.ai_family=AF_UNSPEC;      // IPv4 or IPv6
    Hints.ai_socktype=SOCK_STREAM;
    if(getaddrinfo(Host.c_str(),std::to_string(Port).c_str(),&Hints,
            &List)!=0)
    {
        return NULL;
    }

    /* Use the first address that works */
    Sock=NULL;
    for(Addr=List;Addr!=NULL && Sock==NULL && !Abort;Addr=Addr->ai_next)
    {
        Handle=socket(Addr->ai_family,Addr->ai_socktype,Addr->ai_protocol);
        if(Handle<0)
            continue;

        /* Don't give the socket to the programs we run (git, etc) */
        fcntl(Handle,F_SETFD,FD_CLOEXEC);
        fcntl(Handle,F_SETFL,fcntl(Handle,F_GETFL,0)|O_NONBLOCK);

        if(ConnectSocket(Handle,Addr,TimeoutMS,Abort))
        {
            Sock=new struct OSSocket;
            Sock->Handle=Handle;
        }
        else
        {
            close(Handle);
        }
    }
    freeaddrinfo(List);
    return Sock;
}

/*******************************************************************************
 * NAME:
 *    ConnectSocket
 *
 * SYNOPSIS:
 *    static bool ConnectSocket(int Handle,const struct addrinfo *Addr,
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
static bool ConnectSocket(int Handle,const struct addrinfo *Addr,
        int TimeoutMS,const std::atomic<bool> &Abort)
{
    struct pollfd Poll;
    socklen_t Len;
    int Error;
    int Waited;
    int Ready;

    if(connect(Handle,Addr->ai_addr,Addr->ai_addrlen)==0)
        return true;
    if(errno!=EINPROGRESS)
        return false;

    for(Waited=0;Waited<TimeoutMS && !Abort;Waited+=ABORT_CHECK_TIME)
    {
        Poll.fd=Handle;
        Poll.events=POLLOUT;
        Poll.revents=0;
        Ready=poll(&Poll,1,ABORT_CHECK_TIME);
        if(Ready<0 && errno!=EINTR)
            return false;
        if(Ready>0)
        {
            Len=sizeof(Error);
            if(getsockopt(Handle,SOL_SOCKET,SO_ERROR,&Error,&Len)!=0)
                return false;
            return Error==0;
        }
    }
    return false;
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
    close(Sock->Handle);
    delete Sock;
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
    /* MSG_NOSIGNAL stops us from being killed (SIGPIPE) if the other end has
       closed the connection */
    return send(Sock->Handle,Buffer,Bytes,MSG_NOSIGNAL)==Bytes;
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
    struct pollfd Poll;
    int Ready;
    int Bytes;

    Poll.fd=Sock->Handle;
    Poll.events=POLLIN;
    Poll.revents=0;
    Ready=poll(&Poll,1,TimeoutMS);
    if(Ready==0 || (Ready<0 && errno==EINTR))
        return 0;
    if(Ready<0)
        return OS_SOCKET_ERROR;

    Bytes=recv(Sock->Handle,Buffer,MaxBytes,0);
    if(Bytes==0)
        return OS_SOCKET_CLOSED;
    if(Bytes<0)
    {
        if(errno==EAGAIN || errno==EWOULDBLOCK || errno==EINTR)
            return 0;
        return OS_SOCKET_ERROR;
    }
    return Bytes;
}
