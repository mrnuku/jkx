// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Holdable.h"

constexpr bool ItemButtonsMP( bool academy ) {
	for ( int tag = 1; tag <= 11; ++tag ) {
		const int command = jkx::HoldableCommandMP( academy, tag );
		if ( !jkx::SelectablePickupMP( academy, tag ) ) {
			if ( command != -1 ) {
				return false;
			}
			continue;
		}
		const int slot = jkx::PickupSlotMP( academy, tag );
		if ( jkx::SelectedHoldableMP( academy, slot ) != tag || !jkx::GenericItemMP( command ) ||
			 jkx::ItemButtonImpulseMP( command ) || !jkx::ItemButtonImpulseMP( jkx::releaseItemImpulse + tag ) ) {
			return false;
		}
		bool	  held	= false;
		const int press = jkx::releaseItemImpulse + tag;
		// A refused placement latches exactly like an accepted press.
		if ( !jkx::ItemButtonEdgeMP( held, press ) || !held || jkx::ItemButtonEdgeMP( held, press ) ||
			 jkx::ItemButtonEdgeMP( held, jkx::releaseItemImpulse ) || held || !jkx::ItemButtonEdgeMP( held, press ) ) {
			return false;
		}
	}
	bool awaiting = true;
	// Holding through spawn, then changing from item to attack, is not
	// a release. Once neutral, a selected press wins over either attack.
	return !jkx::ItemButtonDownMP( awaiting, true, false ) && !jkx::ItemButtonDownMP( awaiting, false, true ) &&
		   !jkx::ItemButtonDownMP( awaiting, true, true ) && !jkx::ItemButtonDownMP( awaiting, false, false ) &&
		   !awaiting && jkx::ItemButtonDownMP( awaiting, true, true ) && jkx::ItemButtonDownMP( awaiting, true, false );
}

static_assert( ItemButtonsMP( false ) && ItemButtonsMP( true ) );
static_assert( !jkx::ItemButtonImpulseMP( 72 ) && !jkx::ItemButtonImpulseMP( 85 ) );
static_assert( jkx::HoldableCommandMP( true, 4 ) == jkx::useBactaBigImpulse && jkx::ConsumesHoldableMP( 4 ) );
static_assert( jkx::HoldableCommandMP( true, 11 ) == jkx::useSelectedCloakImpulse );
static_assert( !jkx::ConsumesHoldableMP( 5 ) && !jkx::ConsumesHoldableMP( 10 ) && !jkx::ConsumesHoldableMP( 11 ) );
static_assert( jkx::itemPressMP_t{ 2, 4 }.Replay( 3 ) && !jkx::itemPressMP_t{ 2, 4 }.Replay( 4 ) );
