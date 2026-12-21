
//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - Train Map
//
//----------------------------------------------------------------------------------------
// The train map is the data structure to keep all static train data. The data
// is read in at program start from the "trainfile" command line parameter. A
// train not defined in this map does not exist. A train info item contains
// the cabId ( McP Fahrtregler ), the engine and train name, the destination 
// and perhaps some stops on the way to destination.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Train Map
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
// Global variable.
//
//----------------------------------------------------------------------------------------
TrainMap trainMap;

//----------------------------------------------------------------------------------------
// Skip whitespace
//
//----------------------------------------------------------------------------------------
static char *skipSpaces( char *p ) {

    while ( *p && isspace(static_cast<int>( *p ))) p++;
    return p;
}

//----------------------------------------------------------------------------------------
// Read a quoted string. The data in the train are tokens enclosed by quotation
// marks to support blanks in the token.
//
//----------------------------------------------------------------------------------------
static bool readQuoted( char **src, char *dst, int dstSize ) {

    char *p = skipSpaces( *src );

    if ( *p != '"' ) return ( false );

    p++;

    int n = 0;

    while (( *p ) && ( *p != '"' )) {

        char c = *p++;

        // Handle escaped characters

        if ( c == '\\' && *p ) {

            c = *p++;

            if (( c != '"' ) && ( c != '\\' )) return ( false );
        }

        if ( n >= dstSize - 1 ) return ( false );

        dst[ n++ ] = c;
    }

    if ( *p != '"' ) return ( false );

    dst[ n ] = '\0';
    *src = p + 1;

    return ( true );
}

///----------------------------------------------------------------------------------------
// Parse one configuration line. A line starts withe the cabId followed by 
// the string tokens. For comfort, blanks are skipped and a line starting with
// a "#" is treated as comment.
//
//----------------------------------------------------------------------------------------
static bool parseTrainLine( char *line, TrainInfo *info ) {

    char *p = skipSpaces( line );

    // Empty line or comment

    if (( *p == '\0' ) || ( *p == '#' )) return ( false );

    // Read cabId

    char          *end  = nullptr;
    unsigned long cabId = strtoul( p, &end, 10 );

    if (( p == end ) || ( errno != 0 ) || ( cabId > 65535 ))
        return ( false );

    if ( *end && !isspace( static_cast<int>( *end )))
        return ( false );

    info -> cabId = static_cast<uint16_t>( cabId );

    p = end;

    // Read fields

    if ( !readQuoted( &p, info -> engine, sizeof( info->engine )))
        return ( false );

    if ( !readQuoted( &p, info -> train, sizeof( info->train )))
        return ( false );

    if ( !readQuoted( &p, info -> destination, sizeof( info->destination )))
        return ( false );

    if ( !readQuoted( &p, info -> stops, sizeof( info->stops  )))
        return ( false );

    // Nothing except whitespace may follow

    p = skipSpaces( p );

    return ( *p == '\0' );
}

//----------------------------------------------------------------------------------------
// Compare two train records (for qsort)
//
//----------------------------------------------------------------------------------------
int compareTrain( const void *a, const void *b ) {

    const TrainInfo *ta = static_cast<const TrainInfo *>( a );
    const TrainInfo *tb = static_cast<const TrainInfo *>( b );

    if ( ta->cabId < tb->cabId ) return ( -1 );
    if ( ta->cabId > tb->cabId ) return ( 1 );
    return 0;
}

} // namespace

//----------------------------------------------------------------------------------------
// Load train configuration
//
//----------------------------------------------------------------------------------------
bool loadTrainMap( const char *filename ) {

    trainMap.hwm = 0;

    FILE *file = fopen( filename, "r" );

    if ( file == nullptr ) {

        perror( "Train Map open" );
        return ( false );
    }

    TrainMap temp = { };

    char line[ 256 ];
    int lineNumber = 0;

    while ( fgets( line, sizeof( line ), file ) != nullptr ) {

        ++lineNumber;

        // Check for incomplete line

        if (( strchr( line, '\n' ) == nullptr ) && ( !feof( file ))) {

            fprintf( stderr, "Line too long at line %d\n", lineNumber );
            fclose( file );
            return ( false );
        }

        char *p = skipSpaces( line );

        // Ignore empty lines and comments

        if (( *p == '\0' ) || ( *p == '#' )) continue;

        // Check capacity

        if ( temp.hwm >= MCP_MAX_TRAINS ) {

            fprintf( stderr, "Too many trains in TrainMap file\n" );
            fclose( file );
            return ( false );
        }

        TrainInfo info = { };

        if ( ! parseTrainLine( line, &info )) {

            fprintf( stderr, "Invalid record at line %d\n", lineNumber );
            fclose( file );
            return false;
        }

        temp.map[ temp.hwm++ ] = info;
    }

    if ( ferror( file )) {

        perror( "TrainMap file read error" );
        fclose( file );
        return ( false );
    }

    // All done, close the file

    fclose( file );

    // Sort by cabId

    qsort( temp.map, temp.hwm, sizeof( TrainInfo ), compareTrain );

    // Check duplicate cab IDs

    for ( unsigned i = 1; i < temp.hwm; ++i ) {

        if ( temp.map[ i - 1 ].cabId == temp.map[ i ].cabId ) {

            fprintf( stderr, "Duplicate cabId: %d",
                          temp.map[ i ].cabId );

            return ( false );
        }
    }

    // Commit map

    trainMap = temp;
    return ( true );
}

//----------------------------------------------------------------------------------------
// Find train by cabId. We do a binary search on the sorted table.
//
//----------------------------------------------------------------------------------------
TrainInfo *lookupTrain( uint16_t cabId ) {

    int low  = 0;
    int high = static_cast<int>( trainMap.hwm - 1 );

    while ( low <= high ) {

        int mid = ( low + high ) / 2;

        if ( trainMap.map[ mid ].cabId == cabId )
            return &trainMap.map[ mid ];

        if ( trainMap.map[ mid ].cabId < cabId )
            low = mid + 1;
        else
            high = mid - 1;
    }

    return nullptr;
}

//----------------------------------------------------------------------------------------
// Getter to the train map.
//
//----------------------------------------------------------------------------------------
TrainMap *getTrainMap( )  {

    return ( &trainMap );
}

