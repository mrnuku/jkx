// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/GenericCommand.h"
#include "../../../src/game/jkx/mp/Holdable.h"
#include "../../../src/game/jkx/mp/TeamForce.h"

constexpr bool GenericCommandDebounceJK3MP( ) {
	jkx::genericCommandJK3MP_t input;
	// Failed eligibility still consumes the command. Neither empty frames
	// nor repeated attempts advance the original deadline.
	if ( !input.Admit( jkx::useSentryImpulse, 100 ) || input.Admit( 0, 200 ) ||
		 input.Admit( jkx::useSentryImpulse, 400 ) || !input.Admit( jkx::useSentryImpulse, 401 ) ) {
		return false;
	}
	if ( !input.Admit( jkx::teamHealImpulse, 402 ) || !input.Admit( jkx::useSentryImpulse, 403 ) ||
		 !input.Admit( 2, 404 ) || !input.Admit( jkx::useSentryImpulse, 405 ) ) {
		return false;
	}
	const int taunt = jkx::genericCommandJK3MP_t::Gesture( 0 );
	const int bow	= jkx::genericCommandJK3MP_t::Gesture( 1 );
	if ( !input.Admit( taunt, 406 ) || input.Admit( taunt, 407 ) || !input.Admit( bow, 408 ) ) {
		return false;
	}
	// Force throw/pull keep the deadline from the last ordinary command.
	if ( !input.Admit( 54, 409 ) || input.Admit( 54, 410 ) || !input.Admit( 55, 411 ) || input.Admit( 55, 708 ) ||
		 !input.Admit( 55, 709 ) || !input.Admit( 55, 710 ) ) {
		return false;
	}
	input = { };
	return input.Admit( jkx::useSentryImpulse, 0 ) && !input.Admit( jkx::useSentryImpulse, 1 );
}

static_assert( GenericCommandDebounceJK3MP( ) );
