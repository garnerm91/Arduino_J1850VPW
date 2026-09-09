/*Example usage of J1850-VPW

*/
#include "J1850-VPW.h"

// Define J1850 pins
#define J1850_VPW_RX 10
#define J1850P_TX 11



j1850 vpw; // Instantiate the J1850 object
byte rx_buf[MAX_MESSAGE_SIZE];      //Buffer array for storing received messages, up to 12 bytes in length (3 header, max 8 payload, 1 CRC)

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        ;
    }
    vpw.init(J1850_VPW_RX, J1850P_TX, true); // Initialize the J1850 VPW module and Enable monitoring (review mode)
    delay(500);
    vpw.easy_send(6, 0x6C, 0xFE, 0xF0, 0x28, 0x00, 0xF0); //mute
    delay(1000);
    vpw.easy_send(6, 0x99, 0x01, 0x43, 0x41, 0x4c, 0x31); //magic
    delay(1000);
    vpw.easy_send(6, 0x99, 0x04, 0x03, 0x00, 0x00, 0x00); //options
    delay(1000);
     vpw.easy_send(6, 0x6C, 0xFE, 0xF0, 0x28, 0x00, 0xF0); //mute
    delay(1000);
    vpw.easy_send(6, 0x99, 0x01, 0x43, 0x41, 0x4c, 0x31); //magic
    delay(500);
    vpw.easy_send(6, 0x99, 0x99, 0x43, 0x41, 0x4c, 0x31); //save
}

void loop() {
   //vpw.easy_send(6, 0x6C, 0xFE, 0xF0, 0x28, 0x00, 0xF0);
   if (vpw.accept(rx_buf)) { 
    //Checks for Traffic, will print since monitor is on
    //  Tx buffer (message that was sent above) is also re-printed here because monitoring is set to ON
   }
}
/*
       vpw.easy_send(msg length, H1, H2, H3, DD, DD, DD, DD, DD, DD, DD, DD)
       msg length is the number of bytes
       H1 = header byte 1 message priority
       H2 = header byte 2 destination
       H3 = header byte 3 source
       DD = message with maximum 8 bytes.
*/