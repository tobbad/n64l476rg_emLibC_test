/*
 * AppliFrame.c
 *
 *  Created on: Sep 11, 2024
 *      Author: TBA
 */

#define DUMMY 0xFF
#include "AppliFrame.h"
#include "common.h"
#ifndef UNIT_TEST   /* host/Cython build: no HAL, no firmware globals */
#include "main.h"
#endif
#include "payload.h"
#include "options.h"

#ifdef UNIT_TEST
    #define LED_TOGGLE    0xFF
    #define ACK_OK        0x01
#else
#if RADIO==0
    #include "p2p_demo_settings.h"
#endif
#endif

static idx2str_t cmd[] = {
    {.str = "RESET     ", .idx = CMD_RESET},      /*!< Inital state */
    {.str = "KEEP_ALIVE", .idx = CMD_KEEP_ALIVE},      /*!< Inital state */
    {.str = "LED_TOGGLE", .idx = CMD_LED_TOGGLE},  /*!< Toggle led */
    { .str ="CMD_ACK_OK", .idx = CMD_ACK_OK },   /*!< ACK of package */
    { .str ="NWK_CMD   ", .idx = CMD_NWK_CMD },   /*!< NACK of package */

};

idxa2str_t cmda2str={
    .cnt = ELCNT(cmd),
    .entry= (idx2str_t*)&cmd
};

static idx2str_t cmdtype2str[] = {
    { .str = "RESET     ", .idx = CMDT_RESET },     /*!< Inital state */
    { .str = "APPLI_CMD ", .idx = CMDT_APPLI_CMD }, /*!< Application frame */
};
idxa2str_t cmdt2str={
    .cnt = ELCNT(cmdtype2str),
    .entry= (idx2str_t*)&cmdtype2str
};

AppliFrame_t rxFrame;
payload_t *rxPayload = &rxFrame.payload;
state_t *rxState = &rxFrame.payload.state;

AppliFrame_t txFrame;
payload_t *txPayload = &txFrame.payload;
state_t *txState = &txFrame.payload.state;

AppliFrame_t keepAlivePackage;

void AppliFrame_Init(AppliFrame_t *frame, int8_t slot) {
    memset(frame, -1, sizeof(AppliFrame_t));
    frame->Cmd     = CMDT_RESET;
    frame->CmdLen  = 0;
    frame->Cmdtag  = 0;
    frame->CmdType = CMDT_RESET;
    frame->DataLen = sizeof(payload_t);
    AppliFrame_SetSlot(frame,  slot);
    frame->conf = 0xFFFF;
    payload_init(&frame->payload, slot);
}

void AppliFrame_Reset(AppliFrame_t *frame) {
#if SYNCHRONIZE_DOING ==1
    printf("Reset payload AppliFrame @ addr %p" NL, frame);
#endif
    memset(frame, 0, sizeof(AppliFrame_t));
}
void AppliFrame_SetDirty(AppliFrame_t *frame) {
    if (!frame) return;
    payload_set_dirty(&frame->payload);
}

void AppliFrame_Undirty(AppliFrame_t *frame) {
    if (!frame) return;
    if (frame->payload.state.dirty){
        payload_set_undirty(&frame->payload);
    }
}

int8_t AppliFrame_GetSlot(AppliFrame_t *frame){
    if (!frame) return -1;
    return frame->slot;
}

void AppliFrame_SetSlot(AppliFrame_t *frame, int8_t slot){
    if (!frame) return;
    if (slot == 0){
        printf("set rxRxSlot to 0"NL);
        assert(slot!=0);
    }
    frame->slot = slot;
}


em_msg   AppliFrame_SetState(AppliFrame_t *frame, state_t *state){
    em_msg res = EM_ERR;
    // clang-format off
    EM_RETURN_IF_NULL(state, res);
    if (!frame) return res;
    // clang-format on
    return state_copy(state, &frame->payload.state);
};

bool AppliFrame_CheckSlot(AppliFrame_t *frame){
    if (!frame) return false;
    if (frame->slot != frame->payload.slot){
        return false;
    }
    if ((frame->slot<0) ||(frame->slot>=CYCLE_SLOT_CNT)){
        return false;
    }
    return true;
}

bool AppliFrame_IsDirty(AppliFrame_t *frame) {
    if (!frame) return false;
    if (frame->DataLen < sizeof(payload_t )) return false;
    return payload_get_dirty(&frame->payload);
}

bool AppliFrame_IsMasterFrame(AppliFrame_t *frame) {
    if (!frame) return false;
    if (frame->DataLen < sizeof(payload_t )) return false;
    int8_t plSlot = payload_get_slot(&frame->payload);
    return frame->slot == plSlot;
}

bool AppliFrame_IsAck(AppliFrame_t *frame){
    if (!frame) return false;
    return frame->Cmd ==CMD_ACK_OK;
}

bool AppliFrame_IsKa(AppliFrame_t *frame){
    if (!frame) return false;
    return frame->Cmd ==CMD_KEEP_ALIVE;
}


bool   AppliFrame_Diff(AppliFrame_t *frame, state_t * system, state_t * diff){
    // clang-format off
    if (!frame) return false;
    // clang-format on
    return state_diff(system, &frame->payload.state, diff);
}

#ifndef UNIT_TEST
/* Firmware RX path: needs rb_system, radio statistics and timing handles —
   not part of the host/Cython build (python/setup.py). */
int8_t AppliFrame_HandleRx(cycle_t *cycle, AppliFrame_t *rxFrame) {
    if (!cycle){
        return EM_ERR;
    }
    if (!rxFrame){
        return EM_ERR;
    }
    int8_t rxSlot = AppliFrame_GetSlot(rxFrame);
    int8_t diff   = cycle_difference(cycle, rxSlot);
    bool   isAck  = AppliFrame_IsAck(rxFrame);
    bool   isKa   = AppliFrame_IsKa(rxFrame);
    int8_t _rxSlot = rxSlot;
    em_msg res    = cycle_check_slot(rxSlot);
    if (res < 0) {
        snprintf(cBuf, TX_BUFFER_SIZE, "rxSlot invalid : 0x%x", rxSlot);
        cycle_set_state(cycle, SYNCHRONIZE_ERROR);
        cycle_reset_role(cycle);
        return _rxSlot;
    }
    if (rxSlot == cycle_get_master(cycle)){
#if RADIO==0
        radio_stat_inc_master(&rstat);
#endif
    }
    switch (cycle_get_state(cycle)){
        case SYNCHRONIZE_READY: {
            cycle_sscnt_stop(cycle, RADIO_RX);
            if (rxSlot == cycle_get_slot(cycle)) {
                 cycle_set_state(cycle ,SYNCHRONIZE_ERROR);
                 cycle_reset_role(cycle);
                 printf("rxSlot 0x%x is mine 0x%x      %s" NL, rxSlot, cycle_get_slot(cycle), cycle_string(cycle));
            } else {
                if (AppliFrame_IsMasterFrame(rxFrame)){
                    cycle_set_role(cycle, SLAVE);
                    if (cycle_set_slot(cycle, rxSlot,  isKa) == EM_OK){
#if RADIO==0
                        radio_stat_inc_recv(&rstat, rxSlot);
#endif
                        snprintf(cBuf, TX_BUFFER_SIZE, "Master is 0x%x, d=%3d", rxSlot, diff);
                        cycle_text_print(cycle, cBuf);
                        cycle_set_state(cycle, SYNCHRONIZE_LOCKED);
                    }
                }
            }
        }
        break;
        case SYNCHRONIZE_LOCKED: {
            cycle_sscnt_stop(cycle, RADIO_RX);
#if RADIO==0
            time_stop(rrxhdl, NULL);
#endif
            if ((rxSlot == cycle_get_slot(cycle)) && (!isAck)) {
                cycle_set_state(cycle ,SYNCHRONIZE_ERROR);
                cycle_reset_role(cycle);
                printf("rxSlot 0x%x is mine %d %s d = %3d " NL, rxSlot, cycle_get_slot(cycle), cycle_string(cycle), diff);
                // Someone send in my slot
            } else if (!(diff < cycle_postrx(cycle))){
                if (AppliFrame_IsMasterFrame(rxFrame)){
                    radio_stat_inc_recv(&rstat, rxSlot);
                    snprintf(cBuf, TX_BUFFER_SIZE, "LOCKED: rxSlot = 0x%x", rxSlot);;
                    printf("%s d=%3d   (%s)" NL, cBuf, diff, AppliFrame_CmdStr(rxFrame));
                }
            } else if ((diff > RECEIVED_THRESHOLD)) {
#if RADIO==0
                radio_stat_inc_recvd(&rstat, rxSlot);
#endif
                if (AppliFrame_IsMasterFrame(rxFrame)){
                    snprintf(cBuf, TX_BUFFER_SIZE, "Large delay rxSl  %x", rxSlot);;
                    printf("%s d=%3d   (%s)" NL, cBuf, diff, AppliFrame_CmdStr(rxFrame));
                }
            }
            // Keep the free-running slave timer on the master's phase (see
            // cycle_set_slot): every data and keep-alive frame of the master
            // counts. ACKs are much shorter, so SS_RX_SS does not fit them.
            if ((rxSlot == cycle_get_master(cycle)) && (!isAck)) {
                // The watchdog may have dropped the role while the master was quiet.
                radio_stat_inc_recv(&rstat, rxSlot);
                cycle_set_role(cycle, SLAVE);
                if ((cycle_set_slot(cycle, rxSlot, isKa) == EM_OK) && (diff != 0)) {
                    snprintf(cBuf, TX_BUFFER_SIZE, "KA MA 0x%x d=%3d", rxSlot, diff);
                    cycle_text_print(cycle, cBuf);
                    //printf("%s d = %3d" NL, cycle_string(cycle), diff);
                }
            }
        }

        break;
        default:
#if OPTION_VERBOSE == 1
            printf("Not covered state %s" NL, idxa2str(&synca2str, cycle_get_state(cycle))); // do nothing
#endif
    }
    //printf("Handle %x"NL, rxSlot);
    return rxSlot;
}
#endif /* UNIT_TEST */

uint8_t AppliFrame_StateSize(const AppliFrame_t *frame) {
    uint8_t toSend = sizeof(AppliFrame_t) - sizeof(payload_t) + frame->DataLen;
    return toSend;
}

void AppliFrame_Copy(const AppliFrame_t *from, AppliFrame_t *to) {
    memcpy(to, from, sizeof(AppliFrame_t));
}

uint32_t AppliFrame_CopyF2B(const AppliFrame_t *frame, uint8_t *buffer) {
    uint8_t cnt = AppliFrame_StateSize(frame);
    memcpy(buffer, (uint8_t *)frame, cnt);
    return cnt;
}

uint32_t AppliFrame_CopyB2F(const uint8_t *buffer, AppliFrame_t *frame) {
    uint8_t cnt = AppliFrame_StateSize((AppliFrame_t *)buffer);
    memcpy((uint8_t *)frame, buffer, cnt);
    frame->DataLen = sizeof(payload_t);
    return cnt;
}

uint32_t AppliFrame_CopyF2Pl(const AppliFrame_t *frame, payload_t *payload) {
    uint8_t  cnt  = sizeof(payload_t);
    uint8_t *from = (uint8_t *)&frame->payload;
    uint8_t *to   = (uint8_t *)payload;
    // printf("Copy %d bytes from from @%p to %p"NL, cnt, from, to);
    memcpy(to, from, cnt);
    return cnt;
}

uint32_t AppliFrame_CopyPl2F(const payload_t *payload, AppliFrame_t *frame) {
    memcpy((uint8_t *)&frame->payload, (uint8_t *)payload, sizeof(payload_t));
    return sizeof(payload_t);
}

char* AppliFrame_CmdStr(const AppliFrame_t *frame){
    return idxa2str(&cmda2str ,frame->Cmd);
};

void AppliFrame_Print(const AppliFrame_t *msg, char *rxtx, bool printPayload, bool doLong) {
    if (rxtx != NULL) {
        cycle_text_print(&cycle, rxtx);
    }
    int16_t pktLen = AppliFrame_StateSize(msg);
    if (doLong){
        printf("PL=%d, tag=%d, CT=%s, CL=%d, Cmd=%s, DL=%d" NL, pktLen,
    			msg->Cmdtag, idxa2str(&cmdt2str, msg->CmdType),msg->CmdLen, idxa2str(&cmda2str ,msg->Cmd),
				msg->DataLen);
    }
    if (!doLong) {
        printf("AF slot = 0x%x;", msg->slot);
    } else {
        printf("AF slot    = 0x%x" NL, msg->slot);
        printf("conf       = 0x%2x " NL, msg->conf);
        uint16_t crc = common_crc16((uint8_t *)msg, pktLen);
        printf("Crc        = 0x%04x" NL, crc);
    }
    if (printPayload) {
        if (msg->DataLen == 0){
            printf("Only Header" NL);
            return;
        } if (msg->DataLen == sizeof(payload_t)) {
            payload_print(&msg->payload, "PAYLOAD", doLong, &cycle);
        } else {
            print_buffer((uint8_t*)&msg->payload, msg->DataLen, "Unknown payload");
        }
    }
}

void AppliFrame_Print_Header(const AppliFrame_t *msg, char *rxtx) {
    if (rxtx != NULL) {
        cycle_text_print(&cycle ,rxtx);
    }
    int16_t pktLen = AppliFrame_StateSize(msg);
    printf("Packet len = %d "NL, pktLen);
    printf("Cmdtag     = %d" NL, msg->Cmdtag);
    printf("CmdType    = %s" NL, idxa2str(&cmdt2str, msg->CmdType));
    printf("CmdLen     = %d" NL, msg->CmdLen);
    printf("Cmd        = %s (%d)" NL, idxa2str(&cmda2str ,msg->Cmd), msg->Cmd);
    printf("AF slot    = 0x%x"NL, msg->slot);
    printf("conf       = %02x"NL, msg->conf);
    printf("DataLen    = %d" NL, msg->DataLen);
}
