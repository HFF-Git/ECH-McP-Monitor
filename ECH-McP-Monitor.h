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
#pragma once

//----------------------------------------------------------------------------------------
// Mac and Windows know different include files and procedure names for some 
// POSIX routines. Learned the hard way that these files better come really early
// in the project. All libraries and modules depend on these basic constants and
// type definitions and include the "T64-Common.h" file early on.
//
//----------------------------------------------------------------------------------------
#if __APPLE__
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <iostream>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstdio>
#include <cstring>
#else
#define _CRT_SECURE_NO_WARNINGS
#define  NOMINMAX
#define  WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <iostream>
#include <io.h>
#endif

//----------------------------------------------------------------------------------------
// Our Version file. This file is updated on each commit to the Git repository. It 
// contains the current version number and build ID.
//
//----------------------------------------------------------------------------------------
#include "Version.h"

//----------------------------------------------------------------------------------------
// Command line processing.  We allow for a few options how to run the program.
// TBD.
//
//----------------------------------------------------------------------------------------
enum CmdLineResult {

    CMD_LINE_OK,
    CMD_LINE_HELP,
    CMD_LINE_VERSION,
    CMD_LINE_ERROR
};

//----------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------
enum InputResult {

    INPUT_BYTE_AVAILABLE,
    INPUT_NO_DATA,
    INPUT_END_OF_FILE,
    INPUT_ERROR
};

//----------------------------------------------------------------------------------------
// The callback definition for the packet parser. The callback function is 
// called when a complete valid packet is received.
//
//----------------------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*PacketCallback)( const uint8_t *data, unsigned length, void *uData );

#ifdef __cplusplus
}
#endif

//----------------------------------------------------------------------------------------
// Function prototypes. Command line processing.
//
//----------------------------------------------------------------------------------------
CmdLineResult   processCmdLineOptions( int argc, char *argv[ ] );

const char      *getInFile( );
const char      *getLogFile( );
bool            getVerboseFlag( );
bool            getDebugModeFlag( );
bool            getLogModeFlag( );

//----------------------------------------------------------------------------------------
// Function prototypes. Input file processing.
//
//----------------------------------------------------------------------------------------
bool            openInFile( const char *filename );
InputResult     inFileGetByte( uint8_t *byte );
void            closeInFile( void );

//----------------------------------------------------------------------------------------
// Function prototypes. Data Stream processing.
//
//----------------------------------------------------------------------------------------
void            parserInit( PacketCallback callback, void *uData );
void            parserProcessBytes( );

//----------------------------------------------------------------------------------------
// Function prototypes. Data display functions.
//
//----------------------------------------------------------------------------------------
void            packetHandler( const uint8_t *data, 
                               unsigned length, 
                               void *context );

//----------------------------------------------------------------------------------------
// 
//
//----------------------------------------------------------------------------------------
bool            httpServerOpen( void );
void            httpServerClose( void );
void            httpServerProcess( void );