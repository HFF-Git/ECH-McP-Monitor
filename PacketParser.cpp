//----------------------------------------------------------------------------------------
//
//  ECH-McP-Monitor - Packet Parser
//
//----------------------------------------------------------------------------------------
// The packet parser is a state machine that receives bytes from the serial 
//line and assembles them into packets. When a complete packet is received, the
// parser calls the registered callback function.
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
// McP Packet definition. Each packet starts with a header byte that defines 
// the packet type. The second byte is the length of the payload. For some 
// packet types there are two bytes representing the "Fahrtregler" values 
// before the actual payload data. These bytes are not part of the length. 
// 
// Finally, the payload data follows. The last byte is the checksum. The 
// checksum is calculated as an XOR of all bytes except the checksum itself.
//
// GeneralPacket format:
//
//   +-------+---------+----------+----------+-----------+
//   | Type  | Length  | Special  | Payload  | Checksum  |
//   +-------+---------+----------+----------+-----------+
//     1       1         0 or 2     N          1
//
// Length specifies the payload size only. It does NOT include:
//
//   - packet type
//   - length byte
//   - special bytes
//   - checksum
//
// Packet types currently known:
//
//   18  -> 2 special bytes
//   19  -> 2 special bytes 
//   22  -> 2 special bytes
//   25  -> no special bytes
//
// Fahrreglerdaten, K18.
//     
//  : 18  :  4 : FRL : FRH : FD1 : FD2 : FD3 : FD4 : CHK : 
//  : 18  :  8 : FRL : FRH : FD1 : FD2 : FD3 : FD4 : FD5 : FD6 : FD7 : FD8 : CHK : 
//
// Fahrreglerdaten.
//
//  : 19  : 23 : FRL : FRH :       ...        : CHK :
//
// Fahrreglerdaten, K22.
//
//  : 22 :  3 : FRL : FRH : FD1 : FD2 : FD3 : FD4 : CHK :  ??? 3 or 5 ?
//  : 22 :  n : FRL : FRH : FD1 : FD2 : FD3 : FD4 : ...       : CHK :
//
// Fahrreglernamen.
//
//  : 20 : 28 : FRL : FRH :  14 bytes Lok, 14 bytes Zug       : CHK :
//
// Aktuelle Modellzeit.
//
//  : 25 :  4 : Z0  : Z1  : Z2  : Z3  : CHK :
//
//----------------------------------------------------------------------------------------

//----------------------------------------------------------------------------------------
// Local data for command line option parsing.
//
//----------------------------------------------------------------------------------------
namespace {

constexpr bool debugParser = false;

//----------------------------------------------------------------------------------------
// The parser state machine has three states:
// 
// - STATE_SCAN:    Scan for a valid packet type. Discard all bytes until a 
//                  valid packet type is found. Then go to STATE_LENGTH.
//
// - STATE_LENGTH:  Read the length byte. Calculate the total packet length. 
//                  If the length is invalid, discard the packet type byte and
//                  go back to STATE_SCAN. Otherwise go to STATE_DATA.
//
// - STATE_DATA:    Read the remaining bytes of the packet. If the checksum is 
//                  valid call the callback function. Then go back to STATE_SCAN.
//
//----------------------------------------------------------------------------------------
enum ParserState { 
        
    STATE_SCAN,
    STATE_LENGTH,
    STATE_DATA
};

//----------------------------------------------------------------------------------------
// The parser variables local to this file. In general, we have a ring buffer 
// that is fed with bytes received. The parser state machine processes the bytes
// in the buffer. When a complete packet is received, the registered callback 
//function is called. The callback function is passed the packet data, the 
// length of the packet and a user data pointer.
//
//----------------------------------------------------------------------------------------
constexpr size_t    RX_BUFFER_SIZE = 256;

uint8_t             packet[ RX_BUFFER_SIZE ];
uint8_t             tmpBuf[ RX_BUFFER_SIZE ];

ParserState         pState;
unsigned            pHead;
unsigned            pCount;
unsigned            packetLen;
PacketCallback      pCallback;
void                *pUserData;

//----------------------------------------------------------------------------------------
// "put" a byte into the receive buffer.
//
//----------------------------------------------------------------------------------------
bool putByte( uint8_t byte ) {

    if ( pCount >= RX_BUFFER_SIZE ) return( false );

    unsigned pos = ( pHead + pCount ) % RX_BUFFER_SIZE;

    packet[ pos ] = byte;
    pCount++;

    return( true );
}

//----------------------------------------------------------------------------------------
// "peek" at a byte from the receive buffer without removing it.
//
//----------------------------------------------------------------------------------------
uint8_t peekByte( unsigned offset ) {

    return( packet[ ( pHead + offset ) % RX_BUFFER_SIZE ] );
}

//----------------------------------------------------------------------------------------
// "discard" n bytes from the receive buffer.
//
//----------------------------------------------------------------------------------------
void discardBytes( unsigned n ) {

    if ( n > pCount ) n = pCount;

    pHead  = ( pHead + n ) % RX_BUFFER_SIZE;
    pCount -= n;
}

//----------------------------------------------------------------------------------------
// "validate" the checksum of a packet in the receive buffer. The length of 
// the packet is given by len. The checksum is the last byte of the packet.
//
//----------------------------------------------------------------------------------------
bool validateCheckSum( unsigned len ) {

    uint8_t checkSum = 0;

    for ( unsigned i = 0; i < len - 1; i++ ) checkSum ^= peekByte( i );
    return( checkSum == peekByte( len - 1 ));
}

//----------------------------------------------------------------------------------------
// "isValidPacketType" checks if the given type is a valid packet type. For a 
// valid packet type, we also return the number of bytes not counted in the 
// length of the packet. This are typically the "Fahrtregler" bytes.
//
//----------------------------------------------------------------------------------------
bool isValidPacketType( uint8_t type, unsigned *specialLen ) {

    switch ( type ) {

        case 18: *specialLen = 2; return( true );
        case 19: *specialLen = 2; return( true );
        case 20: *specialLen = 0; return( true );
        case 22: *specialLen = 2; return( true );
        case 25: *specialLen = 0; return( true );
        default: *specialLen = 0;
    }

    return( false );
}

//----------------------------------------------------------------------------------------
// "getPacketLength" returns the total length of a packet  its type and length.
// type + length + special + payload + checksum
//----------------------------------------------------------------------------------------
unsigned getPacketLength( uint8_t type, uint8_t len ) {

    unsigned specialLen = 0;

    if ( !isValidPacketType( type, &specialLen )) return( 2 );

    return( len + specialLen + 3 ); 
}

//----------------------------------------------------------------------------------------
// The heart of packet recognition is the parser state machine. It is fed with
// bytes received. We scan until a valid header byte is recognized. The next
// state is then to receive the length byte. With this information we can 
// compute the actual length of the data packet and continue to receive date 
// bytes. The last byte is the checksum byte. We compare it to the bytes in the 
// packet assembled. When the checksum matches, a callback to handle the received
// packet is invoked.
//
// When the checksum does not match, the packet is not valid. We need to restart
// the parsing process from the byte after the header byte, which will simply
// scan for the next header byte in the buffer to sync again. If there is no
// header byte, we just return and the next incoming byte starts the process
// all over again.
//
// Note: for testing purpose, we have our test file. BUT in case of a packet 
// error, the re-sync is not optimal. Since we only compute the checksum on 
// the file when we actually read input, the checksum is not re-computed 
// correctly. Also, the discBytes of the first byte confuses the test file
// mode, so that we fail. Bottom line: test file data is good for testing what
// to do with a valid packed, but it is not optimal for testing recovery code
// because of the checksum issue. We loose one or more valid packets. Fixing
// this would really increase the code complexity. Let's skip that for now.
//
//----------------------------------------------------------------------------------------
void parserStateMachine( ) {

    while ( true ) {

        if ( debugParser ) { 
            
            fprintf( stderr, "State: %d, pHead: %d, pCount: %d\n", 
                     pState, pHead, pCount );
        }

        switch ( pState ) {

            case STATE_SCAN: {

                while (( pCount > 0 ) && 
                       ( ! isValidPacketType( peekByte( 0 ), &packetLen ))) {

                    discardBytes( 1 );   
                }

                if ( pCount < 1 ) return; // no bytes in ring buffer

                pState = STATE_LENGTH;

            } break;

            case STATE_LENGTH: {

                if ( pCount < 2 ) return; // not enough bytes in ring buffer

                packetLen = getPacketLength( peekByte( 0 ), peekByte( 1 ));

                if (( packetLen < 3 ) || ( packetLen > RX_BUFFER_SIZE )) {

                    discardBytes( 1 );
                    pState = STATE_SCAN;
                }
                else pState = STATE_DATA;
            
            } break;

            case STATE_DATA: {

                if ( pCount < packetLen ) return; // need more bytes

                if ( validateCheckSum( packetLen )) {

                    for ( unsigned i = 0; i < packetLen; i++ ) {

                        tmpBuf[ i ] = peekByte( i );
                    }

                    discardBytes( packetLen );

                    if ( pCallback != nullptr ) {

                        pCallback( tmpBuf, packetLen, pUserData );
                    }
                }
                else {

                    if ( debugParser ) { 

                        fprintf( stderr, 
                                 "Checksum failure, packetLen=%u, buffer:", 
                                 packetLen );

                        for ( unsigned i = 0; i < pCount; i++ ) {
                            
                            fprintf( stderr, " %02X", peekByte( i ));
                        }

                        fprintf( stderr, "\n" );
                    }
                    
                    discardBytes( 1 );
                }

                pState = STATE_SCAN;

            } break;
        }
    }
}

}; // namespace


//----------------------------------------------------------------------------------------
// Setup the packet parser data structures and register the callback function.
// The callback function is called when a complete valid packet is received. 
//
//----------------------------------------------------------------------------------------
void parserInit( PacketCallback callback, void *uData ) {

    pState      = STATE_SCAN;
    pHead       = 0;
    pCount      = 0;
    packetLen   = 0;
    pCallback   = callback;
    pUserData   = uData;
}

//----------------------------------------------------------------------------------------
// "parserProcessBytes" is the routine that retrieves the bytes from the input 
// file and passes them to the state machine.
//
//----------------------------------------------------------------------------------------
void parserProcessBytes( void ) {

    uint8_t byte;

    while ( true ) {

        InputResult rStat = inFileGetByte( &byte );

        if ( rStat == INPUT_BYTE_AVAILABLE ) {

            if ( ! putByte( byte )) {

                pHead  = 0;
                pCount = 0;
                pState = STATE_SCAN;
                return;
            }

            parserStateMachine( );
        }
        else if ( rStat == INPUT_NO_DATA ) {

            return;
        }
        else if ( rStat == INPUT_END_OF_FILE ) {

            return;
        }
        else if ( rStat == INPUT_ERROR ) {

            // Handle input error.
            return;
        }
    }
}