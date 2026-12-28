// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/script/Travel.h"

static_assert( jkx::CampaignTravel( false, false, false, false, 0 ) == jkx::travelAction_t::Blocked );
static_assert( jkx::CampaignTravel( false, true, false, true, 0 ) == jkx::travelAction_t::Map );
static_assert( jkx::CampaignTravel( false, false, false, true, 1 ) == jkx::travelAction_t::Hub );
static_assert( jkx::CampaignTravel( true, false, false, true, 2 ) == jkx::travelAction_t::Map );
static_assert( jkx::CampaignTravel( true, true, false, false, 1 ) == jkx::travelAction_t::Disconnect );
static_assert( jkx::CampaignTravel( true, false, true, false, 0 ) == jkx::travelAction_t::Blocked );
static_assert( jkx::CampaignTravel( true, false, true, true, 1 ) == jkx::travelAction_t::Menu );
static_assert( jkx::CampaignTravel( true, false, false, true, 3 ) == jkx::travelAction_t::Hub );
static_assert( jkx::MissionStatusJK2( 1 ) && !jkx::MissionStatusJK2( 2 ) );
