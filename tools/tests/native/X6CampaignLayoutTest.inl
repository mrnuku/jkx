// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/script/Campaign.h"

static_assert( jkx::CampaignLevelJK3SP( 0, false ) == 0 );
static_assert( jkx::CampaignLevelJK3SP( 0, true ) == 1 );
static_assert( jkx::CampaignLevelJK3SP( 2, false ) == 2 );
static_assert( jkx::CampaignLevelJK3SP( 2, true ) == 3 );
static_assert( jkx::CampaignLevelJK3SP( 3, true ) == 3 );
static_assert( jkx::CampaignPowerVisibleJK3SP( 15, -1 ) );
static_assert( !jkx::CampaignPowerVisibleJK3SP( 15, 2 ) );
static_assert( !jkx::CampaignPowerVisibleJK3SP( 0, 2 ) );
static_assert( jkx::CampaignPowerVisibleJK3SP( 2, 2 ) );
static_assert( !jkx::CampaignPowerVisibleJK3SP( 8, 8 ) );
