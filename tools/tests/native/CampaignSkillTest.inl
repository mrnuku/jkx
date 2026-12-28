// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/UserInfo.h"

static_assert( jkx::CampaignSkill( 0 ) == 0 && jkx::CampaignMenuHandicap( 0 ) == 100 );
static_assert( jkx::CampaignSkill( 1 ) == 1 && jkx::CampaignMenuHandicap( 1 ) == 100 );
static_assert( jkx::CampaignSkill( 2 ) == 2 && jkx::CampaignMenuHandicap( 2 ) == 100 );
static_assert( jkx::CampaignSkill( 3 ) == 2 && jkx::CampaignMenuHandicap( 3 ) == 50 );
static_assert( jkx::CampaignSkill( 4 ) == 2 && jkx::CampaignMenuHandicap( 4 ) == 50 );
