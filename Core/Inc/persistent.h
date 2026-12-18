/*
 * persistent.h
 *
 *  Created on: Apr 3, 2025
 *      Author: TBA
 */

#ifndef INC_PERSISTENT_H_
#define INC_PERSISTENT_H_
#include "main.h"

#define RADIO_MAGIC 0x42
#define START_READ_ADDR 0
#define PERSISTENT_SIZE 32

/* persistent_t.freqBand: bands the S2-LP can tune (S2LP_Radio.c) */
#define FREQ_BAND_433     2
#define FREQ_BAND_868     3
#define FREQ_BAND_MIN     2
#define FREQ_BAND_MAX     5
#define FREQ_BAND_DEFAULT FREQ_BAND_868

/* EEPROM image, exactly PERSISTENT_SIZE bytes (one m95640 page).  The byte
   positions are fixed by the boards already in the field - padding is
   spelled out instead of left to the compiler, and the asserts below stop
   the build if a field moves.  Up to Oct 2026 the struct was 36 bytes: the
   compiler aligned offset to byte 24, which pushed setTxo to byte 34,
   outside the 32 bytes written - it was never stored. */
typedef struct persistent_s {
  uint8_t magic;     // byte 0
  uint8_t freqRange; // must be 2 for rb or 4 for prototype 
                          //    0 :24000000
                          //    1 :25000000
                          //    2 :26000000
                          //    3 :48000000
                          //    4 :50000000
                          //    5 :52000000
                        // 0xFF :custom, XTAL frequency in offset
  int8_t freqBand;      // byte 2: index into S2LP_GetFrequencyBand()
                        // 0   169000000  (not an S2-LP band)
                        // 1   315000000  (not an S2-LP band)
                        // 2   433000000
                        // 3   868000000
                        // 4   915000000
                        // 5   450000000
  int8_t bandSet;       // Byte 4
  int8_t RangExtender;  // Byte 5, Set to 2
                        // RANGE_EXT_NONE = 0,
                        // RANGE_EXT_SKY_66100_11 = 1,
                        // RANGE_EXT_SKYWORKS_SE2435L = 2,
                        // RANGE_EXT_SKYWORKS_SKY66420 = 3,
                       // RANGE_EXT_SKYWORKS_868 = 4
  int8_t my_channel;    // byte 5
  int8_t my_slot;       // byte 6
  uint8_t dummy[14];    // bytes 7..20
  bool fOffsetOk;       // byte 21
  uint8_t pad[2];       // bytes 22..23 (alignment of offset)
  uint32_t offset;      // bytes 24..27: frequency offset [Hz] (int32)
  uint8_t dummy1[3];    // bytes 28..30
  uint8_t setTxo;       // byte 31
} persistent_t;

_Static_assert(sizeof(persistent_t) == PERSISTENT_SIZE,
               "persistent_t must fill exactly one EEPROM page");
_Static_assert(offsetof(persistent_t, my_slot) == 6, "EEPROM layout changed");
_Static_assert(offsetof(persistent_t, fOffsetOk) == 21, "EEPROM layout changed");
_Static_assert(offsetof(persistent_t, offset) == 24, "EEPROM layout changed");
_Static_assert(offsetof(persistent_t, setTxo) == 31, "EEPROM layout changed");

typedef struct persu_s {
  union {
    persistent_t data;
    uint8_t raw[PERSISTENT_SIZE];
  };
  bool isDirty;
  bool init;

} persu_t;
extern persu_t radio;
bool persistent_open();
bool persistent_isOk();
void persistent_fix_defaults(void);
persistent_t *persistent_get_data();
void persistent_print();
void persistent_setDirty();
void persistent_delete(bool clearMagic);
void persistent_delete_reboot(void);
void persistent_close(bool doReboot);
void persistent_init();

#endif /* INC_PERSISTENT_H_ */
