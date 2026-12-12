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
// Main entry point. 
//
//----------------------------------------------------------------------------------------
int main( int argc, char *argv[ ] ) {

    CmdLineResult rStat = processCmdLineOptions( argc, argv );
    if ( rStat != CMD_LINE_OK ) return( 1 );

    bool pStat = openInFile( getInFile( ));

    if ( pStat ) {

        if ( getVerboseFlag( )) {

            fprintf( stderr, "Start processing\n" );
        }

        parserProcessBytes( );
        closeInFile( );
    }

    if ( getDebugModeFlag( )) {

            fprintf( stdout, "hit any key to terminate..." );
            fgetc( stdin );
    }

    return( pStat ? 0 : 1 );
}
