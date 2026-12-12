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


}; // namespace

//----------------------------------------------------------------------------------------
// A simple packet handler for initial debug ....
//
//----------------------------------------------------------------------------------------
void packetHandler( const uint8_t *data, unsigned length, void *context ) {

    printf( "Received packet: %u bytes\n", length );

    for ( unsigned i = 0; i < length; i++ ) {

        printf( "0x%02X ", data[ i ] );
    }

    printf( "\n" );
}