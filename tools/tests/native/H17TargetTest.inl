#include "src/game/jkx/gamesys/Target.h"

static_assert( jkx::CrosshairIndex( false, 1 ) == 1 && jkx::CrosshairIndex( false, 10 ) == 0 );
static_assert( jkx::CrosshairIndex( true, 1 ) == 0 && jkx::CrosshairIndex( true, 9 ) == 0 );
static_assert( jkx::ForceHintRank( true, 2, 3, 1 ) == 3 && jkx::ForceHintRank( false, 2, 3, 1 ) == 1 );
static_assert( jkx::ForceHintRank( false, 1, 0, 3 ) == 0 && jkx::ForceHintRank( false, 3, 1, 3 ) == 3 );
static_assert( jkx::ForceHintBlend( 0, true, 150 ) == .5f && jkx::ForceHintBlend( 1, false, 250 ) == .5f );
static_assert( jkx::ForceHintBlend( .5f, false, 251 ) == 0 && jkx::ForceHintBlend( .5f, true, 151 ) == 1 );
static_assert( jkx::StatusIconJK3MP( true, true, true, true ) == nullptr );
static_assert( jkx::StatusIconJK3MP( false, true, true, true )[ 12 ] == 'n' );
static_assert( jkx::StatusIconJK3MP( false, false, true, true )[ 12 ] == 'v' );
static_assert( jkx::StatusIconJK3MP( false, false, false, true )[ 12 ] == 'c' );
static_assert( jkx::FriendIconMP( true, false, false, false, false ) );
static_assert( !jkx::FriendIconMP( false, false, false, false, false ) );
static_assert( !jkx::FriendIconMP( true, true, true, false, true ) );
static_assert( jkx::FriendIconMP( true, false, true, true, false ) );
