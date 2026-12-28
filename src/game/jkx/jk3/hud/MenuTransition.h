// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Script_Transition2 starts at the last painted position. Item_Paint takes
// at most one step per frame, even when several intervals have elapsed.
struct menuTransition_t {
	float value	 = 0;
	float target = 0;
	float step	 = 0;
	int	  next	 = 0;

	constexpr explicit menuTransition_t( float initial = 0 ) : value( initial ), target( initial ) {
	}

	constexpr float Paint( int now, float goal, int interval, int steps, float fadeAmount = 0 ) {
		if ( goal != target ) {
			target = goal;
			// A reversing Fade keeps the same alpha increment. A reversing
			// transition2 divides the remaining distance into new steps.
			step = fadeAmount ? ( goal < value ? -fadeAmount : fadeAmount ) : ( target - value ) / steps;
		}
		if ( value != target && now > next ) {
			next = now + interval;
			value += step;
			if ( ( step > 0 && value > target ) || ( step < 0 && value < target ) ) {
				value = target;
			}
		}
		return value;
	}
};

// Each transition2 item owns a nextTime. Coordinates on the same item
// advance together, even if one of them reaches its destination first.
struct menuItemTransition_t {
	float value		= 0;
	float other		= 0;
	float width		= 0;
	float height	= 0;
	float goal[ 4 ] = { };
	float step[ 4 ] = { };
	int	  next		= 0;
	int	  interval	= 0;
	bool  active	= false;

	constexpr menuItemTransition_t( ) = default;

	constexpr explicit menuItemTransition_t( float initial, float second = 0, float w = 0, float h = 0 )
		: value( initial ), other( second ), width( w ), height( h ) {
	}

	constexpr void Start( float target, int steps, float second = 0, float w = 0, float h = 0, int delay = 20 ) {
		if ( steps <= 0 ) {
			return;
		}
		goal[ 0 ] = target;
		goal[ 1 ] = second;
		goal[ 2 ] = w;
		goal[ 3 ] = h;
		step[ 0 ] = ( target - value ) / steps;
		step[ 1 ] = ( second - other ) / steps;
		step[ 2 ] = ( w - width ) / steps;
		step[ 3 ] = ( h - height ) / steps;
		interval  = delay;
		active	  = true;
	}

	static constexpr bool Advance( float &position, float target, float increment ) {
		if ( position == target ) {
			return true;
		}
		position += increment;
		// Item_Paint counts an exact landing on its next paint, but
		// snaps and completes an overshoot immediately.
		if ( ( increment > 0 && position > target ) || ( increment < 0 && position < target ) ) {
			position = target;
			return true;
		}
		return false;
	}

	constexpr void PaintRect( int now ) {
		if ( active && now > next ) {
			next				  = now + interval;
			const bool first	  = Advance( value, goal[ 0 ], step[ 0 ] );
			const bool second	  = Advance( other, goal[ 1 ], step[ 1 ] );
			const bool horizontal = Advance( width, goal[ 2 ], step[ 2 ] );
			const bool vertical	  = Advance( height, goal[ 3 ], step[ 3 ] );
			active				  = !first || !second || !horizontal || !vertical;
		}
	}
};

struct saberTransition_t {
	menuItemTransition_t hilt;
	menuItemTransition_t middle{ 0 };
	menuItemTransition_t bottom{ 126 };
	menuItemTransition_t style{ 198, 227 };

	constexpr explicit saberTransition_t( bool arena ) : hilt( arena ? -20.0f : -80.0f ) {
	}

	constexpr void RestoreCampaign( int type ) {
		hilt   = menuItemTransition_t( type == 1 ? -130 : -80 );
		middle = menuItemTransition_t( type ? 44 : 0 );
		bottom = menuItemTransition_t( type ? 170 : 126 );
		style  = type ? menuItemTransition_t( 0, 425 ) : menuItemTransition_t( 198, 227 );
	}

	constexpr void Select( bool arena, int type ) {
		const bool dual = type == 1;
		if ( arena ) {
			// Menu_TransitionItemByName copies window.rect (screen) into
			// rectClient before moving to the client-space goal. The
			// ingame_saber popup contributes its origin and 1-unit border.
			hilt.value += 41;
			hilt.other += 106;
			hilt.Start( dual ? -20 : 0, dual ? 5 : 10 );
		} else {
			hilt.Start( dual ? -130 : -80, dual ? 5 : 10 );
			middle.Start( type ? 44 : 0, 5 );
			bottom.Start( type ? 170 : 126, 5 );
			style.Start( type ? 0 : 198, 5, type ? 425 : 227 );
		}
	}

	constexpr float PrimaryY( int now ) {
		hilt.PaintRect( now );
		return hilt.value;
	}
};
}
