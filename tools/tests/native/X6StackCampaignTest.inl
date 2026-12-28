// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/hud/MenuStack.h"

static_assert( jkx::DatapadToggleSP( "_impulse19" ) );
static_assert( jkx::DatapadToggleSP( "_SHOWSCORES" ) );
static_assert( !jkx::DatapadToggleSP( "_impulse1" ) );
static_assert( !jkx::DatapadToggleSP( "" ) && !jkx::DatapadToggleSP( nullptr ) );

static_assert( jkx::DatapadStartSP( true ) == 3 && jkx::DatapadStartSP( false ) == 0 );
static_assert( jkx::CampaignInstructionsJK3SP( 1, true, false, false ) );
static_assert( jkx::CampaignInstructionsJK3SP( 1, false, true, false ) );
static_assert( !jkx::CampaignInstructionsJK3SP( 1, false, true, true ) );
static_assert( !jkx::CampaignInstructionsJK3SP( 2, false, true, false ) );
static_assert( !jkx::CampaignInstructionsJK3SP( 1, false, false, false ) );
static_assert( jkx::RestoreFocusJK3SP( 8, 10, 0x300 ) == 8 );
static_assert( jkx::RestoreFocusJK3SP( 8, 10, 0x202 ) == 1 );
static_assert( jkx::RestoreFocusJK3SP( -1, 10, 0 ) == -1 );
static_assert( jkx::NextDatapadIndexSP( 1, 4, 2, -1 ) == 2 );
static_assert( jkx::NextDatapadIndexSP( 1, 6, 3, 2 ) == 2 );
static_assert( jkx::NextDatapadIndexSP( 5, 4, 1, -1 ) == -1 );
