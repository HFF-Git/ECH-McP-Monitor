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


// ??? we need to work in the language locale. It affects not only date and 
// time strings, bit also the string the web page templates.
//
// #include <locale.h>
//
// English
// setlocale(LC_TIME, "en_US.UTF-8");
//
// German
// setlocale(LC_TIME, "de_DE.UTF-8");


//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

//----------------------------------------------------------------------------------------
// Our DepartureBoard display is constructed from three text strings. The first
// is the pageHeader. This header also contains all the style sheet information
// so that we get a nice data layout. 
//   
// The header template has two strings to put in, which are the date and time.
//----------------------------------------------------------------------------------------
static const char *pageHeader =

    "<!DOCTYPE html>"
    "<html lang=\"de\">"
    "<head>"
    "<meta charset=\"UTF-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
    "<title>Abfahrt</title>"

    "<style>"
    "* {"
    "box-sizing: border-box;"
    "}"

    "body {"
        "margin: 0;"
        "padding: 20px;"
        "background: #101820;"
        "color: #ffffff;"
        "font-family: Arial, sans-serif;"
    "}"

    ".board {"
        "max-width: 1200px;"
        "margin: auto;"
    "}"

    ".header {"
        "display: flex;"
        "justify-content: space-between;"
        "align-items: center;"
        "margin-bottom: 20px;"
    "}"

    ".title {"
        "font-size: 32px;"
        "font-weight: bold;"
    "}"

    ".subtitle {"
        "color: #aab8c5;"
        "font-size: 14px;"
    "}"

    ".clock {"
        "color: #ffd43b;"
        "font-size: 32px;"
        "text-align: right;"
    "}"

    ".date {"
        "color: #aab8c5;"
        "font-size: 12px;"
    "}"

    ".columns, .departure {"
        "display: grid;"
        "grid-template-columns: 100px minmax(0, 1fr) 100px 55px;"
        "align-items: center;"
        "gap: 12px;"
    "}"

    ".columns {"
        "color: #aab8c5;"
        "font-size: 12px;"
        "font-weight: bold;"
        "border-bottom: 1px solid #52606b;"
        "padding: 10px 0;"
    "}"

    ".departure {"
        "padding: 12px 0;"
        "border-bottom: 1px solid #35434f;"
    "}"

    ".train {"
        "color: #ffd43b;"
        "font-weight: bold;"
    "}"

    ".destination {"
        "font-size: 18px;"
        "font-weight: bold;"
    "}"

    ".stops {"
        "color: #aab8c5;"
        "font-size: 13px;"
        "margin-top: 4px;"
    "}"

    ".time {"
        "font-size: 22px;"
        "font-weight: bold;"
    "}"

    ".platform {"
        "background: #ffd43b;"
        "color: #101820;"
        "font-weight: bold;"
        "text-align: center;"
        "padding: 6px;"
        "border-radius: 3px;"
    "}"

    "@media (max-width: 600px) {"

        "body {"
            "padding: 10px;"
        "}"

        ".columns, .departure {"
            "grid-template-columns: 65px minmax(0, 1fr) 65px 35px;"
            "gap: 6px;"
        "}"

        ".destination {"
            "font-size: 15px;"
        "}"

        ".stops {"
            "font-size: 11px;"
        "}"

        ".time {"
            "font-size: 17px;"
        "}"

    "}"

    "</style>"
    "</head>"

    "<body>"
    "<div class=\"board\">"

    "<div class=\"header\">"
        "<div>"
            "<div class=\"title\">Abfahrt</div>"
            "<div class=\"subtitle\">"
                "Departure board &middot; Gleis&uuml;bersicht"
            "</div>"
        "</div>"

        "<div>"
            "<div class=\"clock\">%s</div>"
            "<div class=\"date\">"
                "%s"
            "</div>"
        "</div>"
    "</div>"

    "<div class=\"columns\">"
        "<div>ZUG</div>"
        "<div>ZIEL / ZWISCHENHALTE</div>"
        "<div>ABFAHRT</div>"
        "<div>GL.</div>"
    "</div>";

//----------------------------------------------------------------------------------------
// The departureRow defines how a departure row should looks like. It used
// the style we defined in the header.
//
//----------------------------------------------------------------------------------------
static const char *departureRow = 

    "<div class=\"departure\">"
    "<div class=\"train\">%s</div>"
    "<div>"
    "<div class=\"destination\">%s</div>"
    "<div class=\"stops\">%s</div>"
    "</div>"
    "<div class=\"time\">%s</div>"
    "<div class=\"platform\">%s</div>"
    "</div>\n";

//----------------------------------------------------------------------------------------
// And here is he closing pitcher.
//
//----------------------------------------------------------------------------------------
static const char *pageFooter =

    "</div>"
    "</body>"
    "</html>";

//----------------------------------------------------------------------------------------
// Local variables.
//
//----------------------------------------------------------------------------------------
CabDictionary cabDictionary;
DepartureMap  departureMap;
char          webPage[ 16000 ];

//----------------------------------------------------------------------------------------
//
//   
//----------------------------------------------------------------------------------------
void initCabDictionary( ) {

    cabDictionary.cabHwm = 0;
}

//----------------------------------------------------------------------------------------
//
//   
//----------------------------------------------------------------------------------------
void setupDepartureMap( ) {

    departureMap = {

        .hwm = 4,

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
//
//   
//----------------------------------------------------------------------------------------
void initDepartureMap( ) {

    setupDepartureMap( );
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
// dictionary. Note that the names are NOT zero terminated. We just pass 
// the pointers to the fields, entering the data is aware of this fact.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket20( const uint8_t *data, unsigned length, void *context ) {

    uint16_t cabId = ( static_cast<uint16_t>( data[ 3 ] << 8 )) |
                     ( static_cast<uint16_t>( data[ 2 ] ));

    enterCabEntry( cabId,
                   reinterpret_cast<const char *>( &data[ 4 ] ),
                   reinterpret_cast<const char *>( &data[ 18 ] ));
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
// Packet 25: Model Time. We simply update our values in the departure map.
//
//----------------------------------------------------------------------------------------
void handleMcpPacket25( const uint8_t *data, unsigned length, void *context ) {

    departureMap.hours      = data[ 2 ];
    departureMap.minutes    = data[ 3 ];
    departureMap.seconds    = data[ 4 ];
    departureMap.timeScale  = data[ 5 ];
}

//----------------------------------------------------------------------------------------
// Build the page header. The header template contains the web page intro, 
// the CSS style sheet and two place holders for date and time. We build the
// date string from the actual time. The model time is coming from an McP
// packet.
//
//----------------------------------------------------------------------------------------
int buildPageHeader( char *head, size_t headSize ) {

    int         pos     = 0;
    time_t      now     = time( nullptr );
    struct tm   *today  = localtime( &now );
    char        dateStr[ 32 ];
    char        dayStr[4];

    const char *timeStr = "13:37";

    strftime( dateStr, sizeof( dateStr ), "%A, %B", today);
    snprintf(dayStr, sizeof( dayStr ), " %d", today->tm_mday );
    strcat( dateStr, dayStr );
   
    pos += snprintf( head + pos, 
                     headSize - static_cast<size_t>( pos ), 
                     pageHeader, 
                     timeStr, 
                     dateStr );

    return( pos );
}

//----------------------------------------------------------------------------------------
// Build the page footer.
//
//----------------------------------------------------------------------------------------
int buildPageFooter( char *footer, size_t footerSize ) {

    int pos = 0;

    pos += snprintf( footer  + pos, 
                     footerSize - static_cast<size_t>( pos ), 
                     "%s", 
                     pageFooter );

    return( pos );
}

//----------------------------------------------------------------------------------------
// The HTTP body contains the actual web page content. We construct with a 
// series of snprintf calls the text string.
//
//----------------------------------------------------------------------------------------
int buildHttpBody( char *body, size_t bodySize ) {

    int pos = 0;

    #if 0

    pos = snprintf( body, bodySize, "Hello from ECH-McP-Monitor!\n" );

    #else 

    pos += buildPageHeader( body + pos, bodySize - static_cast<size_t>( pos ));

    for (int i = 0; i < departureMap.hwm; i++) {

        int n = snprintf( body + pos,
                          bodySize - static_cast<size_t>( pos ),
                          departureRow,
                          departureMap.map[i].train,
                          departureMap.map[i].destination,
                          departureMap.map[i].stops,
                          departureMap.map[i].departure,
                          departureMap.map[i].platform
        );

        if (( n < 0 ) || 
            ( static_cast<size_t>( n ) >= bodySize - static_cast<size_t>( pos ))) 
            return -1;

        pos += n;
    }

    pos += buildPageFooter( body + pos,bodySize - static_cast<size_t>( pos )); 

    #endif

    return( pos );
}

//----------------------------------------------------------------------------------------
// "buildHttpResponse" assembles the complete HTTP packet. It build the header 
// and includes the body string. We are passed the response buffer, its size, 
// the body text and its length. After assembly, we return the number of bytes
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
        "Content-Type: text/html; charset=utf-8\r\n"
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
// Initialize the data display data structures.
//
//----------------------------------------------------------------------------------------
void initDataDisplay( ) {

    initCabDictionary( );
    initDepartureMap( );
}

//----------------------------------------------------------------------------------------
// Once we got a valid packet, the handler dispatches it to the respective
// packet type handler.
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

    *responseLength = 0;

    int len = buildHttpBody( webPage, sizeof( webPage ));

    if ( len < 0 ) return( false );

    len = buildHttpResponse( response,
                             responseSize,
                             webPage,
                             static_cast<size_t>( len )
    );

    if ( len < 0 || static_cast<size_t>( len ) >= responseSize )
        return( false );

    *responseLength = static_cast<size_t>( len );

    return( true );
}