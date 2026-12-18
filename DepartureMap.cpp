//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - DepartureMap
//
//----------------------------------------------------------------------------------------
// "DepartureMap" contains the data structures and routines for our departure map.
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

//----------------------------------------------------------------------------------------
// The application maintains a Cab Dictionary with the cabId ( "Fahrtregler" )
// and the configured cab name and train name. It is a sorted table which we
// need to look up the names for the cabId.
//
//----------------------------------------------------------------------------------------
constexpr unsigned MCP_NAME_SIZE        = 16;
constexpr unsigned MCP_MAX_CAB_ENTRIES  = 256;

//----------------------------------------------------------------------------------------
// "CabInfo" is a dictionary for cabIds. They are called "Fahrtregler" in the
// McP speak. We just have an array of cabIds and keep the engine name and 
// train name. We get these names from the McP packet type 20.
//
// The dictionary is a simple sorted array, we do a binary search when we need
// the names.
//   
//----------------------------------------------------------------------------------------
struct CabInfo {

    uint16_t cabId;
    char     cabName[ MCP_NAME_SIZE ];
    char     trainName[ MCP_NAME_SIZE ];
};

struct CabDictionary {

    uint16_t cabHwm;
    CabInfo  map[ MCP_MAX_CAB_ENTRIES ];

};

//----------------------------------------------------------------------------------------
// Local variables.
//
//----------------------------------------------------------------------------------------
CabDictionary cabDictionary;
DepartureMap  departureMap;

//----------------------------------------------------------------------------------------
// Setup Cab Dictionary.
//   
//----------------------------------------------------------------------------------------
void setupCabDictionary( ) {

    cabDictionary.cabHwm = 0;
    memset( cabDictionary.map, 0, sizeof( cabDictionary.map ));
}

//----------------------------------------------------------------------------------------
// Setup Departure Map.
//   
// ??? for now fake it....
//----------------------------------------------------------------------------------------
void setupDepartureMap( ) {

    departureMap = {

        .hours      = 15,
        .minutes    = 10,
        .seconds    = 0,
        .timeScale  = 0,
        .hwm        = 4,

        .map = {

            {
                .engine      = "",
                .train       = "ICE 597",
                .destination = "Hamburg Hbf",
                .stops       = "Hannover",
                .departure   = "12:04",
                .platform    = "4"
            },

            {
                .engine      = "",
                .train       = "RE 45",
                .destination = "Heidelberg Hbf",
                .stops       = "Bretten",
                .departure   = "12:12",
                .platform    = "2"
            },

            {
                .engine      = "",
                .train       = "MEX 17",
                .destination = "Stuttgart Hbf",
                .stops       = "Pforzheim",
                .departure   = "12:19",
                .platform    = "5"
            },

            {
                .engine      = "",
                .train       = "RE 73",
                .destination = "Karlsruhe Hbf",
                .stops       = "Durlach",
                .departure   = "12:34",
                .platform    = "1"
            }
        }
    };
}

//----------------------------------------------------------------------------------------
// Look up a cab by its ID. We return an index of the entry found or a -1 if
// not found.
//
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
// Enter or update a cab entry. Existing entries are updated in place. New 
// entries are inserted in sorted order.
//
//----------------------------------------------------------------------------------------
bool enterCabEntry( uint16_t cabId, 
                    const char *cabName, 
                    const char *trainName ) {

    int index = lookupCab( cabId );

    // Existing entry: update in place.

    if ( index >= 0 ) {

        CabInfo *entry = &cabDictionary.map[ index ];

        strncpy( entry -> cabName, cabName, MCP_NAME_SIZE - 1 );
        entry -> cabName[ MCP_NAME_SIZE - 2 ] = '\0';
        entry -> cabName[ MCP_NAME_SIZE - 1 ] = '\0';

        strncpy( entry -> trainName, trainName, MCP_NAME_SIZE - 1 );
        entry -> cabName[ MCP_NAME_SIZE - 2 ] = '\0';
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

    strncpy( entry -> cabName, cabName, MCP_NAME_SIZE - 1 );
    entry->cabName[ MCP_NAME_SIZE - 2 ] = '\0';
    entry->cabName[ MCP_NAME_SIZE - 1 ] = '\0';

    strncpy( entry -> trainName, trainName, MCP_NAME_SIZE - 1 );
    entry->cabName[ MCP_NAME_SIZE - 2 ] = '\0';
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
//
//
//----------------------------------------------------------------------------------------

// ??? need some routines to insert a new line in the departure map, shifting
// out the old. Also, check if it is just an update on the train displayed.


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

    enterCabEntry( cabId,
                   reinterpret_cast<const char *>( &data[ 4 ] ),
                   reinterpret_cast<const char *>( &data[ 18 ] ));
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

    departureMap.hours      = data[ 2 ];
    departureMap.minutes    = data[ 3 ];
    departureMap.seconds    = data[ 4 ];
    departureMap.timeScale  = data[ 5 ];
}

} // namespace

//----------------------------------------------------------------------------------------
// Initialize the data display data structures.
//
//----------------------------------------------------------------------------------------
void initDeparturMap( ) {

    setupCabDictionary( );
    setupDepartureMap( );
}

//----------------------------------------------------------------------------------------
// Getter function.
//
//----------------------------------------------------------------------------------------
DepartureMap *getDepartureMap( ) {

    return( &departureMap );
}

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
