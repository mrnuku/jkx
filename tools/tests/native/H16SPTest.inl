#include "src/game/jkx/sp/ItemFeedback.h"

static_assert( !jkx::LockedSpeechReadySP( 3000, 3000, 0, false ) );
static_assert( jkx::LockedSpeechReadySP( 3001, 3000, 3001, false ) );
static_assert( !jkx::LockedSpeechReadySP( 3001, 3000, 3002, false ) );
static_assert( !jkx::LockedSpeechReadySP( 3001, 3000, 0, true ) );
static_assert( jkx::PickupTextUntilSP( true, 3 ) == 5003 );
static_assert( jkx::PickupTextUntilSP( false, 3 ) == 0 );
