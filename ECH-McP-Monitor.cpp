//----------------------------------------------------------------------------------------
//
//  ECH-Mcp-Monitor - ...
//
//----------------------------------------------------------------------------------------
// ...
//
//----------------------------------------------------------------------------------------
//
// ECH-Mcp-Monitor - a ...
// Copyright (C) 2020 - 2026 Helmut Fieres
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
void processBytes ( ) {


    // open serial line ( or debug ) 

    parserInit( packetHandler, nullptr );

    while ( true ) {

        uint8_t byte;

        if ( ! serialGetByte( &byte )) {
            
            return;
        }
        
        parserPutByte( byte );
    }
}

//----------------------------------------------------------------------------------------
// Main entry point. 
//
//----------------------------------------------------------------------------------------

int main( int argc, char *argv[ ] ) {

     CmdLineResult rStat = processCmdLineOptions( argc, argv );
    if ( rStat != CMD_LINE_OK ) return( 1 );

    // ??? open sertial line here ? 
    // ??? or handle debug mode...

    processBytes( );

    // ??? close serial line here ?

    return( 0 );
}
