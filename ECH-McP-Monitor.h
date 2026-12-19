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
#include <time.h>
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
#include <time.h>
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
// Input data processing. Reading in a data returns the following status.
//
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

typedef void (*PacketCallback)( const uint8_t *data, unsigned length );

#ifdef __cplusplus
}
#endif


struct TrainInfo {

    uint16_t    cabId;

    char        engine[ 16 ];
    char        train[ 16 ];
    char        destination[ 32 ];
    char        stops[ 32 ];
   // char        departure[ 16 ];
   // char        platform[ 16 ];
};

struct TrainMap {

    int         hwm;
    TrainInfo   map[ 16 ];
};




//----------------------------------------------------------------------------------------
//
// ??? rework to new scheme...  
//----------------------------------------------------------------------------------------
#if 0
struct DepartureInfo {

    uint16_t    cabId;

    int         hours;
    int         minutes;
    int         seconds;

    uint16_t    platform;
};

struct DepartureMap {

    int             hwm;
    DepartureInfo   map[ 16 ];
};
#endif

struct DepartureInfo {

    uint16_t cabId;

    char engine[ 16 ];
    char train[ 16 ];
    char destination[ 32 ];
    char stops[ 32 ];
    char departure[ 16 ];
    char platform[ 16 ];
};

//----------------------------------------------------------------------------------------
// The departure map is the structure from which we build the data display.
// It contains the the actual model time and an array of departure lines.
//   
//----------------------------------------------------------------------------------------
struct DepartureMap {

    int             hours;
    int             minutes;
    int             seconds;
    int             timeScale;

    int             hwm;
    DepartureInfo   map[ 16 ];
};

//----------------------------------------------------------------------------------------
// Function prototypes. Command line processing.
//
//----------------------------------------------------------------------------------------
CmdLineResult   processCmdLineOptions( int argc, char *argv[ ] );

const char      *getInFile( );
const char      *getLogFile( );
const char      *getConfigFile( );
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
void            parserInit( PacketCallback callback );
void            parserProcessBytes( );

//----------------------------------------------------------------------------------------
// Function prototypes. HTTP Server.
//
//----------------------------------------------------------------------------------------
bool            httpServerOpen( void );
void            httpServerClose( void );
void            httpServerProcess( void );

//----------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------
DepartureMap *getDepartureMap( );

void          mcpPacketHandler( const uint8_t *data, 
                                unsigned length );

//----------------------------------------------------------------------------------------
// Function prototypes. Data display functions.
//
//----------------------------------------------------------------------------------------
void            initDeparturMap( );

bool            httpRequestHandler( const char *request,
                                    char *response,
                                    size_t responseSize,
                                    size_t *responseLength );


//----------------------------------------------------------------------------------------
// Function prototypes. Train Map.
//
//----------------------------------------------------------------------------------------
void initTrainMap( TrainMap &tm );

bool loadTrainMap( const char *filename,
                   TrainMap &tm,
                   std::string *error = nullptr );

TrainInfo *findTrain( TrainMap &tm, uint16_t cabId );

const TrainInfo *findTrain( const TrainMap &tm, uint16_t cabId );


