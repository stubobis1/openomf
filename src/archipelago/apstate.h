#pragma once
#include <stdint.h>
#include <stdbool.h>

// For AP_LOC_BUY_STAT_STRIDE / AP_LOC_TRAIN_STAT_STRIDE, which size the checked-level
// arrays below — the ceiling on upgrade levels is a location-ID-space concern, so it
// lives in apitems.h alongside the location ID formulas it must stay in sync with.
#include "apitems.h"

// HAR stat indices — must match AP world stat order
#define AP_STAT_ARM_POWER    0
#define AP_STAT_LEG_POWER    1
#define AP_STAT_ARM_SPEED    2
#define AP_STAT_LEG_SPEED    3
#define AP_STAT_ARMOR        4
#define AP_STAT_STUN_RESIST  5
#define AP_STAT_COUNT        6

// Pilot stat indices — must match AP world pilot stat order
#define AP_PILOT_POWER      0
#define AP_PILOT_AGILITY    1
#define AP_PILOT_ENDURANCE  2
#define AP_PILOT_STAT_COUNT 3

// Items from AP server — rebuilt from full replay on each connect; do not persist.
typedef struct {
    uint16_t har_unlocked;                     // bitmask: bit i = HAR i unlocked
    uint8_t  har_stats[11][AP_STAT_COUNT];     // [har_id][AP_STAT_*]
    uint8_t  pilot_stats[AP_PILOT_STAT_COUNT]; // [AP_PILOT_*]
    uint8_t  tournament_access_count;          // 0=NAO only; 1=+Katushai; 2=+WAR; 3=all
    uint8_t  har_color_unlocked;               // bitmask: bit0=primary, bit1=secondary, bit2=tertiary
} ap_items_t;

// Seed settings received from slot_data on connect.
typedef struct {
    int  goal_tournament; // 0-3 = specific tournament, 4 = all
    int  starting_har;    // 0-10 HAR index
    int  har_stat_max;    // max upgrade levels per HAR stat
    int  pilot_stat_max;  // max upgrade levels per pilot stat
    bool include_buy;
    int  buy_cost_factor;  // 10-1000; divide by 100 for float multiplier
    int  money_small_value; // base credits for Money - Small (default AP_MONEY_SMALL_VALUE)
    int  money_large_value; // base credits for Money - Large (default AP_MONEY_LARGE_VALUE)
    int  money_small_step;  // credits added to the award per Money - Small already received (default AP_MONEY_SMALL_STEP)
    int  money_large_step;  // credits added to the award per Money - Large already received (default AP_MONEY_LARGE_STEP)
    bool shop_hints;        // true = broadcast hint to AP server on shop focus; false = show in-game only
    int  difficulty;        // 0=aluminium 1=iron 2=steel 3=heavy; applied to pilot->difficulty on load
} ap_seed_settings_t;

// Save-persistent AP state (written to .APS sidecar file alongside the .CHR save).
typedef struct {
    uint32_t last_applied_item_index; // highest item.index where consumables were applied
    uint8_t  tournaments_won_mask;    // bitmask of which AP tournament indices (0-3) have been won
    int32_t  har_money[11];           // per-HAR money wallets
    uint32_t money_small_received;    // count of Money (Small) items applied so far
    uint32_t money_large_received;    // count of Money (Large) items applied so far
} ap_save_t;

// Money credited to every HAR wallet since the last sync, not yet reflected in the
// active pilot's runtime money. Added (not overwritten) on sync so an in-session
// spend — which only updates runtime money, not the wallet, until mechlab-save —
// isn't clobbered when a batch of received items (e.g. a buy/train check echo)
// triggers a sync.
typedef struct {
    int32_t pending_money;
} ap_stats_t;

// Per-stat buy/train checked-level flags — checked[level-1] set once that specific
// location has been checked. Decoded from the server's checked_locations (synced
// on connect, updated via RoomUpdate), not from received items: the item at one
// of our own locations may belong to another game/player, in which case we never
// receive it back.
//
// A per-level flag array, not a single counter, because a location can be checked
// out of order — another client on the same slot, or a server-side release —
// leaving a gap below the highest level seen. "How many levels are bought" for
// pricing/gating purposes is the count of *contiguously* checked levels starting
// at level 1 (see ap_checks_progress), so the shop still offers the actual gap
// before skipping ahead, while instantly recognizing a level already checked out
// of order once reached. Sized to the location ID strides (PilotStatMax's range
// tops out at 50, past what a fixed-width bitmask could hold).
typedef struct {
    bool pilot_train_checked[AP_PILOT_STAT_COUNT][AP_LOC_TRAIN_STAT_STRIDE];
    bool har_buy_checked[11][AP_STAT_COUNT][AP_LOC_BUY_STAT_STRIDE];
} ap_checks_t;

// Count of contiguously-checked levels starting at level 1 (checked[0]). This is
// the "levels bought so far" value used for pricing and gating — see ap_checks_t.
static inline int ap_checks_progress(const bool *checked, int stride) {
    int n = 0;
    while (n < stride && checked[n])
        n++;
    return n;
}

// Runtime tournament state — set in mechlab when a tournament is selected.
typedef struct {
    int  tournament_idx;   // 0-3 matching AP world tournament order
    int  match_offset;     // global match index of first match in this tournament
} ap_tournament_state_t;

// Match offsets per tournament (must match Locations.py non-restricted pilot counts)
// NAO=10, Katushai=11, WAR=11, World=28
#define AP_TOURNAMENT_OFFSETS { 0, 10, 21, 32 }

// Globals defined in apconnect.cpp; included by both C and C++ code.
#ifdef __cplusplus
extern "C" {
#endif

extern ap_items_t            APItems;
extern ap_stats_t            APStats;
extern ap_seed_settings_t    APSeedSettings;
extern ap_save_t             APSave;
extern ap_checks_t           APChecks;
extern ap_tournament_state_t APTournament;
extern bool                  ap_mode;

#ifdef __cplusplus
}
#endif
