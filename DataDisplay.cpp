//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - Data Display
//
//----------------------------------------------------------------------------------------
// "DataDisplay" contains the code for producing the display of the data. We 
// create a nice graphical window and display the trains and block data.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Packet Parser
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
#include "ECH-McP-Monitor.h"

//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

CabDictionary cabDictionary;

//----------------------------------------------------------------------------------------
//
//   
//----------------------------------------------------------------------------------------
void initCabDictionary( ) {

    cabDictionary.cabHwm = 0;
}

//----------------------------------------------------------------------------------------
// Look up a cab by its ID.
//
// Returns:
//    >= 0 : index into the dictionary
//      -1 : not found
//----------------------------------------------------------------------------------------
int lookupCab( uint16_t cabId ) {

    int low  = 0;
    int high = cabDictionary.cabHwm - 1;

    while ( low <= high ) {

        int mid = ( low + high ) / 2;

        uint16_t id = cabDictionary.map[ mid ].cabId;

        if ( id == cabId )
            return mid;

        if ( id < cabId )
            low = mid + 1;
        else
            high = mid - 1;
    }

    return -1;
}

//----------------------------------------------------------------------------------------
// Enter or update a cab entry. Existing entries are updated in place.
// New entries are inserted in sorted order.
//
//----------------------------------------------------------------------------------------
bool enterCabEntry( uint16_t cabId, const char *cabName, const char *trainName ) {

    int index = lookupCab( cabId );

    // Existing entry: update in place.

    if ( index >= 0 ) {

        CabInfo *entry = &cabDictionary.map[ index ];

        strncpy( entry -> cabName, cabName, MCP_NAME_SIZE - 1 );
        entry -> cabName[ MCP_NAME_SIZE - 1 ] = '\0';

        strncpy( entry -> trainName, trainName, MCP_NAME_SIZE - 1 );
        entry -> trainName[ MCP_NAME_SIZE - 1 ] = '\0';

        return ( true );
    }

    // New entry: check available space.

    if ( cabDictionary.cabHwm >= MCP_MAX_CAB_ENTRIES ) return ( false );

    // Find insertion position.

    index = 0;

    while (( index < cabDictionary.cabHwm ) &&
           ( cabDictionary.map[ index ].cabId < cabId )) index++;

    // Make room for the new entry.

    size_t count = cabDictionary.cabHwm - static_cast<size_t>( index );

    memmove( &cabDictionary.map[ index + 1 ],
             &cabDictionary.map[ index ],
             count * sizeof( CabInfo ));

    // Initialize new entry.

    CabInfo *entry = &cabDictionary.map[ index ];

    entry -> cabId = cabId;

    strncpy( entry->cabName, cabName, MCP_NAME_SIZE - 1 );
    entry->cabName[ MCP_NAME_SIZE - 1 ] = '\0';

    strncpy( entry->trainName, trainName, MCP_NAME_SIZE - 1 );
    entry->trainName[ MCP_NAME_SIZE - 1 ] = '\0';

    // Update high water mark.

    cabDictionary.cabHwm++;

    return( true );
}

//----------------------------------------------------------------------------------------
// Return the cab name.
//
//----------------------------------------------------------------------------------------
char *getCabName( uint16_t cabId ) {

    int index = lookupCab( cabId );

    if ( index >= 0 ) return( cabDictionary.map[ index ].cabName );
    else              return( nullptr );
}

//----------------------------------------------------------------------------------------
// Return the train name.
//
//----------------------------------------------------------------------------------------
char *getTrainName( uint16_t cabId ) {

    int index = lookupCab( cabId );

    if ( index >= 0 ) return( cabDictionary.map[ index ].trainName );
    else              return( nullptr );
}

//----------------------------------------------------------------------------------------
// Packet 18:
//
//----------------------------------------------------------------------------------------
void handleMcpPacket18( const uint8_t *data, unsigned length, void *context ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

}

//----------------------------------------------------------------------------------------
// Packet 19:
//
//----------------------------------------------------------------------------------------
void handleMcpPacket19( const uint8_t *data, unsigned length, void *context ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

}

//----------------------------------------------------------------------------------------
// Packet 25: Cab Names. We enter the cab name and train name in the cab
// dictionary.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket20( const uint8_t *data, unsigned length, void *context ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

    enterCabEntry( cabId,
                   reinterpret_cast<const char *>( &data[ 5 ] ),
                   reinterpret_cast<const char *>( &data[ 19 ] ));
}

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
void handleMcpPacket22( const uint8_t *data, unsigned length, void *context ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));
}

//----------------------------------------------------------------------------------------
// Packet 25: Model Time.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket25( const uint8_t *data, unsigned length, void *context ) {

    unsigned hours      = data[ 2 ];
    unsigned minutes    = data[ 3 ];
    unsigned seconds    = data[ 4 ];
    unsigned timeScale  = data[ 5 ];

    // ??? what to do with it ?
    // ??? we could rework cab dictionary with a CabDataBase structure and store 
    // it there...
}

//----------------------------------------------------------------------------------------
//
//
//
//----------------------------------------------------------------------------------------
int buildHttpBody( char *body, size_t bodySize ) {

    int n = snprintf( body, bodySize, "Hello from ECH-McP-Monitor!\n" );

    return( n );
}

//----------------------------------------------------------------------------------------
// "buildHttpResponse" assembles the HTTP packet. It build the header and 
// includes the body string. We are passed the response buffer, its size, the
// body text and its length. After assembly, we return the number of bytes
// the response has.
//
//----------------------------------------------------------------------------------------
int buildHttpResponse( char *response,
                        size_t responseSize,
                        char *body,
                        size_t bodySize ) {

    int n = snprintf(

        response,
        responseSize,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        bodySize,
        body
    );

    return( n );
}

}; // namespace


//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
// ??? need an init routine .... 

//----------------------------------------------------------------------------------------
// A simple packet handler for initial debug ....
//
//----------------------------------------------------------------------------------------
void mcpPacketHandler( const uint8_t *data, unsigned length, void *context ) {

    if ( getDebugModeFlag( )) {

        printf( "Received packet: %u bytes\n", length );

            for ( unsigned i = 0; i < length; i++ ) {

                printf( "0x%02X ", data[ i ] );
        }

        printf( "\n" );
    }

    switch ( data[ 0 ] ) {

        case 18: handleMcpPacket18( data, length, context ); break;
        case 19: handleMcpPacket19( data, length, context ); break;
        case 20: handleMcpPacket20( data, length, context ); break;
        case 22: handleMcpPacket22( data, length, context ); break;
        case 25: handleMcpPacket25( data, length, context ); break;
        default: ;
    }
}

//----------------------------------------------------------------------------------------
// "httpRequestHandler" builds the HTTP response data. Two helper functions 
// build the body and the enclosing header.
//
//----------------------------------------------------------------------------------------
bool httpRequestHandler( const char *request,
                         char *response,
                         size_t responseSize,
                         size_t *responseLength ) {

    (void) request;  // We don't inspect the request yet.

    char text[ 1024 ];
    int  textLen = buildHttpBody( text, sizeof( text ));

    if ( textLen >= 0 ) {

        int len = buildHttpResponse( response, 
                                     responseSize, 
                                     text, 
                                     static_cast<size_t>( textLen ));

        *responseLength = static_cast<size_t>( len );
        return( true );
    }
    else return( false );
}