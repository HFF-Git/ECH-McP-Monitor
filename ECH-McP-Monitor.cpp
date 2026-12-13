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
//
//
//----------------------------------------------------------------------------------------
int setupProcessing( ) {

    bool pStat = openInFile( getInFile( ));
    if ( ! pStat ) return( 1 );
    
    if ( getVerboseFlag( )) {
        
        fprintf( stderr, "Start processing\n" );
    }

    parserInit( packetHandler, nullptr );

    // ??? setup raylib...

    return( 0 );
}

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
int finishProcessing( ) {

    closeInFile( );

    // ??? close raylib ?

    if ( getDebugModeFlag( )) {

        fprintf( stdout, "hit any key to terminate..." );
        fgetc( stdin );
    }

    return ( 0 );
}

//----------------------------------------------------------------------------------------
//
// ??? for now we just process the bytes...
// ??? how to divide between callback, parser and this file ?
//----------------------------------------------------------------------------------------
int processData( ) {

    parserProcessBytes( );
    return( 0 );


#if 0

    while ( ! WindowShouldClose( )) {

        uint8_t byte;

        while ( true ) {

            InputResult result = inFileGetByte( &byte );

            if ( result == INPUT_BYTE_AVAILABLE ) {

                packetParserAddByte( byte );
            }
            else if ( result == INPUT_NO_DATA ) {
                break;
            }
            else if ( result == INPUT_END_OF_FILE ) {
                // Debug input has finished.
                break;
            }
            else {
                // Handle input error.
                break;
            }
        }

        BeginDrawing( );
        displayDraw( );
        EndDrawing( );
    }
    #endif
}


//----------------------------------------------------------------------------------------
// Main entry point. 
//
//----------------------------------------------------------------------------------------
int main( int argc, char *argv[ ] ) {

    CmdLineResult cStat = processCmdLineOptions( argc, argv );
    if ( cStat != CMD_LINE_OK ) return( 1 );

    if ( setupProcessing( ) == 0 ) processData( );
    return( finishProcessing( ));
}
