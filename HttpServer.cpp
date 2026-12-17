//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - a ...
//
//----------------------------------------------------------------------------------------
// ...
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - a ...
// Copyright (C) 2026 - 2027 Helmut Fieres
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
// FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more details.
// You should have received a copy of the GNU General Public License along with
// this program. If not, see <http://www.gnu.org/licenses/>.
//
//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------
//
// The code above is deliberately POSIX-specific. The Windows version will use:
// 
//  macOS	                    Windows
//  
//  int socket	                SOCKET
//  socket()	                socket()
//  fcntl()	                    ioctlsocket()
//  accept()	                accept()
//  recv()	                    recv()
//  send()	                    send()
//  close()	                    closesocket()
//  errno	                    WSAGetLastError()
//  EWOULDBLOCK	                WSAEWOULDBLOCK
//
//
// The server logic and request handler can remain almost identical. We can put
// the platform differences behind a few small socket helper routines.
//
//----------------------------------------------------------------------------------------
#include "ECH-McP-Monitor.h"

//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

//----------------------------------------------------------------------------------------    
//
//
//----------------------------------------------------------------------------------------    
int                 listenSocket = -1;
int                 clientSocket = -1;

constexpr int       HTTP_PORT = 8080;

constexpr size_t    REQUEST_SIZE  = 2048;
constexpr size_t    RESPONSE_SIZE = 16384;

char                requestBuffer[ REQUEST_SIZE ];
size_t              requestLength = 0;

char                responseBuffer[ RESPONSE_SIZE ];
size_t              responseLength = 0;
size_t              responseSent = 0;

//----------------------------------------------------------------------------------------
// A little helper to put the socket in non-blocking mode.
//
//----------------------------------------------------------------------------------------
bool setNonBlocking( int fd ) {

    int flags = fcntl( fd, F_GETFL, 0 );
    if ( flags < 0 ) return ( false );

    return ( fcntl( fd, F_SETFL, flags | O_NONBLOCK ) == 0 );
}

} // namespace


//----------------------------------------------------------------------------------------
// "httpServerOpen" creates the listener port. 
//
//----------------------------------------------------------------------------------------
bool httpServerOpen( void ) {

    listenSocket = socket( AF_INET, SOCK_STREAM, 0 );

    if ( listenSocket < 0 ) {

        perror( "HTTP socket" );
        return ( false );
    }

    int reuse = 1;

    setsockopt( listenSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof( reuse ));

    if ( ! setNonBlocking( listenSocket )) {

        perror( "HTTP non-blocking" );
        close( listenSocket );
        listenSocket = -1;
        return ( false );
    }

    sockaddr_in address = { };

    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = htonl( INADDR_ANY );
    address.sin_port        = htons( HTTP_PORT );

    if ( bind( listenSocket,
               reinterpret_cast<sockaddr *>( &address ),
               sizeof( address )) < 0 ) {

        perror( "HTTP bind" );
        close( listenSocket );
        listenSocket = -1;
        return ( false );
    }

    if ( listen( listenSocket, 5 ) < 0 ) {

        perror( "HTTP listen" );
        close( listenSocket );
        listenSocket = -1;
        return ( false );
    }

    if ( getVerboseFlag( )) {

        printf( "HTTP server listening on port %d\n", HTTP_PORT );
    }

    return ( true );
}

//----------------------------------------------------------------------------------------
// "httpServerProcess" is the central routine for accepting HTTP requests. It 
// is called repeatedly by the main loop. The routine accepts one client, 
// collects the HTTP request until it finds the terminating blank line 
// (\r\n\r\n) and then calls the handler and sends the response.
//
// A small qualification: this prototype handles simple GET requests with no 
// request body. It accumulates the HTTP headers, and it remembers partial 
// response sends. Later we can add request validation, timeouts and better 
// error responses.
//
//----------------------------------------------------------------------------------------
void httpServerProcess( void ) {

    // Accept a new client if we don't already have one.

    if ( clientSocket < 0 ) {

        clientSocket = accept( listenSocket, nullptr, nullptr );

        if ( clientSocket < 0 ) {

            if (( errno == EAGAIN ) || ( errno == EWOULDBLOCK )) return;

            perror( "HTTP accept" );
            return;
        }

        if ( ! setNonBlocking( clientSocket )) {

            perror( "Set non-blocking" );
            close( clientSocket );
            clientSocket = -1;
            return;
        }

        // Avoid SIGPIPE if a client disconnects while we are sending.

        int enabled = 1;
        setsockopt( clientSocket, SOL_SOCKET, SO_NOSIGPIPE,
                    &enabled, sizeof( enabled ));

        requestLength  = 0;
        responseLength = 0;
        responseSent   = 0;
    }

    // Receive the request, unless we already have a response to send.
    
    if ( responseLength == 0 ) {

        ssize_t n = recv( clientSocket,
                          requestBuffer + requestLength,
                          REQUEST_SIZE - requestLength - 1,
                          0
                        );

        if ( n > 0 ) {

            requestLength += static_cast<size_t>( n );
            requestBuffer[ requestLength ] = '\0';

            if ( strstr( requestBuffer, "\r\n\r\n" ) == nullptr ) {

                if ( requestLength >= REQUEST_SIZE - 1 ) {

                    close( clientSocket );
                    clientSocket = -1;
                }

                return;
            }

            // We have received the complete HTTP request header.

            if ( ! httpRequestHandler(
                     requestBuffer,
                     responseBuffer,
                     RESPONSE_SIZE,
                     &responseLength )) {

                close( clientSocket );
                clientSocket = -1;
                return;
            }
        }
        else if ( n == 0 ) {

            // Client disconnected.

            close( clientSocket );
            clientSocket = -1;
            return;
        }
        else {

            if (( errno == EAGAIN ) || ( errno == EWOULDBLOCK )) return;

            perror( "HTTP receive" );
            close( clientSocket );
            clientSocket = -1;
            return;
        }
    }

    // Send the response. A non-blocking send may transmit only part of it.
    
    if ( responseSent < responseLength ) {

        ssize_t n = send( clientSocket,
                          responseBuffer + responseSent,
                          responseLength - responseSent,
                          0
                        );

        if ( n > 0 ) {

            responseSent += static_cast<size_t>( n );
        }
        else if ( n < 0 ) {

            if (( errno == EAGAIN ) || ( errno == EWOULDBLOCK )) return;

            perror( "HTTP send" );
            close( clientSocket );
            clientSocket = -1;
            return;
        }
    }

    // Response completely sent.

    if ( responseSent == responseLength ) {

        close( clientSocket );
        clientSocket = -1;
    }
}

//----------------------------------------------------------------------------------------
// "httpServerClose" releases our listening port. If a client connection was
// active too, it is also released.
//
//----------------------------------------------------------------------------------------
void httpServerClose( void ) {

    if ( clientSocket >= 0 ) {

        close( clientSocket );
        clientSocket = -1;
    }

    if ( listenSocket >= 0 ) {

        close( listenSocket );
        listenSocket = -1;
    }
}
