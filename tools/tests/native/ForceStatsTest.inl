// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/force/Stats.h"

static_assert( jkx::CountsForceUseSP( jkx::GAME_JK2, true, false ) );
static_assert( jkx::CountsForceUseSP( jkx::GAME_JK3, true, false ) );
static_assert( !jkx::CountsForceUseSP( jkx::GAME_JK2, true, true ) );
static_assert( jkx::CountsForceUseSP( jkx::GAME_JK3, true, true ) );
static_assert( !jkx::CountsForceUseSP( jkx::GAME_JK2, false, false ) );
static_assert( !jkx::CountsForceUseSP( jkx::GAME_JK3, false, true ) );
static_assert( !jkx::CountsForceUseSP( jkx::CampaignTitle( jkx::GAME_JK3, true ), true, false ) );
static_assert( !jkx::CountsForceUseSP( jkx::CampaignTitle( jkx::GAME_JK2, true ), true, false ) );
