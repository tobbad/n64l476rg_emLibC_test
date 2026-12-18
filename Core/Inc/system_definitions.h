/*
 * system_definition.h
 *
 *  Created on: 26.05.2026
 *      Author: tba
 */

#ifndef INC_SYSTEM_DEFINITIONS_H_
#define INC_SYSTEM_DEFINITIONS_H_
#ifndef MY_BUTTON_CNT
#define MY_BUTTON_CNT 8
#endif

#ifndef TX_BUFFER_SIZE
#define TX_BUFFER_SIZE 96
#endif
#ifndef RX_BUFFER_SIZE
#define RX_BUFFER_SIZE sizeof(AppliFrame_t)
#endif

#define USB_TX_BUFFER_SIZE        1024
#define MAX_HUB_CNT               2
#define SYNCHRONIZATION_THRESHOLD 15 // How many correct slot are received
#define RECEIVED_THRESHOLD        8
#define USB_ENUM_TIMEOUT_MS       1000// Wie lange beim Start auf das Ende der USB Enumeration gewartet wird
#define CYCLE_MS                  1   // Time in ms for radio ssi scan
#define SS_TX_SS                  7  // must be higher than 1, correction in sub slot to the actual cycle declares always the ss before the next frame for sending
#define SS_RX_SS                  -1  // Relativ to recieved slot Modification to the subslot sign is used
#define SS_SUBSLOT_RX_DIFF        3  // difference in subslot a to local cycle a receive package is not special notified
#define BLINKING_MS               500
#define BLINKING_CNT              500  // Key led blinking update multiplied by slot time
#define BLINKING_IT_CNT           5
#define MY_SLOT_CNT               8
#define MASTER_ONCE_IN_CYCLE      0
#define CW_DURATION_MS            100

#define USE_26MHz_OSCI 1 // Osci not crystal!

#endif /* INC_SYSTEM_DEFINITIONS_H_ */
