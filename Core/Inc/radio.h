/*
 * radio.h
 *
 *  Created on: Mar 13, 2025
 *      Author: TBA
 */

#ifndef INC_RADIO_H_
#define INC_RADIO_H_
#if RADIO==1
#include "S2LP_Gpio.h"

#define DEFAULT_XTAL  26000000
#define DEFAULT_RANGE 2
#define REG_CNT 0xFF
#define MIN_ISM_BAND 0
#define MAX_ISM_BAND 15
typedef enum {
	    RADIO_CW_OK = 0,
	    RADIO_CW_ERR_READY,     /* S2-LP did not reach READY before reconfiguration */
	    RADIO_CW_ERR_CONFIG,    /* channel/modulation read back differs from setting */
	    RADIO_CW_ERR_LOCK,      /* synthesizer does not lock (stuck in LOCK_ST/LOCKON) */
	    RADIO_CW_ERR_TX,        /* S2-LP not in TX state after strobe */
	    RADIO_CW_CNT
} radio_cw_e;

void radio_config_print(const char *title);
void radio_dump(char *pre);
void radio_dump_reg2xml(char *pre);
void radio_print(char *pre);
void radio_state_0();
void radio_state(char *pre);
radio_cw_e radio_set_cw(int8_t channel);
const char *radio_cw2str(radio_cw_e res);
void radio_verify_frequency(void);

void radio_print_irq(S2LPIrqs* pIrq);
#endif
#endif /* INC_RADIO_H_ */
