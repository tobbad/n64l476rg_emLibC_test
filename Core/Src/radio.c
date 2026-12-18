/*
 * radio.c
 *
 *  Created on= Mar 13, 2025
 *      Author= TBA
 */
#include "common.h"
#include "serial.h"
#include "radio.h"
#if radio==1
#include "rb_system.h"
#include "S2LP_Regs.h"
#include "p2p_demo_settings.h"
#include "S2LP_PktStack.h"
#include "S2LP_General.h"
#include "S2LP_Radio.h"
#include "S2LP_Gpio.h"
#include "S2LP_Commands.h"
#include "s2868a2.h"
#include "s2lp_sdkapi_mapping.h"
#include "app_x-cube-subg2.h"
#define REG_CNT 0xFF

typedef enum radio_state_s{
	STAND_BY       = 0x02 , /*!< STAND_BY */
	SLEEP_A        = 0x01 , /*!< SLEEP_A */
	SLEEP_B        = 0x03 , /*!< SLEEP_B */
	R_READY        = 0x00 , /*!< READY */
	LOCKST         = 0x14 , /*!< LOCKST */
	LOCKON         = 0x0C , /*!< LOCKON */
	RX             = 0x30 , /*!< RX */
	TX             = 0x5C , /*!< TX */
	SYNTH_SETUP    = 0x50 , /*!< SYNTH_SETUP */
    WAIT_SLEEP     = 0x7C , /*!< WAIT_SLEEP */

} radio_state_e;

static idx2str_t radio_state2str[] = {
    { .str = "STAND_BY      ", .idx = STAND_BY }, /*!< sleep state */
    { .str = "SLEEP_A       ", .idx = SLEEP_A }, /*!< SLEEP_A */
    { .str = "SLEEP_B       ", .idx = SLEEP_B }, /*!< SLEEP_B */
    { .str = "READY         ", .idx = R_READY }, /*!< READY */
    { .str = "LOCKST        ", .idx = LOCKST }, /*!< LOCKST */
    { .str = "LOCKON        ", .idx = LOCKON }, /*!< LOCKON */
    { .str = "RX            ", .idx = RX }, /*!< RX */
    { .str = "TX            ", .idx = TX }, /*!< TX */
    { .str = "SYNTH_SETUP   ", .idx = SYNTH_SETUP }, /*!< SYNTH_SETUP */
    { .str = "WAIT_SLEEP    ", .idx = WAIT_SLEEP }, /*!< WAIT_SLEEP */
};

idxa2str_t rstatea2str = {
    .cnt = ELCNT(radio_state2str),
    .entry = (idx2str_t*)&radio_state2str
};



static idx2str_t radio_cw_state2str[] = {
     {"OK"                       , .idx = RADIO_CW_OK         },
     {"READY not reached"        , .idx = RADIO_CW_ERR_READY  },
     {"config read back mismatch", .idx = RADIO_CW_ERR_CONFIG },
     {"synthesizer lock error"   , .idx = RADIO_CW_ERR_LOCK   },
     {"TX state not reached"     , .idx = RADIO_CW_ERR_TX     },
};

idxa2str_t _radio_cw2str = {
    .cnt = ELCNT(radio_cw_state2str),
    .entry = (idx2str_t*)&radio_cw_state2str
};


static idx2str_t mod2str[] = {
    { .str = "MOD_NO_MOD    ", .idx = 0x70 }, /*!< CW modulation selected */
    { .str = "MOD_2FSK      ", .idx = 0x00 }, /*!< 2-FSK modulation selected */
    { .str = "MOD_4FSK      ", .idx = 0x10 }, /*!< 4-FSK modulation selected */
    { .str = "MOD_2GFSK_BT05", .idx = 0xA0 }, /*!< G2FSK modulation selected with BT = 0.5 */
    { .str = "MOD_2GFSK_BT1 ", .idx = 0x20 }, /*!< G2FSK modulation selected with BT = 1 */
    { .str = "MOD_4GFSK_BT05", .idx = 0xB0 }, /*!< G4FSK modulation selected with BT = 0.5 */
    { .str = "MOD_4GFSK_BT1 ", .idx = 0x30 }, /*!< G4FSK modulation selected with BT = 1 */
    { .str = "MOD_ASK_OOK   ", .idx = 0x50 }, /*!< OOK modulation selected. */
    { .str = "MOD_POLAR     ", .idx = 0x60 }, /*!< OOK POLAR modulation selected. */
};

idxa2str_t moda2str = {
    .cnt = ELCNT(mod2str),
    .entry = (idx2str_t*)&mod2str
};

static idx2str_t irq2str[] = {
    { .str = "IRQ_RX_DATA_READY        ", .idx = 0 },  /*!< IRQ: RX data ready */
    { .str = "IRQ_RX_DATA_DISC         ", .idx = 1 },  /*!< IRQ: RX data discarded (upon filtering) */
    { .str = "IRQ_TX_DATA_SENT         ", .idx = 2 },  /*!< IRQ: TX data sent */
    { .str = "IRQ_MAX_RE_TX_REACH      ", .idx = 3 },  /*!< IRQ: Max re-TX reached */
    { .str = "IRQ_CRC_ERROR            ", .idx = 4 },  /*!< IRQ: CRC error */
    { .str = "IRQ_TX_FIFO_ERROR        ", .idx = 5 },  /*!< IRQ: TX FIFO underflow/overflow error */
    { .str = "IRQ_RX_FIFO_ERROR        ", .idx = 6 },  /*!< IRQ: RX FIFO underflow/overflow error */
    { .str = "IRQ_TX_FIFO_ALMOST_FULL  ", .idx = 7 },  /*!< IRQ: TX FIFO almost full */
    { .str = "IRQ_TX_FIFO_ALMOST_EMPTY ", .idx = 8 },  /*!< IRQ: TX FIFO almost empty */
    { .str = "IRQ_RX_FIFO_ALMOST_FULL  ", .idx = 9 },  /*!< IRQ: RX FIFO almost full */
    { .str = "IRQ_RX_FIFO_ALMOST_EMPTY ", .idx = 10 }, /*!< IRQ: RX FIFO almost empty  */
    { .str = "IRQ_MAX_BO_CCA_REACH     ", .idx = 11 }, /*!< IRQ: Max number of back-off during CCA */
    { .str = "IRQ_VALID_PREAMBLE       ", .idx = 12 }, /*!< IRQ: Valid preamble detected */
    { .str = "IRQ_VALID_SYNC           ", .idx = 13 }, /*!< IRQ: Sync word detected */
    { .str = "IRQ_RSSI_ABOVE_TH        ", .idx = 14 }, /*!< IRQ: RSSI above threshold */
    { .str = "IRQ_WKUP_TOUT_LDC        ", .idx = 15 }, /*!< IRQ: Wake-up timeout in LDC mode */
    { .str = "IRQ_READY                ", .idx = 16 }, /*!< IRQ: READY state */
    { .str = "IRQ_STANDBY_DELAYED      ", .idx = 17 }, /*!< IRQ: STANDBY state after MCU_CK_CONF_CLOCK_TAIL_X clock cycles */
    { .str = "IRQ_LOW_BATT_LVL         ", .idx = 18 }, /*!< IRQ: Battery level below threshold*/
    { .str = "IRQ_POR                  ", .idx = 19 }, /*!< IRQ: Power On Reset */
    { .str = "IRQ_BOR                  ", .idx = 20 }, /*!< IRQ: Brown out event (both accurate and inaccurate)*/
    { .str = "IRQ_LOCK                 ", .idx = 21 }, /*!< IRQ: LOCK state */
    { .str = "IRQ_VCO_CALIBRATION_END  ", .idx = 22 }, /*!< IRQ: End of VCO calibration procedure */
    { .str = "IRQ_PA_CALIBRATION_END   ", .idx = 23 }, /*!< IRQ: End of PA calibration procedure */
    { .str = "IRQ_PM_COUNT_EXPIRED     ", .idx = 24 }, /*!< IRQ: only for debug; Power Management startup timer expiration (see reg PM_START_COUNTER, 0xB5) */
    { .str = "IRQ_XO_COUNT_EXPIRED     ", .idx = 25 }, /*!< IRQ: only for debug; Crystal oscillator settling time counter expired */
    { .str = "IRQ_TX_START_TIME        ", .idx = 26 }, /*!< IRQ: only for debug; TX circuitry startup time; see TX_START_COUNTER */
    { .str = "IRQ_RX_START_TIME        ", .idx = 27 }, /*!< IRQ: only for debug; RX circuitry startup time; see TX_START_COUNTER */
    { .str = "IRQ_RX_TIMEOUT           ", .idx = 28 }, /*!< IRQ: RX operation timeout */
    { .str = "IRQ_RX_SNIFF_TIMEOUT     ", .idx = 29 }, /*!< IRQ: RX sniff opeartion timeout */
};


idxa2str_t irqa2str = {
    .cnt = ELCNT(irq2str),
    .entry = (idx2str_t*)&irq2str
};

void radio_config_print(const char *title) {
    PktStackInit pxPktStackInit;
    SRadioInit   radio;
    if (title != NULL) {
        printf("%s" NL, title);
    }
    const char *version_api = (char *)&S2LPGeneralLibraryVersion();
    S2LPPktStackGetInfo(&pxPktStackInit);
    printf("API Version         = %s " NL, version_api);
    printf("xPreambleLength     = %d " NL, pxPktStackInit.xPreambleLength);
    printf("xSyncLength         = %d " NL, pxPktStackInit.xSyncLength);
    printf("lSyncWords          = 0x%lx" NL, pxPktStackInit.lSyncWords);
    printf("xFixVarLength       = %d " NL, pxPktStackInit.xFixVarLength);
    printf("cExtendedPktLenField= %d " NL, pxPktStackInit.cExtendedPktLenField);
    printf("xCrcMode            = 0x%02x " NL, pxPktStackInit.xCrcMode);
    printf("xFec                = %d " NL, pxPktStackInit.xFec);
    printf("xDataWhitening      = %d " NL, pxPktStackInit.xDataWhitening);
    S2LPRadioGetInfo(&radio);
    printf("lBandwidth          = %ld " NL, radio.lBandwidth);
    printf("lDatarate           = %ld " NL, radio.lDatarate);
    printf("lFreqDev            = %ld " NL, radio.lFreqDev);
    printf("lFrequencyBase      = %ld " NL, radio.lFrequencyBase);
    ModulationSelect idx;
    idx = S2LPRadioGetModulation();
    printf("Modulation          = %s" NL, idxa2str(&irqa2str, idx));
    int32_t rssidBm = S2LPRadioGetRssidBmRun();
    printf("RssiThreshold [dBm] = %ld" NL, rssidBm);
    uint8_t ch = S2LPRadioGetChannel();
    printf("Channel             = %d" NL, ch);
    printf("Conf    Slot        = 0x%1x" NL, cycle_get_slot(&cycle));
    printf("ActSlot/Subslot     = 0x%1x / 0x%1x" NL, cycle_act_slot(&cycle), cycle_act_sub_slot(&cycle));
//    S2LPState rIdx =  ((uint8_t)g_xStatus).MC_STATE);
//    printf("State               = %s " NL, idxa2str(&rstatea2str, rIdx));
}

#define RADIO_STATE_TIMEOUT_MS 10

static bool radio_wait_state(S2LPState state) {
    uint32_t start = HAL_GetTick();
    do {
        S2LPRefreshStatus();
        if (g_xStatus.MC_STATE == state) return true;
    } while ((HAL_GetTick() - start) < RADIO_STATE_TIMEOUT_MS);
    return false;
}

/* Channel/modulation changes are only taken over by the synthesizer on the
   READY -> LOCK -> TX transition, so always abort RX/TX and go to READY first. */
static bool radio_go_ready(void) {
    S2LP_CMD_StrobeSabort();
    S2LP_CMD_StrobeReady();
    return radio_wait_state(MC_STATE_READY);
}

radio_cw_e radio_set_cw(int8_t channel) {
    radio_cw_e res = RADIO_CW_OK;
    uint8_t    reg_ch;
    uint32_t   freq;
    ModulationSelect mod;

    if (!radio_go_ready()) {
        res = RADIO_CW_ERR_READY;
        goto out;
    }
    if (channel < 0) {
        // CW on own channel
        reg_ch = 2 * rb_system.channel;
        mod    = MOD_NO_MOD;
        S2LPRadioSetChannel(reg_ch);
        S2LP_RADIO_SetModulation(mod);
        S2LP_PCKT_HNDL_SetTxMode(PN9_TX_MODE);
    } else {
        // Reset to modulation, stay in READY: the cycle starts RX/TX itself
        reg_ch = 2 * channel;
        mod    = MOD_2FSK;
        S2LPRadioSetChannel(reg_ch);
        S2LP_RADIO_SetModulation(mod);
        S2LP_PCKT_HNDL_SetTxMode(NORMAL_TX_MODE);
    }
    if ((S2LPRadioGetChannel() != reg_ch) || (S2LPRadioGetModulation() != mod)) {
        res = RADIO_CW_ERR_CONFIG;
        goto out;
    }
    if (channel >= 0) {
        printf("Go to normal mode"NL);
        goto out;
    }
    freq = S2LPRadioGetFrequencyBase() + reg_ch * S2LPRadioGetChannelSpace();
    printf("Set CW@ %f kHz (reg channel %d)" NL, freq / 1000.0, reg_ch);
        S2LP_CMD_StrobeTx();
    if (!radio_wait_state(MC_STATE_TX)) {
        /* Stuck in LOCK_ST/LOCKON: the synthesizer does not lock (VCO calibration) */
        res = ((g_xStatus.MC_STATE == MC_STATE_LOCK_ST) || (g_xStatus.MC_STATE == MC_STATE_LOCKON))
              ? RADIO_CW_ERR_LOCK : RADIO_CW_ERR_TX;
    }
out:
    if (res != RADIO_CW_OK) {
        uint8_t synt[4], vco[2];
        printf("radio_set_cw(%d) failed: %s, MC_STATE=0x%02x" NL,
               channel, idxa2str(&_radio_cw2str,res), g_xStatus.MC_STATE);
        S2LPSpiReadRegisters(SYNT3_ADDR, 4, synt);
        S2LPSpiReadRegisters(VCO_CALIBR_OUT1_ADDR, 2, vco);
        printf("  XTAL=%lu Hz, base=%lu Hz, chspace=%lu Hz, refdiv=%d, digdiv=%d" NL,
               S2LPRadioGetXtalFrequency(), S2LPRadioGetFrequencyBase(),
               S2LPRadioGetChannelSpace(), S2LPRadioGetRefDiv(), S2LPRadioGetDigDiv());
        printf("  SYNT3..0=%02x %02x %02x %02x, VCO_CALIBR_OUT1/0=%02x %02x" NL,
               synt[0], synt[1], synt[2], synt[3], vco[0], vco[1]);
        S2LP_CMD_StrobeSabort();
    }
    return res;
}

const char *radio_cw2str(radio_cw_e res){
	return idxa2str(&_radio_cw2str,res);
}

void radio_verify_frequency(void){
    uint32_t freqHz = S2LPRadioGetFrequencyBase();
    uint32_t bwHz = S2LPRadioGetChannelBW();
    uint32_t drBps = S2LPRadioGetDatarate();
    printf("*********radio_verify_frequency********"NL);
    printf("[Radio] Base Freq= %lu Hz"NL, freqHz);
    printf("[Radio] Bandwith = %lu Hz"NL, bwHz);
    printf("[Radio] Datarate = %lu bps"NL , drBps);
    /* Falls Spektrumanalysator einen Versatz zeigt: */
    /* Beispiel: Sender liegt bei 433.008 MHz => Offset = +8000 Hz */
    /* S2LPRadioSetFrequencyOffset(8000); */
}
void radio_dump(char *pre) {
    uint8_t data;
    if (pre) {
        printf("%s" NL, pre);
    }
    for (uint8_t i = 0; i < 0xFE; i++) {
        S2LPSpiReadRegisters(i, 1, &data);
        printf("Radio register[%02x] = 0x%02x" NL, i, data);
    }
}


void radio_reg2xml(uint8_t reg, uint8_t val) {
    printf("  <Register>"NL);
    printf("    <Address>%02X</Address>" NL, reg);
    printf("    <Value>0x%02X</Value>" NL, val);
    printf("    <Hidden>false</Hidden>" NL);
    printf("  </Register>"NL);
}

void radio_dump_reg2xml(char *pre) {
    uint8_t val;
    if (pre) {
        printf("%s" NL, pre);
    }
    print_e save_mode = serial_mode_get();
    serial_mode_set(RAW);
    printf("<Registers>" NL);
    printf("<Device>S2LP</Device>" NL);
    printf("<Version>15.11.19</Version>" NL);
    for (uint16_t adr = 0; adr < 0xFE; adr++) {
        S2LPSpiReadRegisters(adr, 1, &val);
        radio_reg2xml(adr, val);
    }
    printf("</Registers>" NL);
    serial_mode_set(save_mode);

}


void radio_print(char *pre) {
    uint8_t data[REG_CNT];
    if (pre) {
        printf("%s" NL, pre);
    }
    for (uint8_t i = 0; i < REG_CNT; i++) {
        S2LPSpiReadRegisters(i, 1, &data[i]);
    }
    print_buffer((uint8_t *)&data, REG_CNT, pre);
}

void radio_state_0() {
    uint8_t mc;
    S2LPSpiReadRegisters(MC_STATE0_ADDR, 1, &mc);
    uint8_t idx = (mc && STATE_REGMASK) >> 1;
    printf("Radio state = %s (state= %s)"  NL, idxa2str(&irqa2str, idx), (mc && 0x01) == 1 ? "X_ON" : "X_OFF");
}

void radio_state(char *pre) {
    if (pre) {
        printf("%s" NL, pre);
    }
    uint8_t mc;
    S2LPSpiReadRegisters(MC_STATE0_ADDR, 1, &mc);
    printf("Stateregister 0= 0x%2x = 0x%02x" NL, MC_STATE0_ADDR, mc);
    uint8_t idx = (mc && STATE_REGMASK) >> 1;
    printf("State          = %s" NL, idxa2str(&irqa2str, idx));
    printf("XO_ON          = %s" NL, (mc && 0x01) == 1 ? "true" : "false");
    S2LPSpiReadRegisters(MC_STATE1_ADDR, 1, &mc);
    printf("Stateregister 1= 0x%2x is 0x%02x" NL, MC_STATE1_ADDR, mc);
    printf("RCO_CAL_OK     = %s" NL, ((mc && RCO_CAL_OK_REGMASK) >> 4) == 1 ? "true" : "false");
    printf("ANT_SEL        = %s" NL, ((mc && ANT_SEL_REGMASK) >> 3) == 1 ? "true" : "false");
    printf("TX_FIFO_FULL   = %s" NL, ((mc && TX_FIFO_FULL_REGMASK) >> 2) == 1 ? "true" : "false");
    printf("RX_FIFO_EMPTY  = %s" NL, ((mc && RX_FIFO_EMPTY_REGMASK) >> 1) == 1 ? "true" : "false");
    printf("ERROR_LOCK     = %s" NL, (mc && ERROR_LOCK_REGMASK) == 1 ? "true" : "false");
}

void radio_print_irq(S2LPIrqs* pIrq) {
    if (!pIrq)  return;
    uint32_t * _pIrq = (uint32_t *)pIrq;
    printf("IRQ Called: IRQ: 0x%04lx: "NL, *_pIrq);
    for (uint8_t i = 0; i < sizeof(S2LPIrqs) * 8; i++) {
        if (*_pIrq & (1 << i)){
            char  *irq_s = irq2str[i].str;
            printf("%s"NL, irq_s);
        }
    }
}
#endif
