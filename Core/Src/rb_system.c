/*
 * rb_system.c
 *
 *  Created on: 01.01.2026
 *      Author: badi
 */
#include "rb_system.h"
#include "AppliFrame.h"
#include "main.h"
#include "serial.h"
#include "stateled.h"
#include "system_definitions.h"
#include "options.h"
#include "cycle.h"
#include "radio_stat.h"
#include "persistent.h"

#ifdef HAL_PCD_MODULE_ENABLED
#if USE_TINY_USB==1
#include "tusb.h"
#include "msc_disc.h"
#include "qspi.h"
#endif
#endif
#define DOC_LEN 50
#define PARA_LEN 9
// clang-format off
gpio_port_t user_pin = {
    .cnt = 6,
    .pin = {
        {.port = GPIOA, .pin = GPIO_PIN_9,  .def = false, .inv = true,  .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  user_led_,
        {.port = GPIOC, .pin = GPIO_PIN_7,  .def = false, .inv = true,  .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  radio_led_,
        {.port = GPIOD, .pin = GPIO_PIN_2,  .def = false, .inv = false, .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  debug_pin_,
        {.port = GPIOB, .pin = GPIO_PIN_15, .def = false, .inv = false, .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  slot_pin,
        {.port = GPIOB, .pin = GPIO_PIN_14, .def = false, .inv = false, .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  sSlot_pin,
        {.port = GPIOB, .pin = GPIO_PIN_13, .def = false, .inv = false, .conf = {.Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL}}, //  sSlot_pin,
    }
};
static gpio_port_t ledline = {
       .cnt =10,
       .pin = {
            { .port = GPIOC, .pin = GPIO_PIN_4,  .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  ddata_0,
            { .port = GPIOB, .pin = GPIO_PIN_13, .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  ddata_1,
            { .port = GPIOB, .pin = GPIO_PIN_14, .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  ddata_2,
            { .port = GPIOB, .pin = GPIO_PIN_15, .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  ddata_3,
            { .port = GPIOB, .pin = GPIO_PIN_1,  .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  ss_toggle,
            { .port = GPIOB, .pin = GPIO_PIN_2,  .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  slot_toggle,
            { .port = GPIOB, .pin = GPIO_PIN_11, .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  cycle_toggle,
            { .port = GPIOB, .pin = GPIO_PIN_12, .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  tx_toggle,
            { .port = GPIOB, .pin = GPIO_PIN_5,  .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  cycle_update,
            { .port = GPIOB, .pin = GPIO_PIN_6,  .def= false,  .inv= false, .conf = { .Mode = GPIO_MODE_OUTPUT_PP, .Speed=GPIO_SPEED_FREQ_LOW, .Pull = GPIO_NOPULL } }, //  rx_toggle,
       },
};

// clang-format on

rb_system_t rb_system = {.rxFrame = &rxFrame, .txFrame = &txFrame };

void helpAction(char * para);
void rssiScan();
void helpAction(char * para);

typedef struct git_submodule_s {
    const char    *hash;
    uint8_t hash_len;
    const char    *name;
    uint8_t name_len;
    const char    *version;
    uint8_t version_len;
} git_submodule_t;

bool rb_git_sm_next(const char **p,
                        size_t *remaining,
                        git_submodule_t *submodule){
    const char *s;
    const char *start;
    if (p == NULL || *p == NULL ||
        remaining == NULL || *remaining == 0 ||
        submodule == NULL){
        return false;
    }
    s = *p;
    // Leerzeichen überspringen
    while (*remaining &&(*s == ' ' || *s == '\t')) {
        s++;
        (*remaining)--;
    }

    if (*remaining == 0){
        return false;
    }

    // HASH
    start = s;

    while (*remaining && *s != ' ' && *s != '\t'){
        s++;
        (*remaining)--;
    }
    submodule->hash = start;
    submodule->hash_len = s - start;
    // Leerzeichen überspringen
    while (*remaining && (*s == ' ' || *s == '\t')) {
        s++;
        (*remaining)--;
    }

    if (*remaining == 0){
        return false;
    }

    // NAME
    start = s;

    while (*remaining &&*s != ' ' && *s != '\t') {
        s++;
        (*remaining)--;
    }

    submodule->name = start;
    submodule->name_len = s - start;
    // Leerzeichen überspringen
    while (*remaining && (*s == ' ' || *s == '\t')) {
        s++;
        (*remaining)--;
    }
    if (*remaining == 0){
        return false;
    }

    // VERSION
    start = s;

    while (*remaining && *s != ' ' && *s != '\t') {
        s++;
        (*remaining)--;
    }

    submodule->version = start;
    submodule->version_len = s - start;
    // Position auf nächstes Tripel setzen
    *p = s;
    return true;
}

void toggleAction(char * para){
    printf("toggle called with para \"%s\""NL, para);
    rb_system.keep_alive = !rb_system.keep_alive;
}

void rssiAction(char * para){
#if RADIO==1
    printf("Scan channel %d - %d rssi "NL, MIN_ISM_BAND, MAX_ISM_BAND);
    rssiScan();
    radio_stat_print_rssi(&rstat, MIN_ISM_BAND, MAX_ISM_BAND);
#endif
}
void timingAction(char * para){
    time_print(stxhdl, "Serial Timing", false, false);
#ifdef HAL_PCD_MODULE_ENABLED
    time_print(utxhdl, "USB TX Timing", false, false);
#endif
    printf("Cycle timer"NL);
    printf("RX    %d"NL, cycle_rx_ss(&cycle));
    printf("TX    %d"NL, cycle_tx_ss(&cycle));
    time_print(rtxhdl, "TX Radio Timing", false, false);
    time_print(rrxhdl, "RX Radio Timing", false, false);
    time_print(timehdl, "Timing", false, true);
}

void resetAction(char * para){
    rb_system_reset();
}

void delAction(char * para){
    persistent_delete_reboot();
}

/**
 * Print the EEPROM configuration on demand -- exactly the output of the boot
 * banner, including the "my_slot      =    0x%1x" cBuf.
 *
 * Ohne dieses Kommando nennt ein Board seinen Slot nur ein einziges Mal, im
 * Boot (persistent_print() in main.c). Ein Werkzeug, das sich an ein bereits
 * laufendes Board haengt, kann ihn dann nicht mehr erfahren -- python/viewer.py
 * lernt den Slot genau aus dieser Zeile (RE_MY_SLOT in parse_logs.py) und
 * musste dafuer bisher das Board zuruecksetzen. Kein Reset, keine Seiteneffekte.
 */
void pprintAction(char * para){
    (void)para;
    persistent_print();
}

void rb_system_toggle(char * para){
	rb_system.radio_state = !rb_system.radio_state;
}

void rb_system_info(char * para){
    (void)para;
    uint8_t       uniq_id[UNIQ_ID_LEN];
    git_submodule_t submodule;

    printf("%s"NL, cBuf );
    if (strlen(git_hash)) {
        printf("Git hash                = \"%s\"" NL, git_hash);
    }
    if (strlen(git_tag)) {
        printf("Git tag                 = \"%s\"" NL, git_tag);
    }
    if (strlen(git_tag_date)) {
        printf("Git tag date            = \"%s\"" NL, git_tag_date);
    }
    if (strlen(git_commit_date)) {
        printf("Git tag commit date     = \"%s\"" NL, git_commit_date);
    }
    if (strlen(repo_state)) {
        printf("Git state               = \"%s\"" NL, repo_state);
    }
    size_t remaining = strlen(git_submodules);
    if (remaining) {
        const char *p = git_submodules;
        size_t namelen=0;
        size_t hashlen=0;
        while (rb_git_sm_next(&p, &remaining, &submodule)) {
            namelen= MAX(namelen, submodule.name_len);
            hashlen= MAX(hashlen, submodule.hash_len);
        }
        remaining = strlen(git_submodules);
        const char *p1 = git_submodules;
        while (rb_git_sm_next(&p1, &remaining, &submodule)) {
            printf("%-*.*s  = \"%.*s\"" NL,
                   (int)namelen,
                   (int)submodule.name_len,
                   submodule.name,
                   (int)submodule.hash_len,
                   submodule.hash);
        //printf("%17s %s"NL, submodule.name, submodule.hash);
        }
    }
    printf("MCU Series              = %s" NL, MCU);
    printf("Binary type             = %s"NL, (rb_system.binary_t == normal?"Normal":"Dfu"));
    board_get_unique_id(uniq_id, UNIQ_ID_LEN);
    printf("UNIQ ID[0]              = 0x%04x" NL, *(uint16_t*)&uniq_id[0]);
    printf("UNIQ ID[1]              = 0x%04x" NL, *(uint16_t*)&uniq_id[2]);
    printf("UNIQ ID[2]              = 0x%04x" NL, *(uint16_t*)&uniq_id[4]);
    printf("UNIQ ID[3]              = 0x%04x" NL, *(uint16_t*)&uniq_id[6]);
    printf("UNIQ ID[4]              = 0x%04x" NL, *(uint16_t*)&uniq_id[8]);
    printf("UNIQ ID[5]              = 0x%04x" NL, *(uint16_t*)&uniq_id[10]);
    printf("sizeof(AppliFrame_t)    = %d" NL, APPLIFRAME_SIZE_ON_AIR);
    printf("sizeof(payload_t)       = %d" NL, sizeof(payload_t));
    printf("sizeof(state_t)         = %d" NL, sizeof(state_t));
    printf("HAL_VERSION             = %04lx" NL, HAL_GetHalVersion());
    printf("USB iSerial             = \"%s\"" NL, rb_system.usbSerial);
}

void stateAction(char * para){
    cycle_print(&cycle, NULL);
    radio_stat_print(&rstat);
    printf("ser_overflow = %lu"NL, serial_overfow());
    printf("usb_drop_cnt = %lu"NL, serial_usb_drop());
}

#ifdef HAL_PCD_MODULE_ENABLED
#if USE_TINY_USB==1
void mscAction(char * para){
    printf("QSPI status reg      = 0x%02x" NL, qspi_get_status());
#if TINY_USB_MSC==1
    msc_print_info();
#else
    printf("MSC is disabled (TINY_USB_MSC 0)" NL);
#endif
}
#endif
#endif

#ifdef HAL_OSPI_MODULE_ENABLED
#include "stm32l4xx_hal_flash.h"
#include "flash_layout.h"
 /**
 * Request DFU mode and reset. We PROGRAM (not erase) the still-erased meta-page
 * flag doubleword to 0; the bootloader checks it and stays in DFU after the
 * reset. Programming (not erasing) is safe while executing from flash, and the
 * flag lives in the boot region, so this works regardless of the app size.
 * Never returns.
 */
void dfuAction(char * para){
    (void)para;
    if ( rb_system.binary_t == normal){
        printf("Cannot invalidate normal binary"NL);
        return;
    }
    /* One doubleword covers APP_INVALID_ADDR and APP_INVALID_ADDR+4: the L4
       flash programs 64 bits at a time, and HAL_FLASH_Program() issues the two
       32-bit stores the reference manual prescribes.
       Programming a doubleword that is not erased raises PGSERR and the write is
       dropped, so only write while the flag still reads erased -- a fresh DFU
       download erases the whole meta page and re-arms it.
       Interrupts stay enabled on purpose: FLASH_WaitForLastOperation() times out
       against HAL_GetTick(), which needs SysTick running. */
    if (*(volatile uint32_t *)(APP_INVALID_ADDR) == 0xFFFFFFFFUL) {
        printf("Entering dfu mode"NL);
        HAL_Delay(50); /* let the CDC/UART buffer drain before the reset */

        __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR); /* set on virgin samples */
        HAL_FLASH_Unlock();
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, APP_INVALID_ADDR, 0ULL) != HAL_OK) {
            HAL_FLASH_Lock();
            /* Resetting now would land back in the app anyway (the bootloader
               would not see the flag), so report and stay put instead. */
            printf("dfu: flash program failed (0x%08lx)"NL, HAL_FLASH_GetError());
            return;
        }
        HAL_FLASH_Lock();
    } else {
        printf("dfu flag already set"NL);
        HAL_Delay(50);
    }

    /* System reset -> bootloader sees the flag -> stays in DFU. Never returns. */
    NVIC_SystemReset();
    for (;;) {
    }
}
#endif

typedef struct cmd2action_s {
    const char  *cmd;
    void  (*action)(char *);
    const char  doc[DOC_LEN];
}cmd2action_t;

typedef struct cmd2aaction_s {
    uint8_t cnt;
    uint8_t max_len;
    cmd2action_t *action;
 } cmd2aaction_t;

static cmd2action_t actionsOnInput[] = {
        {.cmd = "h",      .action = &helpAction,     .doc = "h     : Print all supported commands"},
        {.cmd = "help",   .action = &helpAction,     .doc = "help  : Print all supported commands"},
        {.cmd = "toggle", .action = &toggleAction,   .doc = "toggle: Toggle sending keep alive packages"},
#if RADIO==0
        {.cmd = "rssi",   .action = &rssiAction,     .doc = "rssi  : Measure rssi of a cannel 1-16" },
#endif
        {.cmd = "s",      .action = &stateAction,    .doc = "s     : Show statistics of communication"},
        {.cmd = "r",      .action = &resetAction,    .doc = "r     : Reset board"},
        {.cmd = "reset",  .action = &resetAction,    .doc = "reset : Reset board"},
        {.cmd = "t",      .action = &timingAction,   .doc = "t     : Timing for tx USB/UART" },
        {.cmd = "p",      .action = &pprintAction,   .doc = "p     : Print EEPROM config (incl. my_slot)"},
#if RADIO==0
        {.cmd = "rtog",   .action = &rb_system_toggle,.doc ="off   : Toggle radio tx/rx"},
#endif
        {.cmd = "sys",    .action = &rb_system_info, .doc = "sys   : Print system state "},
        {.cmd = "timing", .action = &timingAction,   .doc = "timing: Timing for tx USB/UART" },
#ifdef HAL_OSPI_MODULE_ENABLED
        {.cmd = "dfu",    .action = &dfuAction,      .doc = "dfu   : Put device in dfu update modus" },
#endif
        {.cmd = "del",    .action = &delAction,      .doc = "del   : Delete and reboot" },
#ifdef HAL_PCD_MODULE_ENABLED
#if USE_TINY_USB==1
        {.cmd = "msc",    .action = &mscAction,      .doc = "msc   : Show mass storage and QSPI flash state" },
#endif
#endif
};

cmd2aaction_t cmda2action = {
    .cnt = ELCNT(actionsOnInput),
    .max_len =0,
    .action = (cmd2action_t*)&actionsOnInput
};

int8_t rb_find_command(char * command){
    int8_t res = -1;
    for (res = 0;res<cmda2action.cnt;res++){
        if (strcmp(command, actionsOnInput[res].cmd) == 0){
            return res;
        }
    }
    return -1;
}

void helpAction(char * para){
    uint8_t idx;
    printf("para is %s"NL, para);
    for (idx = 0;idx<cmda2action.cnt;idx++){
        printf("%s"NL, actionsOnInput[idx].doc);
    }
}

void rssiScan(){
#if RADIO==0
        printf("No radio"NL);
#else
    for (uint8_t ch=MIN_ISM_BAND;ch<=MAX_ISM_BAND;ch++){
        S2LPRadioSetChannel(ch);
        HAL_Delay(CYCLE_MS);
        radio_stat_set_rssi(&rstat, ch, S2LPRadioGetRssidBmRun());
    }
#endif
    return;
}

dev_handle_t rb_system_init(state_t *system_state) {
    extern void *g_pfnVectors;
    dev_handle_t shdl;
    uint32_t image_base    = (uint32_t)&g_pfnVectors;
    rb_system.user_pin     = &user_pin;
    rb_system.xBee         = false;
    rb_system.system_state = system_state;
    rb_system.rxReady      = false;
    rb_system.rxSize       = 0;
    rb_system.txDone       = false;
    rb_system.keep_alive   = true;
    rb_system.radio_state  = true;
    rb_system.doSend       = true;
    rb_system.binary_t     = (image_base==0x08000000?normal:dfu) ;
    /* Kein pprintAction() hier: main.c gibt die EEPROM-Konfiguration im Boot ohnehin
       aus (persistent_print()). Zweimal "my_slot = x" im Log liest der Viewer
       als zweiten Boot und wirft die Historie dieser Quelle weg (_RESET_ in
       parse_logs.py). Auf Verlangen gibt es sie jederzeit mit "p" / "cfg". */
    // Muss vor tusb_init() stehen: der Host liest iSerial waehrend der Enumeration.
    uniq_idstr(rb_system.usbSerial, sizeof(rb_system.usbSerial));
    rssiScan();
    cmda2action.max_len = 0;
    for (uint8_t i = 0; i < cmda2action.cnt; i++) {
        uint8_t strLen =strlen(actionsOnInput[i].cmd);
        cmda2action.max_len = MAX(cmda2action.max_len, strLen);
    }
    shdl = stateled_init(system_state, &ledline, BLINKING_CNT * MY_SLOT_CNT, BLINKING_IT_CNT);
    assert((shdl == STATELED_EXTERN_0) ||(shdl == STATELED_EXTERN_1)) ;
    stateled_set_mask(shdl, 0xf);
#if OPTION_SHOW_TIMING == 1
    stateled_toggle_polarity(shdl);
#endif
    GpioPortInit(rb_system.user_pin);
    stateled_walking(shdl);
    printf("Maximal command length is %d" NL, cmda2action.max_len);
    printf("Keep alive is %d" NL, CYCLE_MASTER_KEEP_ALIVE_CYCLE_CNT);
    return shdl;
}

void rb_set_up_system(void){

}

bool rb_check_actual_slot_config(){
    return true;
}

char * rb_strip_cmd(char *cmd){
    uint8_t cmdlen=strlen(cmd);
    for (int8_t i=cmdlen;i>=0;i--){
        if ((cmd[i]=='\r') ||(cmd[i]=='\n')) {
            cmd[i]=0;
        }
    }
    return cmd;
}

em_msg rb_action(char *command) {
    // clang-format off
    em_msg res = EM_OK;
    uint8_t para_idx=0;
    static char cmd[DOC_LEN];
    static char para[DOC_LEN];
    if (!command) return EM_OK;
    //command = rb_strip_cmd(command);
    uint8_t cmdlen=strlen(command);
    while (para_idx < (cmdlen) && command[para_idx] != ' ') para_idx++;
    if (para_idx >= DOC_LEN) return EM_ERR;
    // cmd/para sind static: ohne Terminierung blieben Reste des vorigen Kommandos
    // stehen (nach "msc" wurde aus "t" sonst "tsc").
    memset(cmd, 0, sizeof(cmd));
    memset(para, 0, sizeof(para));
    memcpy(cmd, command, para_idx);
    uint8_t     cmd_len  = strlen(cmd);
    if (para_idx>cmdlen) return EM_ERR;
    if (cmd_len > cmda2action.max_len) return EM_ERR;
    memcpy(para, &command[para_idx+1], MIN(cmdlen-para_idx, DOC_LEN-1));
    // clang-format on
    int8_t idx = rb_find_command(cmd);
    if (idx >= 0) {
        actionsOnInput[idx].action(para);
        return res;
    } else {
        return EM_ERR;
    }

    return EM_OK;
}

em_msg rb_user_led_on(user_pin_e nr){
    em_msg res = EM_ERR;
    if ((nr<0) || (nr>=rb_system.user_pin->cnt)) return res;
    res =GpioPinWrite((gpio_pin_t *)&rb_system.user_pin->pin[nr], 1);
    return res;
}

em_msg rb_user_led_off(user_pin_e nr){
    em_msg res = EM_ERR;
    if ((nr<0) || (nr>=rb_system.user_pin->cnt)) return res;
    res = GpioPinWrite((gpio_pin_t *)&rb_system.user_pin->pin[nr], 0);
    return res;
}

em_msg rb_user_led_toggle(user_pin_e nr){
    em_msg res = EM_ERR;
    if ((nr<0) || (nr>=rb_system.user_pin->cnt)) return res;
    res =GpioPinToggle((gpio_pin_t *)&rb_system.user_pin->pin[nr]);
    return res;
 }

void rb_system_reset() {
    printf("System reboot" NL);
    // Die DMA-Warteschlange kann mehrere hundert ms Ausgabe enthalten
    // (90 Zeilen a ~4 ms bei 115200 Baud): erst leeren, sonst fehlen die
    // letzten Zeilen vor dem Reset im Log.
    serial_tx_flush(1000);
    NVIC_SystemReset();
}
