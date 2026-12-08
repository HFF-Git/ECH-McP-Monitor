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
#include <sys/ioctl.h>
#else
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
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
// Function prototypes. We declare them here so every file can use them. Local 
// functions are kept in the file anonymous name space of each file.
//
//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------
// Command line processing.
//
//----------------------------------------------------------------------------------------
CmdLineResult   processCmdLineOptions( int argc, char *argv[ ] );

const char      *getInFile( );
const char      *getLogFile( );
bool            getVerboseFlag( );
bool            getDebugModeFlag( );
bool            getLogModeFlag( );

//----------------------------------------------------------------------------------------
// Input file processing.
//
//----------------------------------------------------------------------------------------
bool openInFile( const char *filename );
bool inFileGetByte( uint8_t *byte );
void closeInFile( void );

//----------------------------------------------------------------------------------------
// Data Stream processing.
//
//----------------------------------------------------------------------------------------
void parserInit( PacketCallback callback, void *uData );
void parserPutByte( uint8_t byte );

//----------------------------------------------------------------------------------------
// Data display functions.
//
//----------------------------------------------------------------------------------------
void packetHandler( const uint8_t *data, unsigned length, void *context );

//----------------------------------------------------------------------------------------
// 
//
//----------------------------------------------------------------------------------------
