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

struct saberTransition_t {
	menuTransition_t hilt;
	menuTransition_t box;

	constexpr explicit saberTransition_t( bool arena ) : hilt( arena ? -20.0f : -80.0f ) {
	}

	constexpr float PrimaryY( int now, bool arena, bool dual ) {
		const float y = arena ? ( dual ? -20.0f : 0.0f ) : ( dual ? -130.0f : -80.0f );
		return hilt.Paint( now, y, 20, dual ? 5 : 10 );
	}
};
}
