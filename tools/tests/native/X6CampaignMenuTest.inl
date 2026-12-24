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
