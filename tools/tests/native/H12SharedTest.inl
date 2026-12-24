#include "../../../src/game/jkx/ai/ActorFeedback.h"

static_assert( jkx::ShockArcs( false, false ) && jkx::ShockArcs( false, true ) );
static_assert( !jkx::ShockArcs( true, false ) && jkx::ShockArcs( true, true ) );
static_assert( jkx::ShockJoint( 5, 0 ) == 0 && jkx::ShockJoint( 6, 0 ) == 1 );
static_assert( jkx::ShockJoint( 11, 0 ) == 6 && jkx::ShockJoint( 19, 0 ) == 6 );
static_assert( jkx::ShockContact( 0.99f, 0, false ) );
static_assert( !jkx::ShockContact( 1, 0.94f, false ) && jkx::ShockContact( 1, 0.941f, false ) );
static_assert( jkx::ShockContact( 1, 0, true ) );
static_assert( jkx::SightHealthJK3SP( 3, false, 1, 50, 422 * 422 - 1 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 50, 422 * 422 ) );
static_assert( !jkx::SightHealthJK3SP( 2, false, 1, 50, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, true, 1, 50, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 0, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 0, 50, 10 ) );
