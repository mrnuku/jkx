// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/hud/Overlay.h"

static_assert( jkx::CampaignConnectSP( true, true, false ) );
static_assert( !jkx::CampaignConnectSP( true, true, true ) );
static_assert( !jkx::CampaignConnectSP( true, false, false ) );
static_assert( !jkx::CampaignConnectSP( false, true, false ) );
static_assert( jkx::CampaignClashSP( false, false, false, true ) );
static_assert( jkx::CampaignClashSP( true, true, true, false ) );
static_assert( !jkx::CampaignClashSP( false, true, false, true ) );
static_assert( !jkx::CampaignClashSP( true, false, true, true ) );
static_assert( !jkx::CampaignClashSP( false, false, false, false ) );
