# ECH-McP-Monitor

A program to monitor MpC hardware-to-application messages.

The purpose of this program is to monitor messages exchanged between the MpC hardware and the MpC Manager. The received packets are decoded and used to feed a dashboard displaying trains arriving at the main station.

## 1. PC Setup

We need to split the serial connection so that the original communication between the MpC hardware and the MpC Manager remains unaffected.

One path forwards the communication to the MpC Manager, while the other provides a copy of the data to ECH-McP-Monitor.

On a Windows PC, we use **com0com** to create virtual serial ports and **hub4com** to distribute the serial data.

The physical serial port connected to the MpC hardware is **COM3**.

### 1.1 Create Virtual Serial Ports

We create two virtual COM ports using com0com:

    install 0 PortName=COM10
    install 1 PortName=COM11

This creates two virtual serial connections:

- COM10 ↔ CNCB0
- COM11 ↔ CNCB1

The applications will connect to COM10 and COM11, respectively. hub4com uses the corresponding CNCB ports.

### 1.2 Configure hub4com

hub4com connects three serial ports:

| Port | Connection | Purpose |
|---|---|---|
| 0 | COM3 | Physical connection to MpC hardware |
| 1 | CNCB0 | Connection to MpC Manager (COM10) |
| 2 | CNCB1 | Connection to ECH-McP-Monitor (COM11) |

The desired data routing is:

| Source | Destination | Purpose |
|---|---|---|
| MpC hardware | MpC Manager | Normal communication |
| MpC hardware | ECH-McP-Monitor | Monitor incoming messages |
| MpC Manager | MpC hardware | Normal communication |
| MpC Manager | ECH-McP-Monitor | Monitor outgoing messages |
| ECH-McP-Monitor | — | No data forwarded |

The monitor is therefore a passive observer: it receives copies of the communication in both directions but does not interfere with the original data exchange.

### 1.3 Start hub4com

The following batch script starts hub4com with the required connections and routing:

    @echo off

    cd /d "C:\Program Files\com0com"

    hub4com.exe ^
        --baud=115200 ^
        --route=0:1,2 ^
        --route=1:0 ^
        --route=2: ^
        \\.\COM3 ^
        \\.\CNCB0 ^
        \\.\CNCB1

    pause

The serial connection is configured for **115200 baud**.

The routing rules ensure that:

- Data received from COM3 is forwarded to both virtual connections.
- Data received from CNCB0 is forwarded to COM3 and copied to CNCB1.
- Data received from CNCB1 is not forwarded anywhere.

This allows ECH-McP-Monitor to observe the complete communication without sending anything back to the MpC system.


                  COM3
               MpC Hardware
                    |
                    |
                 Port 0
                    |
                 hub4com
                 /     \
                /       \
           Port 1       Port 2
             |             |
           CNCB0         CNCB1
             |             |
           COM10         COM11
             |             |
         MpC Manager   ECH-McP-Monitor
             |
             |
        Commands back
          to MpC

### 1.4 Application Configuration

Configure the applications as follows:

| Application | Serial Port | Baud Rate |
|---|---|---|
| MpC Manager | COM10 | 115200 |
| ECH-McP-Monitor | COM11 | 115200 |

Both applications must use the same serial communication parameters as the physical MpC connection.

### 1.5 Setup McP Manager

The serial port COM10 needs to be set in the McP configuration.

### 1.6 Verification

Before using this setup with the actual MpC system, verify that:

- The MpC Manager communicates normally with the MpC hardware.
- ECH-McP-Monitor receives data in both directions.
- Data sent by ECH-McP-Monitor is not forwarded to the MpC hardware.

This ensures that the monitor operates as a passive observer and does not interfere with the original communication.

To see all virtual ports created, use the list command in com0com. For example:

    list

    CNCA0 PortName=COM10
    CNCB0 PortName=COM11
    CNCA1 PortName=COM12
    CNCB1 PortName=COM13

or use the window:

    Open Device Manager → Ports (COM & LPT).


Checking actual serial configuration. The following command prints out information about each serial communication.

    hub4com --help=serial

Look for: 

    Open("\\.\COM3", baud=115200, data=8, parity=no, stop=1, ...)

a simple test:

  1. Start hub4com.
  2. Start a terminal on COM10.
  3. Start another terminal on COM11.
  4. Send some test characters from COM10.
  5. Check whether they appear on COM11.
  6. Send characters from COM11 and verify that they do not appear on COM10.


!!! to check: 

Does the MpC connection uses hardware handshake (RTS/CTS), or is it simply a three-wire serial connection (TX, RX, GND)?

( will impact the batch file to be included here... )


## The McP Monitor Program

... lots to document .... 