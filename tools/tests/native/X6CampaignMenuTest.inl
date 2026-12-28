// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/MenuCondition.h"
#include "../../../src/game/jkx/sp/hud/MenuFocus.h"

static_assert( jkx::DatapadControlSP( false, 0, 266, 386 ) == jkx::PAD_NONE );
static_assert( jkx::DatapadControlSP( false, 3, 266, 386 ) == jkx::PAD_PREV );
static_assert( jkx::DatapadControlSP( false, 3, 266, 384 ) == jkx::PAD_NONE );
static_assert( jkx::DatapadControlSP( false, 3, 420, 423 ) == jkx::PAD_NONE );
static_assert( jkx::DatapadControlSP( false, 1, 420, 390 ) == jkx::PAD_RESUME );
static_assert( jkx::DatapadControlSP( true, 3, 390, 430 ) == 2 );
static_assert( jkx::DatapadControlSP( true, 2, 275, 430 ) == 3 );
static_assert( jkx::DatapadControlSP( true, 2, 276, 83 ) == jkx::PAD_CATEGORY );
static_assert( jkx::DatapadControlSP( true, 2, 276, 92 ) == jkx::PAD_NONE );
static_assert( jkx::DatapadControlSP( true, 2, 100, 175 ) == jkx::PAD_LIST );
static_assert( !jkx::MovesDoubleClickJK3SP( 1, -1 ) );
static_assert( jkx::MovesDoubleClickJK3SP( 301, 2 ) );
static_assert( !jkx::MovesDoubleClickJK3SP( 302, 2 ) );
static_assert( jkx::CampaignMenuFocus( 9, 1, 10, 0x201, true ) == 10 );
static_assert( jkx::CampaignMenuFocus( 10, 1, 10, 0x201, true ) == 0 );
static_assert( jkx::CampaignMenuFocus( 0, -1, 10, 0x201, false ) == 9 );
static_assert( jkx::CampaignMenuFocus( 10, 1, 10, 0x201, false ) == 0 );

// Up and Down visit Help just like Tab. Both pages must wrap past
// controls that are disabled until a loadout or allocation is complete.
static_assert( jkx::CampaignMenuFocus( 0, -1, 10, 0x201, true ) == 10 );
static_assert( jkx::CampaignMenuFocus( 10, -1, 10, 0x201, true ) == 9 );
static_assert( jkx::CampaignMenuFocus( 13, 1, 13, 0x1004, true ) == 2 );
static_assert( jkx::CampaignMenuFocus( 12, -1, 13, 0x1004, true ) == 2 );
static_assert( jkx::CampaignMenuFocus( 12, -1, 13, 0x1804, true ) == 11 );

// Both loc_but01 states and miss1 use the same disableCvar clause.
// A completed row must not win focus again when its marker returns.
static_assert( !jkx::MenuCondition( "t1_sour", "t1_surprise;T1_SOUR", false, true ) );
static_assert( jkx::MenuCondition( "t1_sour", "t1_sour2;t1_surprise", false, true ) );
static_assert( jkx::CampaignFocus( -1, 1, 5, 0x1e ) == 1 );
// The heavy weapon hex, icon and button use the same story threshold.
static_assert( !jkx::MenuCondition( "13;14;15;16;17;18;19", "12", true ) );
static_assert( jkx::MenuCondition( "13;14;15;16;17;18;19", "13", true ) );
