/*
 * persistence.c
 *
 *  Created on: Jul 27, 2025
 *      Author: badi
 */
#include "persistent.h"
#include "main.h"
#include "rb_system.h"
#ifdef HAL_QSPI_MODULE_ENABLED
#include "m95p16.h"
#include "qspi.h"
#else
#include "m95640.h"
#endif

persu_t radio_config;

persistent_t def = {
    .magic        = 0x42, // byte 0
    .freqRange    = 2,    // 26MHz Quartz
    .freqBand     = FREQ_BAND_DEFAULT,
    .bandSet      = 1,
    .RangExtender = 0,
    .my_channel   = 0xF,
    .my_slot      = 1,
    .fOffsetOk    = false, // 7+14 = 21
    .offset       = 0,
    .dummy1       = { 0, 0, 0 },
    .setTxo       = false,
};

bool persistent_open() {
#ifdef HAL_QSPI_MODULE_ENABLED
    qspi_read((uint8_t *)&radio_config.raw[0], START_READ_ADDR, PERSISTENT_SIZE);
#else
    m95640_ReadPage(m95640_INSTANCE, START_READ_ADDR, m95640_PAGE_SIZE, (uint8_t *)&radio_config.data);
#endif
    radio_config.init = true;
    // radio_config.data = def;
    printf("&radio_config.data p= %p" NL, &radio_config.data);
    persistent_fix_defaults();
    return persistent_isOk();
}

/* The boot prompts only ask for slot, channel, band and offset.  Everything
   else keeps what the EEPROM holds - 0xFF after persistent_delete().  An
   RangExtender of -1 makes app_x-cube-subg2.c assume an external PA and
   write the raw PA register instead of POWER_DBM, so invalid values are set
   to their defaults here and marked dirty: the next persistent_close()
   stores them. */
void persistent_fix_defaults(void) {
    if (radio_config.data.magic != RADIO_MAGIC) {
        return;
    }
    bool fixed = false;
    // RANGE_EXT_NONE (0) .. RANGE_EXT_SKYWORKS_868 (4), s2lp_management.h
    if ((radio_config.data.RangExtender < 0) || (radio_config.data.RangExtender > 4)) {
        radio_config.data.RangExtender = 0;
        fixed = true;
    }
    if (radio_config.data.setTxo > 1) {
        radio_config.data.setTxo = 0;
        fixed = true;
    }
    // Older firmware stored freqBand 2 (433 MHz) but ran on 868 MHz:
    // keep these boards where they are.
    if (radio_config.data.bandSet != 1) {
        radio_config.data.freqBand = FREQ_BAND_DEFAULT;
        radio_config.data.bandSet  = 1;
        fixed = true;
    }
    if ((radio_config.data.freqBand < FREQ_BAND_MIN) || (radio_config.data.freqBand > FREQ_BAND_MAX)) {
        radio_config.data.freqBand = FREQ_BAND_DEFAULT;
        fixed = true;
    }
    if (fixed) {
        printf("Persistent: RangExtender/setTxo/freqBand set to default" NL);
        radio_config.isDirty = true;
    }
}

bool persistent_isOk() {
    if (!radio_config.init) {
        persistent_open();
    }
    bool state=true;
    state &= radio_config.data.magic      == RADIO_MAGIC;
    state &= radio_config.data.my_slot    != -1;
    state &= radio_config.data.my_channel != -1;
    return state;
}

persistent_t *persistent_get_data() {
    if (!radio_config.init) {
        persistent_open();
    }
    return &radio_config.data;
};

void persistent_print() {
    if (!radio_config.init) {
        persistent_open();
    }
    printf("EEPROM Content" NL);
    printf("magic        = 0x%02x" NL, radio_config.data.magic);
    printf("freqRange    =    %d" NL, radio_config.data.freqRange);
    printf("freqBand     =    %d" NL, radio_config.data.freqBand);
    printf("RangExtender =    %d" NL, radio_config.data.RangExtender);
    printf("my_channel   =    %d" NL, radio_config.data.my_channel);
    printf("my_slot      =    0x%1x" NL, radio_config.data.my_slot);
    printf("offset       =    %ld Hz" NL, radio_config.data.offset);
    printf("dirty        =    %d" NL, radio_config.isDirty);
    printf("sizeof(persistent_t) = %d; sizeof(persu_t) = %d" NL, sizeof(persistent_t), sizeof(persu_t));
};

void persistent_init() {
    if (!radio_config.init) {
        persistent_open();
    }
    memset(radio_config.raw, -1, sizeof(persistent_t));
}


void persistent_delete_reboot(void) {
    printf("Delete EEPROM" NL);
    persistent_delete(true);
    persistent_setDirty();
    persistent_close(true);
}

void persistent_delete(bool clearMagic) {
    if (!radio_config.init) {
        persistent_open();
    }
    printf("Set persistent to default. " NL);
    uint8_t slot;
    uint8_t channel;
    uint32_t offset;
    float   frange;
    float   setTxo;
    bool    fOffsetOk;
    if (clearMagic) {
        radio_config.data.magic = 0;
    }
    if (radio_config.data.magic == RADIO_MAGIC) {
        slot      = radio_config.data.my_slot;
        channel   = radio_config.data.my_channel;
        offset    = radio_config.data.offset;
        frange    = radio_config.data.freqRange;
        setTxo    = radio_config.data.setTxo;
        fOffsetOk = radio_config.data.fOffsetOk;
    }
    memset((uint8_t *)&radio_config.raw[0], -1, PERSISTENT_SIZE);
    if (radio_config.data.magic == RADIO_MAGIC) {
        radio_config.data.my_slot    = slot;
        radio_config.data.my_channel = channel;
        radio_config.data.fOffsetOk  = fOffsetOk;
        radio_config.data.offset     = offset;
        radio_config.data.freqRange  = frange;
        radio_config.data.setTxo     = setTxo;
    }
}

void persistent_setDirty() {
    if (!radio_config.init) {
        persistent_open();
    }
    radio_config.isDirty = true;
}

void persistent_close(bool doReboot) {
    if (radio_config.isDirty) {
        radio_config.data.magic = RADIO_MAGIC;
#ifdef HAL_QSPI_MODULE_ENABLED
        qspi_erase_page(0);
        qspi_write((uint8_t *)&radio_config.raw[0], START_READ_ADDR, PERSISTENT_SIZE);
#else
        m95640_WritePage(m95640_INSTANCE, START_READ_ADDR, m95640_PAGE_SIZE, radio_config.raw);
        m95640_IsReady(m95640_INSTANCE);
#endif
    }
    if ((doReboot) && (radio_config.isDirty)) {
        rb_system_reset();
    }
}
