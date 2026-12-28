// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_Draw2D (Outcast MP) and CG_Draw2DScreenTints (Academy SP and MP).
// Raven subtracts the age of the fade on each frame, starting from the
// full envelope even when the power ended during the initial ramp.
struct tintEnvelope_t {
	int	  start		= -1;
	int	  fade		= -1;
	int	  sample	= -1;
	float remaining = 0.0f;
	float alpha		= 0.0f;

	constexpr float Update( int now, bool active, bool thirdPerson ) {
		if ( active ) {
			if ( start < 0 ) {
				start = now;
			}
			fade  = -1;
			alpha = now - start < 1350 ? ( now - start ) / 9000.0f : 0.15f;
		} else if ( start >= 0 ) {
			if ( fade < 0 ) {
				fade	  = now;
				remaining = 0.15f;
				sample	  = -1;
			}
			if ( now != sample ) {
				alpha = remaining > 0.0f ? remaining : 0.0f;
				remaining -= ( now - fade ) * 0.000005f;
			}
			if ( thirdPerson || !alpha ) {
				start = -1;
			}
		} else {
			alpha = 0.0f;
		}
		sample = now;
		return thirdPerson ? 0.0f : alpha;
	}
};

struct viewTint_t {
	tintEnvelope_t rage;
	tintEnvelope_t recovery;
	tintEnvelope_t absorb;
	tintEnvelope_t protect;
	tintEnvelope_t ysalamiri;
	int			   time = -1;

	constexpr float Rage( int now, bool thirdPerson, bool raging, bool recovering, float &red ) {
		if ( raging || rage.start >= 0 ) {
			const float alpha = rage.Update( now, raging, thirdPerson );
			if ( !raging && recovering ) {
				// Retail draws one grey frame even in chase view as Rage ends.
				red = alpha * 4.0f > 0.2f ? alpha * 4.0f : 0.2f;
				return 0.15f;
			}
			red = 0.7f;
			return alpha;
		}
		red				  = 0.2f;
		const float alpha = recovery.Update( now, recovering, thirdPerson );
		return recovering && !thirdPerson ? 0.15f : alpha;
	}

	void Draw( int now, bool thirdPerson, bool raging, bool recovering, bool absorbing, bool protecting,
			   bool carrying = false );
};

} // namespace jkx
