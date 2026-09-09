/*
 ___ ___   _____ __    _  _ __  _ _____ _ _     __ ___  __  _  _____ __  _  
| __| \ \_/ | __| _\  | || |  \| |_   _| | |   |  | _ \/__\| |/ | __|  \| | 
| _|| |> , <| _|| v | | \/ | | ' | | | | | |_  | -| v | \/ |   <| _|| | ' | 
|_| |_/_/ \_|___|__/   \__/|_|\__| |_| |_|___| |__|_|_\\__/|_|\_|___|_|\__| 
2026
firmware for MC33390 module or the bitbang J1850VPW Transceiver that acts like xc68hc58pro
*/

#include "J1850-VPW.h"
// Define pin numbers for the MC33390 J1850 VPW transceiver
#define J1850_VPW_RX 10   // RXD from MC33390 -> Arduino input
#define J1850P_TX    11   // TXD to MC33390   -> Arduino output

j1850 vpw;                       
byte rx_buf[MAX_MESSAGE_SIZE];       // Buffer for received messages

bool sent = false;

enum Command {
  STANDBY,
  RX,
  TX,
  IDN
};

Command currentCommand = STANDBY;

void setup() {
  Serial.begin(115200);
  vpw.init(J1850_VPW_RX, J1850P_TX, false);   // so we don't need the library's built-in monitor output too. so false.
}

// Poll for one incoming J1850 frame; print it if one was received and passes CRC
void rxdata() {
  if (vpw.accept(rx_buf, true)) {   // true = verify CRC on the received frame
    Serial.print("RX: ");
    for (int i = 0; i < vpw.rx_nbyte; i++) {
      if (rx_buf[i] < 0x10) Serial.print('0');
      Serial.print(rx_buf[i], HEX);
      Serial.print(i == vpw.rx_nbyte - 1 ? "\n" : " ");
    }
  }
}

void checkForCommand() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command.equalsIgnoreCase("rx")) {
      currentCommand = RX;
    } else if (command.equalsIgnoreCase("standby")) {
      currentCommand = STANDBY;
    } else if (command.equalsIgnoreCase("tx")) {
      currentCommand = TX;
    } else if (command.equalsIgnoreCase("idn")) {
      currentCommand = IDN;
    } else {
      Serial.println("MSG: Unknown command");
    }
  }
}

void loop() {
  switch (currentCommand) {
    case RX:
      checkForCommand();
      rxdata(); // Continuously poll for incoming frames in RX mode
      break;

    case STANDBY:
      checkForCommand();
      // Do nothing, just wait for new commands
      break;

    case TX: {
      sent = false;
      Serial.println("RTS");
      while (!sent) {
        if (Serial.available() > 0) {
          String tosend = Serial.readStringUntil('\n');
          tosend.trim();

          // MAX_MESSAGE_SIZE counts the CRC byte the library appends -1 for crc
          int nbytes = tosend.length() / 2;

          if (tosend.length() == 0 || tosend.length() % 2 != 0) {
            Serial.println("MSG: Invalid data length. Exiting TX Mode.");
            sent = true;
          } else if (nbytes > (MAX_MESSAGE_SIZE - 1)) {
            Serial.print("MSG: Message too long. Max ");
            Serial.print(MAX_MESSAGE_SIZE - 1);
            Serial.println(" bytes. Exiting TX Mode.");
            sent = true;
          } else {
            bool valid = true;
            byte data[MAX_MESSAGE_SIZE]; // needs room for the CRC byte the library appends
            for (int i = 0; i < nbytes; ++i) {
              String byteStr = tosend.substring(2 * i, 2 * i + 2);
              if (!isHexadecimalDigit(byteStr.charAt(0)) || !isHexadecimalDigit(byteStr.charAt(1))) {
                valid = false;
                break;
              }
              data[i] = strtol(byteStr.c_str(), NULL, 16);
            }
            if (valid) {
              if (vpw.send(data, nbytes)) { 
                Serial.println("MSG: Message sent successfully.");
              } else {
                Serial.println("MSG: Send failed.");
              }
              sent = true;
            } else {
              Serial.println("MSG: Invalid data format. Exiting TX Mode.");
              sent = true; // have to set it to true to exit
            }
          }
        }
      }
      currentCommand = STANDBY;
      break;
    }

    case IDN:
      // Print switch to standby mode
      Serial.println("MC33390-VPW v0.1");
      currentCommand = STANDBY;
      break;
  }
}
