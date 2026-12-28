// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/script/Campaign.h"

static_assert( jkx::CampaignVoiceFirstJK3SP( 0 ) && jkx::CampaignVoiceFirstJK3SP( 1 ) );
static_assert( !jkx::CampaignVoiceFirstJK3SP( 2 ) );
static_assert( jkx::CampaignSelectionCueJK3SP( 0, 0, 1 ) );
static_assert( jkx::CampaignSelectionCueJK3SP( 10, 3, 1027 ) );
static_assert( !jkx::CampaignSelectionCueJK3SP( 0, 1, 0 ) );
static_assert( !jkx::CampaignSelectionCueJK3SP( 2, 3, 3 ) );
static_assert( !jkx::CampaignSelectionCueJK3SP( 11, 0, 2048 ) );
static_assert( jkx::CampaignGrantJK3SP( 250, 300 ) == 250 );
static_assert( jkx::CampaignGrantJK3SP( 10, 10 ) == 10 );
static_assert( jkx::CampaignGrantJK3SP( 0, 400 ) == 400 );
static_assert( jkx::CampaignGrantJK3SP( -1, 5 ) == 5 );
static_assert( jkx::CampaignGrantJK3SP( 301, 300 ) == 300 );
