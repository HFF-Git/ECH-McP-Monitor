//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Main Program
//
//----------------------------------------------------------------------------------------
// The McP monitor is a little program that analyses a stream of data bytes 
// send from the McP hardware program to the McP manager. It is a serial 
// protocol of data grouped in packets. The recognized packets are passed to a 
// packet analyzer callback.
//
// For debugging purposes, the input could also come from an ascii input file.
// See the "inFileCom" file for more details.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Main Program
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
// Include files.
//
//----------------------------------------------------------------------------------------
#include "ECH-McP-Monitor.h"

//----------------------------------------------------------------------------------------
// Setup the application. We execute the setup routines of each subsystem.
//
//----------------------------------------------------------------------------------------
int setupProcessing( ) {

    bool pStat = openInFile( getInFile( ));
    if ( ! pStat ) return( 2 );

    pStat = loadTrainMap( getTrainMapFile( ));
    if ( ! pStat ) return( 3 );

    pStat = parserInit( mcpPacketHandler );
    if ( ! pStat ) return( 4 );

    pStat = httpServerOpen( );
    if ( ! pStat ) return( 5 );

    pStat = initDepartureMap( );
    if ( ! pStat ) return( 6 );

    return( 0 );
}

//----------------------------------------------------------------------------------------
// On application exit, close all files. 
//
//----------------------------------------------------------------------------------------
int finishProcessing( ) {

    closeInFile( );
    httpServerClose( );
    return ( 0 );
}

//----------------------------------------------------------------------------------------
// Main entry point. After processing the command line options and setting up
// the connections, we enter a loop to receive bytes fro the serial stream and
// HTTP requests from display clients.
//
// ??? how do we ever stop ?
//----------------------------------------------------------------------------------------
int main( int argc, char *argv[ ] ) {

    CmdLineResult cStat = processCmdLineOptions( argc, argv );
    if ( cStat != CMD_LINE_OK ) return( 1 );

    if ( setupProcessing( ) != 0 ) return( 1 );

    while ( true ) {

        parserProcessBytes( );
        httpServerProcess( );
    }
    
    return( finishProcessing( ));
}
