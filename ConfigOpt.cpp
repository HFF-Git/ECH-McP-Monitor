//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - ConfigOpt
//
//----------------------------------------------------------------------------------------
// The McP program allows for some program options. The input file is mandatory.
// All other options are optional input.
//
//----------------------------------------------------------------------------------------
//
// ECH-McP-Monitor - ConfigOpt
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
// Command line input variables.
//
//----------------------------------------------------------------------------------------
constexpr int MAX_FILE_PATH_SIZE = 256;

char    mcpInFileName[ MAX_FILE_PATH_SIZE ]     = { 0 };
char    trainMapFileName[ MAX_FILE_PATH_SIZE ]  = { 0 };
char    logFileName[ MAX_FILE_PATH_SIZE ]       = { 0 };

bool    debugModeEnabled                        = false;
bool    logModeEnabled                          = false;
bool    verboseFlag                             = false;
bool    testModeEnabled                         = false;
Locale  displayLanguage                         = LANG_GERMAN;

//----------------------------------------------------------------------------------------
// Command line option definitions.
//
//----------------------------------------------------------------------------------------
enum {

    CL_ARG_VAL_HELP = 1,
    CL_ARG_VAL_VERSION,
    CL_ARG_VAL_VERBOSE,
    CL_ARG_VAL_DEBUG,
    CL_ARG_VAL_TEST_MODE,
    CL_ARG_VAL_LANG_OPT,
    CL_ARG_VAL_MCP_IN_FILE,
    CL_ARG_VAL_TRAIN_MAP_FILE,
    CL_ARG_VAL_LOG_FILE
};

enum {

    CL_OPT_NO_ARGUMENT,
    CL_OPT_REQUIRED_ARGUMENT
};

struct CmdLineOptions {

    const char *name;
    int         argOpt;
    int         val;
};

//----------------------------------------------------------------------------------------
// Program parameters and options. 
//
//----------------------------------------------------------------------------------------
const CmdLineOptions optionTable[ ] = {

    { "help",       CL_OPT_NO_ARGUMENT,       CL_ARG_VAL_HELP },
    { "version",    CL_OPT_NO_ARGUMENT,       CL_ARG_VAL_VERSION },
    { "verbose",    CL_OPT_NO_ARGUMENT,       CL_ARG_VAL_VERBOSE },
    { "debug",      CL_OPT_NO_ARGUMENT,       CL_ARG_VAL_DEBUG },
    { "testmode",   CL_OPT_NO_ARGUMENT,       CL_ARG_VAL_TEST_MODE },
    { "lang",       CL_OPT_REQUIRED_ARGUMENT, CL_ARG_VAL_LANG_OPT },
    { "trainmap",   CL_OPT_REQUIRED_ARGUMENT, CL_ARG_VAL_TRAIN_MAP_FILE },
    { "logfile",    CL_OPT_REQUIRED_ARGUMENT, CL_ARG_VAL_LOG_FILE },
    { nullptr,      CL_OPT_NO_ARGUMENT,       0 }
};

//----------------------------------------------------------------------------------------
// Copy string into destination buffer.
//
//----------------------------------------------------------------------------------------
bool copyFileName( char *dest, const char *src ) {

    if ( src == nullptr || strlen( src ) >= MAX_FILE_PATH_SIZE ) {

        fprintf( stderr, "Invalid or excessively long file name\n" );
        return ( false );
    }

    strcpy( dest, src );
    return ( true );
}

//----------------------------------------------------------------------------------------
// Print program version.
//
//----------------------------------------------------------------------------------------
void printVersion( ) {

    printf( "ECH-McP-Monitor Version %s, Build ID %d\n",
            MONITOR_VERSION, MONITOR_BUILD_ID );
}

//----------------------------------------------------------------------------------------
// Print command line help.
//
//----------------------------------------------------------------------------------------
void printHelp( ) {

    printVersion( );

    printf( "\nUsage: ECH-McP-Monitor [options] inFile\n\n" );

    printf( "Options:\n" );
    printf( "  --help                 Display this help message\n" );
    printf( "  --version              Display program version\n" );
    printf( "  --verbose              Enable verbose output\n" );
    printf( "  --debug                Enable debug mode\n" );
    printf( "  --testMode             Run in test mode\n");
    printf( "  --lang=<opt>           Language option ( en / de )" );
    printf( "  --trainmap             Specify trainmap file\n" );
    printf( "  --logfile=<file>       Specify log file\n" );
}

//----------------------------------------------------------------------------------------
// Find command line option.
//
//----------------------------------------------------------------------------------------
const CmdLineOptions *findOption( const char *name, size_t nameLen ) {

    for ( int i = 0; optionTable[ i ].name != nullptr; i++ ) {

        if ( strlen( optionTable[ i ].name ) == nameLen &&
             strncmp( optionTable[ i ].name, name, nameLen ) == 0 ) {

            return ( &optionTable[ i ] );
        }
    }

    return ( nullptr );
}

}; // namespace


//----------------------------------------------------------------------------------------
// Process command line options.
//
// We process: ECH-McP-Monitor [options] inFile
//----------------------------------------------------------------------------------------
CmdLineResult processCmdLineOptions( int argc, char *argv[ ] ) {

    bool optionsEnabled = true;

    verboseFlag             = false;
    debugModeEnabled        = false;
    logModeEnabled          = false;
    testModeEnabled         = false;
    mcpInFileName[ 0 ]      = '\0';
    trainMapFileName[ 0 ]   = '\0';
    logFileName[ 0 ]        = '\0';

    for ( int i = 1; i < argc; i++ ) {

        const char *arg = argv[ i ];

        if ( optionsEnabled && strcmp( arg, "--" ) == 0 ) {

            optionsEnabled = false;
            continue;
        }

        if ( optionsEnabled && strncmp( arg, "--", 2 ) == 0 ) {

            const char *name = arg + 2;
            const char *eq   = strchr( name, '=' );

            size_t nameLen = eq ? static_cast<size_t>( eq - name )
                                : strlen( name );

            const CmdLineOptions *opt = findOption( name, nameLen );

            if ( opt == nullptr ) {

                fprintf( stderr, "Unknown option\"'%s'\"\n", arg );
                return ( CMD_LINE_ERROR );
            }

            const char *optArg = nullptr;

            if ( opt -> argOpt == CL_OPT_REQUIRED_ARGUMENT ) {

                if ( eq != nullptr ) {

                    optArg = eq + 1;
                }
                else if ( i + 1 < argc ) {

                    optArg = argv[ ++i ];
                }
                else {

                    fprintf( stderr, "Option '--%s' requires an argument\n",
                             opt -> name );
                    return ( CMD_LINE_ERROR );
                }

                if ( optArg[ 0 ] == '\0' ) {

                    fprintf( stderr, "Option '--%s' requires an argument\n",
                             opt -> name );
                    return ( CMD_LINE_ERROR );
                }
            }
            else if ( eq != nullptr ) {

                fprintf( stderr, "Option '--%s' does not accept an argument\n",
                         opt -> name );
                return ( CMD_LINE_ERROR );
            }

            switch ( opt -> val ) {

                case CL_ARG_VAL_HELP: {

                    printHelp( );
                    return ( CMD_LINE_HELP );

                } break;

                case CL_ARG_VAL_VERSION: {

                    printVersion( );
                    return ( CMD_LINE_VERSION );

                } break;

                case CL_ARG_VAL_VERBOSE: {

                    verboseFlag = true;

                } break;

                case CL_ARG_VAL_DEBUG: {

                    debugModeEnabled = true;

                } break;

                case CL_ARG_VAL_TEST_MODE: {

                    testModeEnabled = true;

                } break;

                case CL_ARG_VAL_LANG_OPT: {

                    if ( strncmp( optArg, "en", 4 ) == 0 ) {

                        displayLanguage = LANG_ENGLISH;
                    }
                    else if ( strncmp( optArg, "de", 4 ) == 0 ) {

                        displayLanguage = LANG_GERMAN;
                    }
                    else displayLanguage = LANG_GERMAN;

                } break;

                case CL_ARG_VAL_LOG_FILE: {

                    logModeEnabled = true;
                    if ( ! copyFileName( logFileName, optArg )) 
                        return ( CMD_LINE_ERROR );

                } break;

                case CL_ARG_VAL_TRAIN_MAP_FILE: {

                    if ( ! copyFileName( trainMapFileName, optArg )) 
                        return ( CMD_LINE_ERROR );

                } break;

                case CL_ARG_VAL_MCP_IN_FILE: {

                    if ( ! copyFileName( mcpInFileName, optArg )) 
                        return ( CMD_LINE_ERROR );

                } break;
            }

            continue;
        }

        if ( mcpInFileName[ 0 ] != '\0' ) {

            fprintf(stderr, "Only one input file is allowed\n" );
            return CMD_LINE_ERROR;
        }

        if ( ! copyFileName( mcpInFileName, arg )) return ( CMD_LINE_ERROR );
    }

    if ( mcpInFileName[0] == '\0') {

        fprintf(stderr, "Missing input file\n" );
        return CMD_LINE_ERROR;
    }

    if ( displayLanguage == LANG_ENGLISH ) {

        setlocale(LC_TIME, "en_US.UTF-8");
    }
    else if ( displayLanguage == LANG_GERMAN ) {

        setlocale(LC_TIME, "de_DE.UTF-8");
    }
    else setlocale(LC_TIME, "de_DE.UTF-8");

    return ( CMD_LINE_OK );
}

//----------------------------------------------------------------------------------------
// Getters.
//
//----------------------------------------------------------------------------------------
const char *getInFile( ) {

    return ( mcpInFileName );
}

const char *getTrainMapFile( ) {

    return ( trainMapFileName );
}

const char *getLogFile( ) {

    return ( logFileName );
}

bool getVerboseFlag( ) {

    return ( verboseFlag );
}

bool getDebugModeFlag( ) {

    return ( debugModeEnabled );
}

bool getTestModeFlag( ) {

    return ( testModeEnabled );
}

bool getLogModeFlag( ) {

    return ( logModeEnabled );
}

Locale getLanguageOpt( ) {

    return( displayLanguage );
}
