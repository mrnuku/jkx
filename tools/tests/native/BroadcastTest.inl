// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Broadcast.h"
#include "src/game/jkx/mp/Seeing.h"

static_assert( jkx::MasterRangeMP( false, 6250000.f ) );
static_assert( !jkx::MasterRangeMP( true, 6250000.f ) );
static_assert( jkx::MasterRangeMP( true, 6249999.f ) );
static_assert( !jkx::MasterRangeMP( false, 6250001.f ) );

static_assert( jkx::SightActorMP( false, 2, 2, false, true ) );
static_assert( !jkx::SightActorMP( true, 2, 2, false, true ) );
static_assert( !jkx::SightActorMP( false, 1, 2, false, true ) );
static_assert( !jkx::SightActorMP( false, 2, 2, true, true ) );
static_assert( !jkx::SightActorMP( false, 2, 2, false, false ) );
static_assert( jkx::SightAuraMP( true, true, false, false, true ) == jkx::auraMP_t::Yellow );
static_assert( jkx::SightAuraMP( true, false, false, false, false ) == jkx::auraMP_t::Yellow );

static constexpr bool SightRecipientsMP( ) {
	jkx::sightRecipientMP_t first;
	first.Consider( 2, 20, -1, 1500.0f * 1500.0f + 1.0f );
	if ( first.slot != -1 ) {
		return false;
	}
	first.Consider( 3, -1, -1, 1500.0f * 1500.0f );
	if ( first.slot != 3 ) {
		return false;
	}
	first.Consider( 4, 3, -1, 0.0f );
	first.Consider( 1, 3, -1, 1.0f );
	if ( first.slot != 1 ) {
		return false;
	}
	first.Consider( 5, -10, 5, 1.0f );
	first.Consider( 6, 99, 5, 1.0f );
	return first.slot == 5;
}

static_assert( SightRecipientsMP( ) );
static_assert( jkx::BroadcastFovMP( -50.0f, 50.0f ) );
static_assert( jkx::BroadcastFovMP( 310.0f, -359.0f ) );
static_assert( !jkx::BroadcastFovMP( -50.01f, 0.0f ) );
static_assert( !jkx::BroadcastFovMP( 0.0f, 309.99f ) );
