//----------------------------------------------------------------------------------------
//
//  ECH-Mcp-Monitor - Serial Line Communication
//
//----------------------------------------------------------------------------------------
// ...
//
//----------------------------------------------------------------------------------------
//
//  ECH-Mcp-Monitor - Packet Parser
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
#include "ECH-McP-Monitor.h"

//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
static int fSerial = -1;


}; // namespace


//----------------------------------------------------------------------------------------
// 
// Open and configure a serial port.
//
// Start with a clean configuration. 
// 115200 baud.
// 8 data bits
// no parity
// 1 stop bit
// No parity.
// One stop bit.
// No hardware flow control.
// 
// Raw input.
// 
//  We don't want the terminal driver interpreting any
//  characters. Every received byte must reach us unchanged.
//
//  Read one byte at a time.
//
//      VMIN = 1 means read() waits until at least one byte is available.
//      VTIME = 0 means no timeout.
//
// Discard anything that was already in the input buffer.
//
//
// Example:
//
//     serial_open("/dev/ttyUSB0");
//
//----------------------------------------------------------------------------------------
bool serialOpen( const char *device ) {

    struct termios tio;

    fSerial = open(device, O_RDONLY | O_NOCTTY);

    if (fSerial < 0) {
        perror("open serial port");
        return false;
    }

    if ( tcgetattr( fSerial, &tio ) < 0) {

        perror( "tcgetattr" );
        close( fSerial );
        fSerial = -1;
        return ( false );
    }

    memset(&tio, 0, sizeof(tio));
    cfsetispeed(&tio, B115200);
    cfsetospeed(&tio, B115200);

    tio.c_cflag         = B115200 | CS8 | CLOCAL | CREAD;
    tio.c_cflag         &= static_cast<tcflag_t> ( ~(PARENB | CSTOPB | CRTSCTS));
    tio.c_iflag         = 0;
    tio.c_oflag         = 0;
    tio.c_lflag         = 0;
    tio.c_cc[ VMIN ]    = 1;
    tio.c_cc[ VTIME ]   = 0;

    if ( tcsetattr( fSerial, TCSANOW, &tio ) < 0 ) {

        perror( "tcsetattr" );
        close( fSerial );
        fSerial = -1;
        return ( false );
    }

    tcflush( fSerial, TCIFLUSH );
    return ( true );
}

//----------------------------------------------------------------------------------------
// Close the serial port. 
// 
//----------------------------------------------------------------------------------------
void serialClose( void ) {

    if ( fSerial >= 0 ) {

        close( fSerial );
        fSerial = -1;
    }
}

//----------------------------------------------------------------------------------------
// Read exactly one byte.
//
//----------------------------------------------------------------------------------------
bool serialGetByte( uint8_t *byte ) {
    
    ssize_t n;

    do {
        
        n = read( fSerial, byte, 1 );
    
    } while (( n < 0 ) && ( errno == EINTR ));

    if ( n == 1 ) return ( true );
    if ( n < 0 ) perror( "serial read" );
    return ( false );
}
