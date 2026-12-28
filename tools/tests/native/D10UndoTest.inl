// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SiegeAction.h"

constexpr bool CheckSiegeUndoJK3MP( ) {
	using variant		  = jkx::gameVariant_t;
	using action		  = jkx::siegeAction_t;
	const variant games[] = { variant::JK2SP, variant::JK3SP, variant::JK2MP };
	for ( variant game : games ) {
		if ( jkx::SiegeActionJK3MP( game, true, true, false, 1, 1 ) != action::SKIP_TARGET ||
			 jkx::SiegeActionJK3MP( game, true, false, true, 0, 0 ) != action::SKIP_TARGET ) {
			return false;
		}
	}
	if ( jkx::SiegeActionJK3MP( variant::JK2MP, true, false, false, 1, 1 ) != action::TRIGGER ||
		 jkx::SiegeActionJK3MP( variant::JK3MP, false, true, false, 1, 1 ) != action::SKIP_TARGET ||
		 jkx::SiegeActionJK3MP( variant::JK3MP, true, true, false, 0, 1 ) != action::SKIP_TARGET ||
		 jkx::SiegeActionJK3MP( variant::JK3MP, true, true, false, 2, 16 ) != action::UNDO ||
		 jkx::SiegeActionJK3MP( variant::JK3MP, true, false, true, 0, 0 ) != action::END ) {
		return false;
	}
	int mask	  = 0x8001;
	int completed = 2;
	if ( jkx::UndoSiegeGoalJK3MP( mask, completed, 1, 0, true ) ||
		 jkx::UndoSiegeGoalJK3MP( mask, completed, 0, 0, false ) ||
		 jkx::UndoSiegeGoalJK3MP( mask, completed, 17, 0, false ) ||
		 !jkx::UndoSiegeGoalJK3MP( mask, completed, 16, -1, false ) || mask != 1 || completed != 2 ) {
		return false;
	}
	return jkx::UndoSiegeGoalJK3MP( mask, completed, 1, 0, false ) &&
		   !jkx::UndoSiegeGoalJK3MP( mask, completed, 1, 0, false ) && mask == 0 && completed == 1;
}

static_assert( CheckSiegeUndoJK3MP( ) );
