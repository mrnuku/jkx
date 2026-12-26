#include "../../../src/game/jkx/hud/MenuPaint.h"
#include "../../../src/game/jkx/sp/hud/MenuFocus.h"

static_assert( jkx::CampaignFocus( 0, 1, 5, 0x11 ) == 4 );
static_assert( jkx::CampaignFocus( 0, -1, 5, 0x11 ) == 4 );
static_assert( jkx::CampaignFocus( 4, 1, 5, 0x11 ) == 0 );
static_assert( jkx::CampaignFocus( 0, 1, 5, 0 ) == -1 );
static_assert( jkx::DatapadTab( false, 1, 1 ) == 2 );
static_assert( jkx::DatapadTab( true, 1, 1 ) == 3 );
static_assert( jkx::DatapadTab( true, 0, -1 ) == 2 );
static_assert( !jkx::PowerFocusJK3( 3, -1, 3 ) && !jkx::PowerFocusJK3( 8, -1, 0 ) );
static_assert( jkx::PowerFocusJK3( 3, 3, 3 ) && !jkx::PowerFocusJK3( 1, 3, 0 ) );
static_assert( jkx::PowerFocusJK3( 8, 3, 0 ) && jkx::PowerFocusJK3( 9, -1, 0 ) );
static_assert( jkx::MissionStepJK3( 24, 25, 20 ) == 0 && jkx::MissionStepJK3( 500, 25, 20 ) == 1 );
static_assert( jkx::MissionStepJK3( 75, 15, 10 ) == .5f );
static_assert( jkx::SaberFocusJK3( 40, 135, 1, 0, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 40, 135, 2, 0, 0 ) == 0 );
static_assert( jkx::SaberFocusJK3( 450, 175, 2, 1, 0 ) == 4 );
static_assert( jkx::SaberFocusJK3( 450, 175, 2, 2, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 470, 125, 2, 1, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 520, 450, 1, 0, 0 ) == 6 );

// Each control excludes its own border, even inside a strip.
static_assert( jkx::SaberFocusJK3( 40, 152, 2, 0, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 480, 125, 2, 0, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 481, 125, 2, 0, 0 ) == 3 );
static_assert( jkx::SaberFocusJK3( 455, 446, 2, 0, 0 ) == -1 );
static_assert( !jkx::MenuRect( 30, 25, 20, 25, 20, 10 ) );
static_assert( !jkx::MenuRect( 30, 35, 20, 25, 20, 10 ) );
static_assert( !jkx::MenuRect( 40, 30, 20, 25, 20, 10 ) );

static_assert( jkx::MenuCursor( 638, 2, 640 ) == 640 );
static_assert( jkx::MenuCursor( 480, -1, 480 ) == 479 );
static_assert( jkx::MenuCursor( 320, 2147483647, 640 ) == 640 );
static_assert( jkx::MenuCursor( 240, -2147483647 - 1, 480 ) == 0 );
static_assert( !jkx::MenuRect( jkx::MenuCursor( 639, 1, 640 ), 200, 620, 150, 20, 100 ) );
static_assert( jkx::MenuFocusPhase( 74 ) == 0 && jkx::MenuFocusPhase( 75 ) == 1 );
static_assert( jkx::MenuFocusPhase( 149 ) == 1 && jkx::MenuFocusPhase( 150 ) == 2 );
