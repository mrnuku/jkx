#include "../../../src/game/jkx/ai/Capture.h"
#include "../../../src/game/jkx/sp/script/AnimationHold.h"

static_assert( jkx::WampaHoldEndJK3SP( 200, 250, true, false ) == 300 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 600, true, false ) == 600 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 250, false, false ) == 250 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 450, false, true ) == 950 );
static_assert( !jkx::CanReplaceLockedAnimation( true, jkx::AnimationHoldActive( 949, 950 ), true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( true, jkx::AnimationHoldActive( 950, 950 ), true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( true, true, true, true ) );
static_assert( jkx::CanReplaceLockedAnimation( false, true, true, false ) );
