/*
 * rb_system.h
 *
 *  Created on: 01.01.2026
 *      Author: badi
 */

#ifndef INC_RB_SYSTEM_H_
#define INC_RB_SYSTEM_H_
#include "common.h"
#include "gpio_port.h"
#include "AppliFrame.h"
#include "buffer.h"
#include "device.h"
#include "cycle.h"

typedef enum {
    user_led,
    radio_led,
    debug_pin,
    _user_pin,
    buzzer_pin,
    USER_LED_CNT
} user_pin_e;

typedef enum {
    dfu,
    normal,
    BINARY_CNT
} binary_e;

typedef struct rb_system_s{
    dev_handle_t sDev;
    dev_handle_t eDev;
    int8_t       channel;
    gpio_port_t  *user_pin;
    AppliFrame_t *txFrame;
    AppliFrame_t *rxFrame;
    dev_handle_t hdl;
    uint8_t      forceSend;
    buffer_t     *usb_txBuffer;
    buffer_t     *usb_rxBuffer;
    int8_t       rxReady;
    uint8_t      rxSize;
    int8_t       txDone;
    state_t *    system_state;
    bool         xBee;
    bool         doSend;
    bool         radio_state; // true is on , false is off
    bool         keep_alive;
    char         usbSerial[2*UNIQ_ID_LEN+1];
    uint32_t     flush;
    binary_e     binary_t;
} rb_system_t;

#define IS_RADIO_BELL   1

extern rb_system_t rb_system;
dev_handle_t rb_system_init(state_t * system_state);
void rb_system_info(char *);
void rb_set_up_system(void);
void rb_system_reset();
system_state_e rb_check_sync();
em_msg rb_action(char *cmd);
em_msg rb_user_led_on(user_pin_e nr);
em_msg rb_user_led_off(user_pin_e nr);
em_msg rb_user_led_toggle(user_pin_e nr);


#endif /* INC_RB_SYSTEM_H_ */
