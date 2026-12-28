// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/CampaignClock.h"

static_assert( jkx::campaignClock_t( 999 ).seconds == 0 );
static_assert( jkx::campaignClock_t( 59999 ).seconds == 59 );
static_assert( jkx::campaignClock_t( 60000 ).minutes == 1 && jkx::campaignClock_t( 60000 ).seconds == 0 );
static_assert( jkx::campaignClock_t( 3609000 ).minutes == 60 && jkx::campaignClock_t( 3609000 ).seconds == 9 );
