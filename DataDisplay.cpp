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

//----------------------------------------------------------------------------------------
// Web Page size buffer.
//
//----------------------------------------------------------------------------------------
constexpr int WEP_PAGE_BUF_SIZE = 16000;

//----------------------------------------------------------------------------------------
// Our DepartureBoard display is constructed from three text strings. The first
// is the common pageHeader. This header contains all the style sheet information
// so that we get a nice data layout. 
//   
// The header template has two strings to put in, which are the date and time.
//----------------------------------------------------------------------------------------
static const char *pageHeaderCommon =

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
    "</head>";

//----------------------------------------------------------------------------------------
// The language specific part of the pageHeader. The header template has two 
// strings to put in, which are the date and time.
//----------------------------------------------------------------------------------------
static const char *pageHeaderDE =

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
            "<div>GLEIS</div>"
        "</div>";

static const char *pageHeaderEN =

    "<body>"
        "<div class=\"board\">"

        "<div class=\"header\">"
            "<div>"
                "<div class=\"title\">Departure</div>"
                "<div class=\"subtitle\">"
                    "Departure board &middot; Platform Overview"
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
            "<div>TRAIN</div>"
            "<div>DESTINATION / STOPS</div>"
            "<div>TIME</div>"
            "<div>PLATFORM</div>"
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
char webPage[ WEP_PAGE_BUF_SIZE ];

//----------------------------------------------------------------------------------------
// Build the page header. The header template contains the web page intro, 
// the CSS style sheet and two place holders for date and time. We build the
// date string from the actual time. The model time is coming from an McP
// packet. We combine system date and the McP time, locale aware.
//
//----------------------------------------------------------------------------------------
int buildPageHeader( char *head, size_t headSize ) {

    int             pos     = 0;
    time_t          now     = time( nullptr );
    struct tm       *today  = localtime( &now );
    DepartureMap    *dMap   = getDepartureMap( );

    char            dateStr[ 32 ];
    char            dayStr[ 4 ];
    char            timeStr[ 32 ];

    today -> tm_hour = static_cast<int>( dMap -> modelHours );
    today -> tm_min  = static_cast<int>( dMap -> modelMinutes );
    today -> tm_sec  = 0;

    mktime( today );
    strftime( timeStr, sizeof( timeStr ), "%H:%M", today );

    strftime( dateStr, sizeof( dateStr ), "%A, %B",  today );
    snprintf( dayStr, sizeof( dayStr ), " %d",  today -> tm_mday );
    strcat( dateStr, dayStr );
   
    pos += snprintf( head + pos, 
                     headSize - static_cast<size_t>( pos ), 
                     pageHeaderCommon, 
                     timeStr, 
                     dateStr );

    if ( getLanguageOpt( ) == LANG_GERMAN ) {

        pos += snprintf( head + pos, 
                     headSize - static_cast<size_t>( pos ), 
                     pageHeaderDE, 
                     timeStr, 
                     dateStr );
    }
    else if ( getLanguageOpt( ) == LANG_ENGLISH ) {

        pos += snprintf( head + pos, 
                     headSize - static_cast<size_t>( pos ), 
                     pageHeaderEN, 
                     timeStr, 
                     dateStr );
    }

    return( pos );
}

//----------------------------------------------------------------------------------------
// Build the page footer. This is the end of the html text string.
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
// "displayTrain" emits a line in the departure map. The data is constructed
// from the static train info and the dynamic departure info. A departure
// time of zero is shown as "--:--" with a platform of "--".
//
//----------------------------------------------------------------------------------------
int displayTrain( char *body, 
                  size_t bodySize, 
                  TrainInfo *tInfo,
                  DepartureInfo *dInfo ) {

    int n = snprintf( body,
                      bodySize,
                      departureRow,
                      tInfo -> train, 
                      tInfo -> destination,
                      tInfo -> stops,
                      "--:--",
                      "--"
                    );

    return( n );
} 

//----------------------------------------------------------------------------------------
// Emit am empty line in the departure display, i.e. a line with all fields
// shown as blanks.
//
//----------------------------------------------------------------------------------------
int clearLine( char *body, size_t bodySize ) {

    int n = snprintf( body,
                      bodySize,
                      departureRow,
                      "",
                      "",
                      "",
                      "",
                      "--" 
                );

    return( n );
}

//----------------------------------------------------------------------------------------
// The HTTP body contains the actual web page content. We construct with a 
// series of snprintf calls the text string.
//
//----------------------------------------------------------------------------------------
int buildHttpBody( char *body, size_t bodySize ) {

    DepartureMap *dMap  = getDepartureMap( );
    int          pos    = 0;
    int          n      = 0;
  
    pos += buildPageHeader( body + pos, bodySize - static_cast<size_t>( pos ));

    for ( unsigned i = 0; i < MCP_DEPART_DISPLAY_LINES; ++i ) {

        if ( i < dMap -> hwm ) {

            TrainInfo *tInfo = lookupTrain( dMap -> map[ i ].cabId );
            if ( tInfo != nullptr ) {

                n = displayTrain( body + pos,
                                  bodySize - static_cast<size_t>( pos ),
                                  tInfo,
                                  &dMap -> map[ i ] );
            }
            else {

                n = clearLine( body + pos,
                               bodySize - static_cast<size_t>( pos ) );
            }
        }
        else { 
            
            n = clearLine( body + pos,
                           bodySize - static_cast<size_t>( pos ) );
        }

        if (( n < 0 ) || ( static_cast<size_t>( n ) >= bodySize )) return ( 0 );
        pos += n;
    }

    pos += buildPageFooter( body + pos,bodySize - static_cast<size_t>( pos )); 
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