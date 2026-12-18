/*
 * radio.c
 *
 *  Created on: Jun 10, 2024
 *      Author: TBA
 */
#include "payload.h"
#include "state.h"
#include "options.h"

uint8_t payload_size = sizeof(payload_t);
static crc_history_t history; // .bss -> beim Start leer

void payload_init(payload_t * payload, uint8_t slot){
    if (!payload) return;
    memset(payload, -1, sizeof(payload_t));
    payload->slot   = slot;
    payload->hubCnt = 0;
    payload->conf   = PL_NO_ADD_ON_INFO;
    state_init(&payload->state);
    payload->init = true;
}

void payload_reset(payload_t *payload) {
    if (!payload->init) return;
    state_reset(&payload->state);
}

static uint16_t payload_crc(payload_t *payload){
    if (!payload->init) return EM_ERR;
    payload_t pl = *payload;
    // only hash state payload slot and state
    pl.hubCnt = 0;
    pl.state.id = 0;
    return common_crc16((const uint8_t *)&pl, sizeof(payload_t));
}

em_msg payload_register(payload_t *payload){
    if (!payload->init) return EM_ERR;
    uint16_t crc = payload_crc(payload);
    if (common_crc_registered(&history, crc)){
        return EM_OK;
    }
    return common_crc_register(&history, crc);
 };

void payload_set(payload_t *payload, uint8_t nr, key_state_e st) {
    if (!payload->init) return;
    state_set_key(&payload->state, nr, st);
}

void payload_set_slot(payload_t *payload, uint8_t slot) {
    if (!payload->init) return;
    payload->slot = slot;
}

int8_t payload_get_slot(payload_t *payload) {
    if (!payload->init) return -1;
    return payload->slot;
}

void payload_set_dirty(payload_t *payload) {
    if (!payload->init)
        return;
    state_set_dirty(&payload->state);
}

bool payload_get_dirty(const payload_t * payload){
    if (!payload->init)
         return false;
    return payload->state.dirty;
}

void payload_set_undirty(payload_t *payload) {
    if (!payload->init)  return;
    state_set_undirty(&payload->state);
}

em_msg payload_propagateKey(payload_t *payload, uint8_t nr) {
    if (!payload) return EM_ERR;
    return state_propagate_by_idx(&payload->state, nr);
}

void payload_print(const payload_t *payload, const char *title, bool doLong, cycle_t *cycle) {
    if ((title != NULL) && (doLong)) {
        printf("%s" NL, title);
    }
    if (!payload->init) {
        print_buffer((uint8_t *)payload, sizeof(payload_t), "not initialized");
        return;
    }
    printf("PL slot: 0x%x; hubCnt: %d; %s" NL, payload->slot, payload->hubCnt, payload_get_dirty(payload)?"Dirty":"Not dirty");
    if (doLong) {
        printf("payload_t  = %u (size)" NL, sizeof(payload_t));
        printf("init       = %d" NL, payload->init);
        printf("conf       = %02x" NL, payload->conf);
    }
    state_print(&payload->state, "state", doLong, cycle);
}

em_msg payload_check(payload_t *pl) {
    if (pl == NULL) return false;
    return state_check(&pl->state);
};

bool payload_merge(payload_t *in, payload_t *out) {
    if (!in || !out) return false;
    state_merge(&in->state, &out->state);
    return true;
};

void payload_copy(const payload_t *in, payload_t *out) {
    if ((!in->init) && (out->init)) return;
    out->slot = in->slot;
    state_copy( &in->state, &out->state);
}
