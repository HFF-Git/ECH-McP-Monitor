//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - McP Message Handler
//
//----------------------------------------------------------------------------------------
// ...
//
//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - McP Message Handler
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

//----------------------------------------------------------------------------------------
// Handle Packet 18:
//
//----------------------------------------------------------------------------------------
void handleMcpPacket18( const uint8_t *data, unsigned length ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

}

//----------------------------------------------------------------------------------------
// Handle Packet 19:
//
//----------------------------------------------------------------------------------------
void handleMcpPacket19( const uint8_t *data, unsigned length ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

}

//----------------------------------------------------------------------------------------
// Handle Packet 25: Cab Names. We enter the cab name and train name in the 
// cab dictionary. Note that the names are NOT zero terminated. We just pass 
// the pointers to the fields, entering the data is aware of this fact.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket20( const uint8_t *data, unsigned length ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

    #if 0
    enterCabEntry( cabId,
                   reinterpret_cast<const char *>( &data[ 4 ] ),
                   reinterpret_cast<const char *>( &data[ 18 ] ));
    #endif
}

//----------------------------------------------------------------------------------------
// Handle Packet 22:
//
//----------------------------------------------------------------------------------------
void handleMcpPacket22( const uint8_t *data, unsigned length ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));
}

//----------------------------------------------------------------------------------------
// Handle Packet 25: Update the model time in the departure map.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket25( const uint8_t *data, unsigned length ) {

    DepartureMap *dMap = getDepartureMap( );

    dMap -> modelHours      = data[ 2 ];
    dMap -> modelMinutes    = data[ 3 ];
    dMap -> modelSeconds    = data[ 4 ];
    dMap -> modelTimeScale  = data[ 5 ];
}

} // namespace

//----------------------------------------------------------------------------------------
// Once we got a valid packet, the handler dispatches it to the respective
// packet type handler.
//
//----------------------------------------------------------------------------------------
void mcpPacketHandler( const uint8_t *data, unsigned length ) {

    if ( getDebugModeFlag( )) {

        printf( "Received packet: %u bytes\n", length );

            for ( unsigned i = 0; i < length; i++ ) {

                printf( "0x%02X ", data[ i ] );
        }

        printf( "\n" );
    }

    switch ( data[ 0 ] ) {

        case 18: handleMcpPacket18( data, length ); break;
        case 19: handleMcpPacket19( data, length ); break;
        case 20: handleMcpPacket20( data, length ); break;
        case 22: handleMcpPacket22( data, length ); break;
        case 25: handleMcpPacket25( data, length ); break;
        default: ;
    }
}
