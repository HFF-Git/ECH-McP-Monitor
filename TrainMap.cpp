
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
#include "ECH-McP-Monitor.h"


//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

    constexpr int MAX_TRAINS = 256;


} // namespace

//----------------------------------------------------------------------------------------
// Initialize train map
//
//----------------------------------------------------------------------------------------
void initTrainMap( TrainMap &tm ) {

    tm.hwm = 0;
}

//----------------------------------------------------------------------------------------
// Skip whitespace
//
//----------------------------------------------------------------------------------------
static char *skipSpaces( char *p )
{
    while ( *p && isspace( (unsigned char)*p ) )
        ++p;

    return p;
}

//----------------------------------------------------------------------------------------
// Read a quoted string
//
//----------------------------------------------------------------------------------------
static bool readQuoted( char **src, char *dst, int dstSize )
{
    char *p = skipSpaces( *src );

    if ( *p != '"' )
        return false;

    ++p;

    int n = 0;

    while ( *p && *p != '"' ) {

        char c = *p++;

        // Handle escaped characters

        if ( c == '\\' && *p ) {

            c = *p++;

            if ( c != '"' && c != '\\' )
                return false;
        }

        if ( n >= dstSize - 1 )
            return false;

        dst[ n++ ] = c;
    }

    if ( *p != '"' )
        return false;

    dst[ n ] = '\0';

    *src = p + 1;

    return true;
}

///----------------------------------------------------------------------------------------
// Parse one configuration line
//
//----------------------------------------------------------------------------------------
static bool parseTrain( char *line, TrainInfo *info )
{
    char *p = skipSpaces( line );

    // Empty line or comment

    if ( *p == '\0' || *p == '#' )
        return false;

    // Read cabId

    errno = 0;

    char *end;

    unsigned long cabId = strtoul( p, &end, 10 );

    if ( p == end || errno != 0 || cabId > 65535 )
        return false;

    if ( *end && !isspace( (unsigned char)*end ) )
        return false;

    info->cabId = (uint16_t) cabId;

    p = end;

    // Read fields

    if ( !readQuoted( &p, info->engine, sizeof( info->engine ) ) )
        return false;

    if ( !readQuoted( &p, info->train, sizeof( info->train ) ) )
        return false;

    if ( !readQuoted( &p, info->destination, sizeof( info->destination ) ) )
        return false;

    if ( !readQuoted( &p, info->stops, sizeof( info->stops ) ) )
        return false;

    // Nothing except whitespace may follow

    p = skipSpaces( p );

    return *p == '\0';
}

//----------------------------------------------------------------------------------------
// Compare two train records (for qsort)
//
//----------------------------------------------------------------------------------------
static int compareTrain( const void *a, const void *b )
{
    const TrainInfo *ta = (const TrainInfo *) a;
    const TrainInfo *tb = (const TrainInfo *) b;

    if ( ta->cabId < tb->cabId )
        return -1;

    if ( ta->cabId > tb->cabId )
        return 1;

    return 0;
}

//----------------------------------------------------------------------------------------
// Load train configuration
//
//----------------------------------------------------------------------------------------
bool loadTrainMap( const char *filename, TrainMap &tm,
                   char *error, int errorSize )
{
    FILE *file = fopen( filename, "r" );

    if ( file == nullptr ) {

        if ( error && errorSize > 0 )
            snprintf( error, errorSize,
                      "Cannot open file: %s", filename );

        return false;
    }

    TrainMap temp = {};

    char line[ 256 ];
    int lineNumber = 0;

    while ( fgets( line, sizeof( line ), file ) != nullptr ) {

        ++lineNumber;

        // Check for incomplete line

        if ( strchr( line, '\n' ) == nullptr && !feof( file ) ) {

            if ( error && errorSize > 0 )
                snprintf( error, errorSize,
                          "Line too long at line %d", lineNumber );

            fclose( file );
            return false;
        }

        char *p = skipSpaces( line );

        // Ignore empty lines and comments

        if ( *p == '\0' || *p == '#' )
            continue;

        // Check capacity

        if ( temp.hwm >= MAX_TRAINS ) {

            if ( error && errorSize > 0 )
                snprintf( error, errorSize,
                          "Too many trains at line %d", lineNumber );

            fclose( file );
            return false;
        }

        TrainInfo info = {};

        if ( !parseTrain( line, &info ) ) {

            if ( error && errorSize > 0 )
                snprintf( error, errorSize,
                          "Invalid record at line %d", lineNumber );

            fclose( file );
            return false;
        }

        temp.map[ temp.hwm++ ] = info;
    }

    if ( ferror( file ) ) {

        if ( error && errorSize > 0 )
            snprintf( error, errorSize, "File read error" );

        fclose( file );
        return false;
    }

    fclose( file );

    // Sort by cabId

    qsort( temp.map, temp.hwm, sizeof( TrainInfo ),
           compareTrain );

    // Check duplicate cab IDs

    for ( int i = 1; i < temp.hwm; ++i ) {

        if ( temp.map[ i - 1 ].cabId == temp.map[ i ].cabId ) {

            if ( error && errorSize > 0 )
                snprintf( error, errorSize,
                          "Duplicate cabId: %u",
                          (unsigned) temp.map[ i ].cabId );

            return false;
        }
    }

    // Commit map

    tm = temp;

    if ( error && errorSize > 0 )
        error[ 0 ] = '\0';

    return true;
}

//----------------------------------------------------------------------------------------
// Find train by cabId.
//
//----------------------------------------------------------------------------------------
TrainInfo *findTrain( TrainMap &tm, uint16_t cabId )
{
    int low  = 0;
    int high = tm.hwm - 1;

    while ( low <= high ) {

        int mid = ( low + high ) / 2;

        if ( tm.map[ mid ].cabId == cabId )
            return &tm.map[ mid ];

        if ( tm.map[ mid ].cabId < cabId )
            low = mid + 1;
        else
            high = mid - 1;
    }

    return nullptr;
}

