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
// Local variables.
//
//----------------------------------------------------------------------------------------
DepartureMap    departureMap;
uint32_t        currentTime;

//----------------------------------------------------------------------------------------
// Setup Departure Map.
//   
// ??? for now fake it....
//----------------------------------------------------------------------------------------
void setupDepartureMap( ) {

    departureMap = {

        .modelHours      = 15,
        .modelMinutes    = 10,
        .modelSeconds    = 0,
        .modelTimeScale  = 0,
        .hwm        = 4,

        .map = {

            {
                .cabId       = 1001,
                .time        = 0,
                .platform    = 1
            },

            {
                .cabId       = 1002,
                .time        = 0,
                .platform    = 1
            },

            {
                .cabId       = 1003,
                .time        = 0,
                .platform    = 1
            },

            {
                .cabId       = 1004,
                .time        = 0,
                .platform    = 1
            }
        }
    };
}

} // namespace

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
bool initDepartureMap( ) {

    currentTime = 0;
    setupDepartureMap( );

    return ( true );
}

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
DepartureMap *getDepartureMap( ) {

    return( &departureMap );
}

//----------------------------------------------------------------------------------------
// "trainArrival" will 
//
//----------------------------------------------------------------------------------------
bool trainArrival( uint16_t cabId, uint32_t time ) {


    // Remove an existing entry for this train, if any.
    trainDeparture( cabId );

    // Check capacity.
    if ( departureMap.hwm >= MCP_MAX_DEPARTURES )
        return false;

    // Find insertion position.
    size_t pos = 0;

    while ( pos < departureMap.hwm && departureMap.map[pos].time <= time )
        ++pos;

    // Make room.
    for ( size_t i = departureMap.hwm; i > pos; --i )
        departureMap.map[i] = departureMap.map[i - 1];

    // Insert new entry.
    departureMap.map[pos].cabId = cabId;
    departureMap.map[pos].time  = time;

    ++departureMap.hwm;

    return ( true );
}

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
bool trainDeparture( uint16_t cabId ) {

    // Find train.
    size_t pos = 0;

    while ( pos < departureMap.hwm && departureMap.map[pos].cabId != cabId )
        ++pos;

    // Not found.
    if ( pos == departureMap.hwm )
        return false;

    // Close the gap.
    for ( size_t i = pos; i + 1 < departureMap.hwm; ++i )
        departureMap.map[i] = departureMap.map[i + 1];

    departureMap.hwm --;

    return( true );
}


//----------------------------------------------------------------------------------------
//
// If the scheduled time is substantially earlier than the current time, 
// assume tomorrow.
//----------------------------------------------------------------------------------------
uint32_t makeAbsoluteTime( uint8_t modelHours, uint8_t modelMinutes ) {

    uint32_t time = modelHours * 60 + modelMinutes;
    uint32_t day  = currentTime / 1440;

    if ( time < currentTime % 1440 ) day++;

    return ( day * 1440 + time );
}

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
uint8_t timeToHours( uint32_t time ) {

    return(( time % 1440 ) / 60 );
}

int8_t timeToMinutes( uint32_t time ) {

    return( time %  60 );
}


#if 0

\[
time = day \times 1440 + hour \times 60 + minute
\]

#endif