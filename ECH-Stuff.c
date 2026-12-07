/*
 * packet_decoder.c
 *
 * Simple binary packet decoder.
 *
 * Packet format:
 *
 *   +------+--------+----------+---------+----------+
 *   | Type | Length | Special  | Payload | Checksum |
 *   +------+--------+----------+---------+----------+
 *      1       1      0 or 2      N          1
 *
 * Length specifies the payload size only.  It does NOT include:
 *
 *   - packet type
 *   - length byte
 *   - special bytes
 *   - checksum
 *
 * Packet types currently known:
 *
 *   18  -> 2 special bytes
 *   22  -> no special bytes
 *   25  -> 2 special bytes
 *
 * The checksum is currently calculated as an XOR of all bytes
 * except the checksum itself.  If testing shows that the protocol
 * uses a different checksum coverage, only packet_checksum() needs
 * to be changed.
 *
 * POSIX serial interface:
 *
 *   115200 baud
 *   8 data bits
 *   no parity
 *   1 stop bit
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <fcntl.h>
#include <unistd.h>
#include <termios.h>


#define MAX_PAYLOAD 256

#if 0

        Serial Port
             |
             v
          read()
             |
             v
       Empfangsbuffer
             |
             v
       parserPutByte()
             |
             v
         Ringbuffer
             |
             v
        State Machine
             |
       +-----+-----+
       |           |
   Checksum OK   Checksum Error
       |           |
       v           v
   Callback     Resync
       |
       v
   Anwendung



static bool checkChecksum(const PacketParser *p, unsigned length)
{
    uint8_t checksum = 0;

    for (unsigned i = 0; i < length - 1; i++)
        checksum ^= peekByte(p, i);

    return checksum == peekByte(p, length - 1);
}


static void parserProcess(PacketParser *p)
{
    while (true) {

        switch (p->state) {

        case STATE_SCAN:

            while (p->count > 0 && !isHeader(peekByte(p, 0)))
                discardBytes(p, 1);

            if (p->count < 1)
                return;

            p->state = STATE_LENGTH;
            break;


        case STATE_LENGTH:

            if (p->count < 2)
                return;

            p->packetLength =
                getPacketLength(peekByte(p, 0), peekByte(p, 1));

            if (p->packetLength < 3 ||
                p->packetLength > RX_BUFFER_SIZE) {

                discardBytes(p, 1);
                p->state = STATE_SCAN;
                break;
            }

            p->state = STATE_DATA;
            break;


        case STATE_DATA:

            if (p->count < p->packetLength)
                return;

            if (checkChecksum(p, p->packetLength)) {

                uint8_t packet[RX_BUFFER_SIZE];

                for (unsigned i = 0; i < p->packetLength; i++)
                    packet[i] = peekByte(p, i);

                onPacketReceived(packet, p->packetLength);

                discardBytes(p, p->packetLength);
                p->state = STATE_SCAN;

            } else {

                // Nur das vermeintliche Kopfbyte entfernen.
                // Die restlichen Bytes erneut untersuchen.

                discardBytes(p, 1);
                p->state = STATE_SCAN;
            }

            break;
        }
    }
}

static bool putByte(PacketParser *p, uint8_t b)
{
    if (p->count == RX_BUFFER_SIZE)
        return false;

    unsigned pos = (p->head + p->count) % RX_BUFFER_SIZE;

    p->buffer[pos] = b;
    p->count++;

    return true;
}

static bool putByte(PacketParser *p, uint8_t b)
{
    if (p->count == RX_BUFFER_SIZE)
        return false;

    unsigned pos = (p->head + p->count) % RX_BUFFER_SIZE;

    p->buffer[pos] = b;
    p->count++;

    return true;
}


void parserPutByte(PacketParser *p, uint8_t b)
{
    if (!putByte(p, b)) {
        // Buffer voll: Fehlerbehandlung.
        // Neu synchronisieren.

        p->head = 0;
        p->count = 0;
        p->state = STATE_SCAN;

        return;
    }

    parserProcess(p);
}



PacketParser parser;

parserInit(&parser);

uint8_t buffer[64];

while (true) {

    // Bytes von der seriellen Schnittstelle lesen
    ssize_t n = read(serialFd, buffer, sizeof(buffer));

    if (n > 0) {

        // Jedes Byte an den Parser übergeben
        for (ssize_t i = 0; i < n; i++) {
            parserPutByte(&parser, buffer[i]);
        }
    }
}


typedef void (*PacketCallback)(
    const uint8_t *data,
    unsigned length,
    void *context
);




typedef struct {
    uint8_t buffer[RX_BUFFER_SIZE];
    unsigned head;
    unsigned count;

    ParserState state;
    unsigned packetLength;

    PacketCallback callback;
    void *context;

} PacketParser;



void parserInit(
    PacketParser *p,
    PacketCallback callback,
    void *context)
{
    memset(p, 0, sizeof(*p));

    p->state = STATE_SCAN;
    p->callback = callback;
    p->context = context;
}


if (checkChecksum(p, p->packetLength)) {

    uint8_t packet[RX_BUFFER_SIZE];

    for (unsigned i = 0; i < p->packetLength; i++)
        packet[i] = peekByte(p, i);

    discardBytes(p, p->packetLength);
    p->state = STATE_SCAN;

    if (p->callback)
        p->callback(packet, p->packetLength, p->context);
}


static void packetReceived(
    const uint8_t *data,
    unsigned length,
    void *context)
{
    // Paket verarbeiten

    printf("Received packet: %u bytes\n", length);
}
static void packetReceived(
    const uint8_t *data,
    unsigned length,
    void *context)
{
    // Paket verarbeiten

    printf("Received packet: %u bytes\n", length);
}


PacketParser parser;

parserInit(&parser, packetReceived, NULL);

#endif

#if 0

/*
 * ------------------------------------------------------------------------
 * Packet definitions
 * ------------------------------------------------------------------------
 */

#include <stdint.h>
#include <stdbool.h>

#define VARIABLE_LENGTH  (-1)

typedef struct {
    uint8_t type;
    uint8_t special_length;
    int16_t payload_length;  // VARIABLE_LENGTH means any length
} PacketType;

/*
 * Packet descriptors.
 *
 * type             Packet type byte
 * special_length   Number of special bytes (0 or 2)
 * payload_length   Fixed payload size, or VARIABLE_LENGTH
 *
 * TODO: Verify fixed payload lengths against the protocol.
 */
static const PacketType packet_types[] = {
    { 18, 2, VARIABLE_LENGTH },
    { 22, 0, VARIABLE_LENGTH },
    { 25, 2, VARIABLE_LENGTH }
};

#define NUMBER_OF_PACKET_TYPES \
    (sizeof(packet_types) / sizeof(packet_types[0]))

static const PacketType *find_packet_type(uint8_t type)
{
    for (unsigned i = 0; i < NUMBER_OF_PACKET_TYPES; ++i) {
        if (packet_types[i].type == type)
            return &packet_types[i];
    }

    return NULL;
}


#define NUMBER_OF_PACKET_TYPES \
    (sizeof(packet_types) / sizeof(packet_types[0]))


typedef struct {
    uint8_t type;
    uint8_t length;

    uint8_t special[2];
    uint8_t payload[MAX_PAYLOAD];

} Packet;


/*
 * Find a packet type.
 *
 * Returns true if the byte is a valid packet type.
 * special_len receives the number of special bytes.
 */
static bool find_packet_type(uint8_t type, uint8_t *special_len)
{
    for (size_t i = 0; i < NUMBER_OF_PACKET_TYPES; i++) {

        if (packet_types[i].type == type) {
            *special_len = packet_types[i].special_len;
            return true;
        }
    }

    return false;
}


/*
 * ------------------------------------------------------------------------
 * Checksum
 * ------------------------------------------------------------------------
 *
 * Currently XOR everything from Type through Payload.
 *
 * If testing shows that Type and/or Length are not part of the
 * checksum, this is the only routine that needs changing.
 */

static uint8_t packet_checksum(const Packet *packet, uint8_t special_len)
{
    uint8_t checksum = 0;

    checksum ^= packet->type;
    checksum ^= packet->length;

    for (unsigned i = 0; i < special_len; i++)
        checksum ^= packet->special[i];

    for (unsigned i = 0; i < packet->length; i++)
        checksum ^= packet->payload[i];

    return checksum;
}


/*
 * ------------------------------------------------------------------------
 * Serial input
 * ------------------------------------------------------------------------
 */

static int serial_fd = -1;


/*
 * Open and configure a serial port.
 *
 * Example:
 *
 *     serial_open("/dev/ttyUSB0");
 */
static bool serial_open(const char *device)
{
    struct termios tio;

    serial_fd = open(device, O_RDONLY | O_NOCTTY);

    if (serial_fd < 0) {
        perror("open serial port");
        return false;
    }


    if (tcgetattr(serial_fd, &tio) < 0) {
        perror("tcgetattr");
        close(serial_fd);
        serial_fd = -1;
        return false;
    }


    /*
     * Start with a clean configuration.
     */
    memset(&tio, 0, sizeof(tio));


    /*
     * 115200 baud.
     */
    cfsetispeed(&tio, B115200);
    cfsetospeed(&tio, B115200);


    /*
     * 8 data bits
     * no parity
     * 1 stop bit
     */
    tio.c_cflag =
        B115200 |
        CS8 |
        CLOCAL |
        CREAD;


    /*
     * No parity.
     */
    tio.c_cflag &= ~PARENB;

    /*
     * One stop bit.
     */
    tio.c_cflag &= ~CSTOPB;

    /*
     * No hardware flow control.
     */
    tio.c_cflag &= ~CRTSCTS;


    /*
     * Raw input.
     *
     * We don't want the terminal driver interpreting any
     * characters. Every received byte must reach us unchanged.
     */
    tio.c_iflag = 0;
    tio.c_oflag = 0;
    tio.c_lflag = 0;


    /*
     * Read one byte at a time.
     *
     * VMIN = 1 means read() waits until at least one byte
     * is available.
     *
     * VTIME = 0 means no timeout.
     */
    tio.c_cc[VMIN]  = 1;
    tio.c_cc[VTIME] = 0;


    /*
     * Apply configuration immediately.
     */
    if (tcsetattr(serial_fd, TCSANOW, &tio) < 0) {
        perror("tcsetattr");
        close(serial_fd);
        serial_fd = -1;
        return false;
    }


    /*
     * Discard anything that was already in the input buffer.
     */
    tcflush(serial_fd, TCIFLUSH);

    return true;
}


/*
 * Close serial port.
 */
static void serial_close(void)
{
    if (serial_fd >= 0) {
        close(serial_fd);
        serial_fd = -1;
    }
}


/*
 * Read exactly one byte.
 *
 * Returns:
 *
 *     true   -> byte received
 *     false  -> error
 */
static bool serial_get_byte(uint8_t *byte)
{
    ssize_t n;

    do {
        n = read(serial_fd, byte, 1);
    } while (n < 0 && errno == EINTR);


    if (n == 1)
        return true;


    if (n < 0)
        perror("serial read");


    return false;
}


/*
 * ------------------------------------------------------------------------
 * Packet decoder
 * ------------------------------------------------------------------------
 *
 * The important rule is that once a valid Type has been received,
 * packet-type values occurring inside the packet have NO significance.
 *
 * The decoder uses Length to determine exactly how many bytes belong
 * to the payload.
 */

static bool read_packet(Packet *packet)
{
    uint8_t byte;
    uint8_t special_len;


    /*
     * ------------------------------------------------------------
     * Search for a valid packet type.
     * ------------------------------------------------------------
     *
     * Packet-type values have meaning only here.
     */
    for (;;) {

        if (!serial_get_byte(&byte))
            return false;


        if (find_packet_type(byte, &special_len))
            break;

        const PacketType *desc = find_packet_type(byte);

        if (desc == NULL)
            continue;  // Only relevant if searching for a packet type

        packet->type = desc->type;

        /* Read the payload length. */
        if (!serial_get_byte(&packet->length))
            return PACKET_READ_IO_ERROR;

        /* Validate fixed-length packets before reading their contents. */
        if (desc->payload_length != VARIABLE_LENGTH &&
            packet->length != (uint8_t)desc->payload_length)
            return PACKET_READ_BAD_LENGTH;

        special_length = desc->special_length;
    }


    packet->type = byte;


    /*
     * ------------------------------------------------------------
     * Read payload length.
     * ------------------------------------------------------------
     */

    if (!serial_get_byte(&packet->length))
        return false;


    if (packet->length > MAX_PAYLOAD) {
        /*
         * Invalid packet.
         *
         * We return an error. The next call will begin searching
         * for a new packet type.
         */
        return false;
    }


    /*
     * ------------------------------------------------------------
     * Read special bytes.
     * ------------------------------------------------------------
     */

    for (unsigned i = 0; i < special_len; i++) {

        if (!serial_get_byte(&packet->special[i]))
            return false;
    }


    /*
     * ------------------------------------------------------------
     * Read payload.
     * ------------------------------------------------------------
     *
     * A payload byte can have any value, including 18, 22 or 25.
     * It is simply data here.
     */

    for (unsigned i = 0; i < packet->length; i++) {

        if (!serial_get_byte(&packet->payload[i]))
            return false;
    }


    /*
     * ------------------------------------------------------------
     * Read checksum.
     * ------------------------------------------------------------
     */

    if (!serial_get_byte(&byte))
        return false;


    /*
     * Check checksum.
     */
    if (packet_checksum(packet, special_len) != byte)
    return false;

    
    return true;
}


/*
 * ------------------------------------------------------------------------
 * Example packet processing
 * ------------------------------------------------------------------------
 */

static void process_packet(const Packet *packet)
{
    printf("\nPacket type = %u\n", packet->type);
    printf("Payload length = %u\n", packet->length);


    printf("Special:");

    /*
     * Determine special-byte count again.
     */
    uint8_t special_len;

    if (!find_packet_type(packet->type, &special_len))
        return;

    for (unsigned i = 0; i < special_len; i++)
        printf(" %02X", packet->special[i]);

    printf("\n");


    printf("Payload:");

    for (unsigned i = 0; i < packet->length; i++)
        printf(" %02X", packet->payload[i]);

    printf("\n");
}


/*
 * ------------------------------------------------------------------------
 * Main
 * ------------------------------------------------------------------------
 */

int main(int argc, char **argv)
{
    Packet packet;


    if (argc != 2) {
        fprintf(stderr, "Usage: %s <serial-device>\n", argv[0]);
        return EXIT_FAILURE;
    }


    if (!serial_open(argv[1]))
        return EXIT_FAILURE;


    printf("Listening on %s at 115200 8N1...\n", argv[1]);


    for (;;) {

        if (read_packet(&packet)) {

            process_packet(&packet);

        } else {

            /*
             * A bad packet is simply discarded.
             *
             * The next call to read_packet() starts looking
             * for a new valid packet type.
             */
            fprintf(stderr, "Bad packet\n");
        }
    }


    serial_close();

    return EXIT_SUCCESS;
}

#endif