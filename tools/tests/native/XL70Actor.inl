// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/BeastContact.h"
#include "src/game/jkx/sp/ai/GalakPolicy.h"
#include <string_view>

// A secondary contact is consumed on interruption. Re-evaluating the current
// pose must not turn a left-hand slash into a backhand, or a bite into a grab.
static constexpr bool TestBeastSecondaryHit( bool wampa, std::string_view pose ) {
	return jkx::BeastSecondContactJK3SP( wampa, [ pose ]( const char *clip ) {
		return pose == clip;
	} );
}

static_assert( TestBeastSecondaryHit( true, "BOTH_ATTACK1" ) );
static_assert( TestBeastSecondaryHit( true, "BOTH_ATTACK2" ) );
static_assert( !TestBeastSecondaryHit( true, "BOTH_ATTACK3" ) );
static_assert( !TestBeastSecondaryHit( false, "BOTH_ATTACK1" ) );
static_assert( !TestBeastSecondaryHit( false, "BOTH_ATTACK2" ) );
static_assert( TestBeastSecondaryHit( false, "BOTH_ATTACK3" ) );
static_assert( TestBeastSecondaryHit( false, "BOTH_MELEE2" ) );
static_assert( !TestBeastSecondaryHit( false, "BOTH_PAIN1" ) );

static_assert( jk2::GalakCorpseDue( 200, 200, 0 ) );
static_assert( !jk2::GalakCorpseDue( 299, 200, 300 ) );
static_assert( jk2::GalakCorpseDue( 300, 200, 300 ) );
static_assert( !jk2::GalakCorpseDue( 4199, 200, 4250 ) );
static_assert( jk2::GalakCorpseDue( 4200, 200, 4250 ) );
