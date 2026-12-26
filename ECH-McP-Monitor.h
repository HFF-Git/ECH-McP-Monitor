//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - Include file.
//
//----------------------------------------------------------------------------------------
// All global declarations are kept in this file.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - Include file.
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
// Fundamental constants.
//
//----------------------------------------------------------------------------------------
constexpr unsigned  MCP_MAX_TRAINS              = 256;
constexpr unsigned  MCP_MAX_DEPARTURES          = 32;
constexpr unsigned  MCP_DEPART_DISPLAY_LINES    = 8;
constexpr unsigned  MCP_NAME_SIZE               = 16;
constexpr unsigned  MCP_STOPS_NAME_SIZE         = 48;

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
// Language specifier. We support english and german as data display languages.
//
//----------------------------------------------------------------------------------------
enum Locale {

    LANG_ENGLISH = 1,
    LANG_GERMAN  = 2
};

//----------------------------------------------------------------------------------------
// The callback definition for the McP packet parser. The callback function is 
// called when a complete valid packet is received.
//
//----------------------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*McPPacketCallback)( const uint8_t *data, unsigned length );

#ifdef __cplusplus
}
#endif

//----------------------------------------------------------------------------------------
// "TrainMap" contains the defined trains. A train has an engine name, a train
// name, the destination station, stops and the cabId. The data is stored in 
// a trainmap file, which is read in during startup.
//
//----------------------------------------------------------------------------------------
struct TrainInfo {

    uint16_t    cabId;

    char        engine[ MCP_NAME_SIZE ];
    char        train[ MCP_NAME_SIZE ];
    char        destination[ MCP_NAME_SIZE ];
    char        stops[ MCP_STOPS_NAME_SIZE ];
};

struct TrainMap {

    unsigned    hwm;
    TrainInfo   map[ MCP_MAX_TRAINS ];
};

//----------------------------------------------------------------------------------------
// "DepartureMap" contains data entries for each train departing the station.
// It contains a cabId, the departure time and the platform it will arrive on.
// 
//----------------------------------------------------------------------------------------
struct DepartureInfo {

    uint16_t    cabId;
    uint32_t    time;
    uint16_t    platform;
};

struct DepartureMap {

    unsigned        modelHours;
    unsigned        modelMinutes;
    unsigned        modelSeconds;
    unsigned        modelTimeScale;

    unsigned        hwm;
    DepartureInfo   map[ MCP_MAX_DEPARTURES ];
};

//----------------------------------------------------------------------------------------
// Function prototypes. Command line processing.
//
//----------------------------------------------------------------------------------------
CmdLineResult   processCmdLineOptions( int argc, char *argv[ ] );

const char      *getInFile( );
const char      *getLogFile( );
const char      *getTrainMapFile( );  
bool            getVerboseFlag( );
bool            getDebugModeFlag( );
bool            getTestModeFlag( );
bool            getLogModeFlag( );
Locale          getLanguageOpt( );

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
bool            parserInit( McPPacketCallback callback );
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
bool            initDepartureMap( );
DepartureMap    *getDepartureMap( );
bool            trainArrival( uint16_t cabId, uint32_t time );
bool            trainDeparture( uint16_t cabId );

void            mcpPacketHandler( const uint8_t *data, 
                                  unsigned length );

//----------------------------------------------------------------------------------------
// Function prototypes. Data display functions.
//
//----------------------------------------------------------------------------------------
bool            httpRequestHandler( const char *request,
                                    char *response,
                                    size_t responseSize,
                                    size_t *responseLength );


//----------------------------------------------------------------------------------------
// Function prototypes. Train Map.
//
//----------------------------------------------------------------------------------------
bool            loadTrainMap( const char *filename );
TrainMap        *getTrainMap( );
TrainInfo       *lookupTrain( uint16_t cabId );
