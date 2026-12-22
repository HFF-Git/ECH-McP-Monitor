//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - File Input Processing
//
//----------------------------------------------------------------------------------------
// Part of the monitor is to read a stream of bytes from a serial port or from
// a test data input file. The input mode is determined by the command line 
// options. The input file contains a sequence of bytes in hexadecimal format. 
// The serial port is configured for 115200 baud, 8 data bits, no parity, and 
// 1 stop bit. The input stream is processed byte by byte and passed to the 
// packet parser.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - File Input Processing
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
// The program can read input from a serial port or from a debug input file. 
// The input mode is determined by the command line options. 
//
//----------------------------------------------------------------------------------------
enum InputMode {

    IMODE_NONE,
    IMODE_SERIAL,
    IMODE_TEST_DATA
};

//----------------------------------------------------------------------------------------
// Mac vs. Window specific Variables.
//
//----------------------------------------------------------------------------------------
#ifdef __APPLE__
int         fSerial         = -1;
#else
HANDLE      hSerial         = INVALID_HANDLE_VALUE;
#endif

//----------------------------------------------------------------------------------------
// Common Variables.
//
//----------------------------------------------------------------------------------------
FILE        *inputFile      = nullptr;
InputMode   inputMode       = InputMode::IMODE_NONE;
uint8_t     inputChecksum   = 0;

//----------------------------------------------------------------------------------------
// Open and configure a serial port. The serial port is configured for 115200 
// baud, 8 data bits, no parity, and 1 stop bit and no flow control. The input 
// is in raw mode and read one byte at a time.
//
// Example:
//
//     serial_open("/dev/ttyUSB0");
//
// We need to work in non-blocking mode, as we intend to have a graphical data
// window which itself also has a loop that we need to integrate.
//
//----------------------------------------------------------------------------------------
#ifdef __APPLE__

bool serialOpen( const char *device ) {

    struct termios tio;

    fSerial = open(device, O_RDONLY | O_NOCTTY | O_NONBLOCK);

    if ( fSerial < 0 ) {

        perror( "Serial port open" );
        return ( false );
    }

    if ( tcgetattr( fSerial, &tio ) < 0) {

        perror( "Serial port tcgetattr" );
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
    tio.c_cc[ VMIN ]    = 0;
    tio.c_cc[ VTIME ]   = 0;

    if ( tcsetattr( fSerial, TCSANOW, &tio ) < 0 ) {

        perror( "Serial port tcsetattr" );
        close( fSerial );
        fSerial = -1;
        return ( false );
    }

    tcflush( fSerial, TCIFLUSH );
    return ( true );
}

#else 

bool serialOpen( const char *device ) {

    char portName[ 32 ];

    // Windows requires the extended device name for COM10 and above.

    if ( strncmp( device, "\\\\.\\", 4 ) == 0 ) {

        snprintf( portName, sizeof( portName ), "%s", device );
    }
    else {
        snprintf( portName, sizeof( portName ), "\\\\.\\%s", device );
    }

    hSerial = CreateFileA(

        portName,
        GENERIC_READ,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if ( hSerial == INVALID_HANDLE_VALUE ) {

        fprintf( stderr, "Cannot open serial port %s (error %lu)\n",
                 portName, GetLastError( ));
        return ( false );
    }

    DCB dcb = { };
    dcb.DCBlength = sizeof( DCB );

    if ( ! GetCommState( hSerial, &dcb )) {

        fprintf( stderr, "GetCommState failed (error %lu)\n",
                 GetLastError( ));
        serialClose( );
        return ( false );
    }

    dcb.BaudRate = CBR_115200;
    dcb.ByteSize = 8;
    dcb.Parity   = NOPARITY;
    dcb.StopBits = ONESTOPBIT;

    dcb.fBinary          = TRUE;
    dcb.fParity          = FALSE;
    dcb.fOutxCtsFlow     = FALSE;
    dcb.fOutxDsrFlow     = FALSE;
    dcb.fDtrControl      = DTR_CONTROL_DISABLE;
    dcb.fDsrSensitivity  = FALSE;
    dcb.fOutX            = FALSE;
    dcb.fInX             = FALSE;
    dcb.fRtsControl      = RTS_CONTROL_DISABLE;

    if ( ! SetCommState( hSerial, &dcb )) {

        fprintf( stderr, "SetCommState failed (error %lu)\n",
                 GetLastError( ));
        serialClose( );
        return ( false );
    }

    COMMTIMEOUTS timeouts = {};

    // Return immediately with whatever data is currently available.
    timeouts.ReadIntervalTimeout         = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier  = 0;
    timeouts.ReadTotalTimeoutConstant    = 0;

    if ( ! SetCommTimeouts( hSerial, &timeouts )) {

        fprintf( stderr, "SetCommTimeouts failed (error %lu)\n",
                 GetLastError( ));
        serialClose( );
        return ( false );
    }

    PurgeComm( hSerial, PURGE_RXCLEAR | PURGE_RXABORT );
    return ( true );
}

#endif

//----------------------------------------------------------------------------------------
// Close the serial port. 
// 
//----------------------------------------------------------------------------------------
#ifdef __APPLE__

void serialClose( void ) {

    if ( fSerial >= 0 ) {

        close( fSerial );
        fSerial = -1;
    }
}

#else

void serialClose( void ) {

    if ( hSerial != INVALID_HANDLE_VALUE ) {

        CloseHandle( hSerial );
        hSerial = INVALID_HANDLE_VALUE;
    }
}

#endif

//----------------------------------------------------------------------------------------
// Read a single byte from the serial port. Return -2 on error, -1 if no data
// is available, or the byte value ( 0 - 255 ).
//
//----------------------------------------------------------------------------------------
#ifdef __APPLE__

int serialReadByte( void ) {

    if ( fSerial < 0 ) return ( -2 );

    uint8_t byte;
    ssize_t n;

    do {

        n = read( fSerial, &byte, 1 );

    } while (( n < 0 ) && ( errno == EINTR ));

    if ( n == 1 ) return ( byte );
    if ( n == 0 ) return ( -1 );

    if (( errno == EAGAIN ) || ( errno == EWOULDBLOCK )) {
        return ( -1 );
    }

    perror( "Serial port read" );
    return ( -2 );
}

#else

int serialReadByte( void ) {

    if ( hSerial == INVALID_HANDLE_VALUE ) return ( -2 );

    uint8_t byte;
    DWORD bytesRead = 0;

    if ( ! ReadFile( hSerial, &byte, 1, &bytesRead, nullptr )) {

        fprintf( stderr, "Serial port read failed (error %lu)\n",
                 GetLastError( ));

        return ( -2 );
    }

    if ( bytesRead == 0 ) return ( -1 );
    return ( byte );
}

#endif

//----------------------------------------------------------------------------------------
// Open a test mode input file. The file contains a sequence of bytes in 
// hexadecimal format.
//
//----------------------------------------------------------------------------------------
bool fileInputOpen( const char *fileName ) {

    if ( fileName == nullptr ) {

        fprintf( stderr, "Cannot open file, no file name\n" );
    }

    if ( inputFile ) {

        fclose( inputFile );
        inputFile = nullptr;
    }

    inputChecksum = 0;
    inputFile     = fopen( fileName, "r" );

    if ( inputFile == nullptr ) perror( fileName );

    return ( inputFile != nullptr );
}

//----------------------------------------------------------------------------------------
// Close the test mode input file.
//
//----------------------------------------------------------------------------------------
void fileInputClose( void ) {

    if ( inputFile ) {

        fclose( inputFile );
        inputFile = nullptr;
    }
}

//----------------------------------------------------------------------------------------
// Read a single byte from the test mode input file. Return -2 on error, -1 
// on EOF, or the byte value ( 0 - 255 ). We add a little luxury here and allow 
// the input file to contain whitespace and comments. EOF and errors in reading 
// are returned as a -2.
//
// There is a special byte "0xCS" that is used to build the current checksum 
// value. During normal byte processing, the received byte is XORed with the 
// global var "inputChecksum". When a "CS" is received the checksum computed so
// far is returned and "inputChecksum" is reset to zero. 
// 
// The input file format is as follows:
//
//  # Normal packet
//  0xA1 0x05 0x12 0x34 0x56 0xCHK
//
//  # Another packet
//  0xA2 0x04 0x11 0x22 0x33 0xCHK
//
//----------------------------------------------------------------------------------------
int fileInputReadByte( void ) {

    if ( ! inputFile ) return ( -2 );

    while ( true ) {

        int c = fgetc( inputFile );

        if ( c == EOF ) return ( ferror( inputFile ) ? -2 : -1 );

        if ( std::isspace( static_cast<unsigned char>( c ))) continue;

        if ( c == '#' ) {

            while ((( c = fgetc( inputFile )) != EOF ) && 
                    (( c != '\n' ) && ( c != '\r' )))   continue;

            if (( c == EOF ) && ( ferror( inputFile ))) return ( -2 );
            continue;
        }

        if ( c != '0' ) return ( -2 );

        c = fgetc( inputFile );
        if (( c != 'x' ) && ( c != 'X' )) return ( -2 );

        int hi = fgetc( inputFile );
        int lo = fgetc( inputFile );

        if (( isxdigit( hi )) && ( isxdigit( lo ))) {

            int h = isdigit( hi ) ? hi - '0' : tolower( hi ) - 'a' + 10;
            int l = isdigit( lo ) ? lo - '0' : tolower( lo ) - 'a' + 10;

            uint8_t result = static_cast<uint8_t>(( h << 4 ) | l );
            inputChecksum ^= result;
            return ( result );
        }
        else if ((( hi == 'X' ) || ( hi == 'x' )) &&
                 (( lo == 'X' ) || ( lo == 'x' ))) {

            uint8_t result = inputChecksum;
            inputChecksum  = 0;
            return ( result );
        }
        else return ( -2 );
    }
}

}; // namespace

//----------------------------------------------------------------------------------------
// Open the input file. If in test mode we open a file, else a serial line.
//
//----------------------------------------------------------------------------------------
bool openInFile( const char *fileName ) {

      if ( getVerboseFlag( )) {
        
        fprintf( stderr, "Open serial file: \"%s\"\n", fileName );
    }

    if ( getTestModeFlag( )) {     

        if ( ! fileInputOpen( fileName )) return ( false );

        inputMode = InputMode::IMODE_TEST_DATA;
        return ( true );
    }
    else {

        if ( ! serialOpen( fileName )) return ( false );

        inputMode = InputMode::IMODE_SERIAL;
        return ( true );
    }
}

//----------------------------------------------------------------------------------------
// CLose the input file.
//
//----------------------------------------------------------------------------------------
void closeInFile( void ) {

    switch ( inputMode ) {

        case InputMode::IMODE_SERIAL:       serialClose( );     break;
        case InputMode::IMODE_TEST_DATA:    fileInputClose();   break;
        default:                                                break;
    }

    inputMode = InputMode::IMODE_NONE;
}

//----------------------------------------------------------------------------------------
// Read one byte from the input source.
//
//----------------------------------------------------------------------------------------
InputResult inFileGetByte( uint8_t *byte ) {

    if ( byte == nullptr ) return ( INPUT_ERROR );
    if ( inputMode == InputMode::IMODE_NONE ) return ( INPUT_ERROR );

    int b;

    if ( inputMode == InputMode::IMODE_SERIAL ) {

        b = serialReadByte( );

        if ( b == -2 ) return ( INPUT_ERROR );
        if ( b == -1 ) return ( INPUT_NO_DATA );

    }
    else if ( inputMode == InputMode::IMODE_TEST_DATA ) {

        b = fileInputReadByte( );

        if ( b == -2 ) return ( INPUT_ERROR );
        if ( b == -1 ) return ( INPUT_END_OF_FILE );

    }
    else return ( INPUT_ERROR );

    *byte = static_cast<uint8_t>( b );
    return ( INPUT_BYTE_AVAILABLE );
}
