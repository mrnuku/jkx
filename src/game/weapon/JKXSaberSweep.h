#ifndef __GAME_WEAPON_JKX_SABER_SWEEP_H__
#define __GAME_WEAPON_JKX_SABER_SWEEP_H__

namespace jkx {

constexpr int	SABER_SWEEP_STEPS	 = 12;
constexpr float SABER_MAX_POSE_STEP	 = 64.0f;
constexpr int	SABER_MAX_SWING_MSEC = 2000;
constexpr int	SABER_RECOVERY_MSEC	 = 80;
constexpr float SABER_BLADE_LENGTH	 = 40.0f;

constexpr int  SABER_PARRY_MSEC	  = 300;
constexpr int  SABER_STAGGER_MSEC = 250;
constexpr char SABER_PARRY_ANIM[] = "BOTH_P1_S1_T_";

inline bool SaberOffenseSupported( int rank ) {
	return rank >= 1 && rank <= 3;
}

inline int SaberStyleIndex( int style ) {
	return style >= 1 && style <= 3 ? style - 1 : 0;
}

inline const char *SaberStyleDamageDef( int style ) {
	static const char *const damage[] = { "jkx_damage_saber_1", "jkx_damage_saber_2", "jkx_damage_saber_3" };
	return damage[ SaberStyleIndex( style ) ];
}

enum saberQuadrant_t {
	SABER_BR,
	SABER_R,
	SABER_TR,
	SABER_T,
	SABER_TL,
	SABER_L,
	SABER_BL,
	SABER_B
};

inline const char *SaberQuadrantName( saberQuadrant_t quadrant ) {
	static const char *const names[] = { "BR", "_R", "TR", "T_", "TL", "_L", "BL", "B_" };
	return names[ quadrant ];
}

inline saberQuadrant_t SaberStrikeDirection( int forward, int right, saberQuadrant_t lastEnd ) {
	if ( right > 0 ) {
		return forward > 0 ? SABER_TL : ( forward < 0 ? SABER_BL : SABER_L );
	}
	if ( right < 0 ) {
		return forward > 0 ? SABER_TR : ( forward < 0 ? SABER_BR : SABER_R );
	}
	if ( forward != 0 ) {
		return SABER_T;
	}
	return lastEnd == SABER_L ? SABER_L : SABER_R;
}

inline saberQuadrant_t SaberStrikeEnd( saberQuadrant_t start ) {
	return static_cast<saberQuadrant_t>( ( int( start ) + 4 ) % 8 );
}

inline float SaberBladeLengthAt( float initial, bool extending, int elapsed, int fullTravelMsec ) {
	if ( elapsed <= 0 ) {
		return initial;
	}
	const float delta = SABER_BLADE_LENGTH * float( elapsed ) / float( fullTravelMsec );
	if ( extending ) {
		return initial + delta < SABER_BLADE_LENGTH ? initial + delta : SABER_BLADE_LENGTH;
	}
	return initial > delta ? initial - delta : 0.0f;
}

inline bool SaberDamageWindow( int elapsed, int duration ) {
	return duration > 0 && duration <= SABER_MAX_SWING_MSEC && elapsed >= 0 && elapsed <= duration &&
		   elapsed * 20 >= duration * 3 && elapsed * 20 <= duration * 17;
}

// Sample the blade at intermediate poses. Each ray starts at its interpolated
// root, so the caller can stop each ray against world collision independently.
template<class Vector, class Trace>
void TraceSaberSweep( const Vector &base, const Vector &tip, const Vector &oldBase, const Vector &oldTip, bool previous,
					  Trace &trace ) {
	const float maxStepSqr = SABER_MAX_POSE_STEP * SABER_MAX_POSE_STEP;
	if ( previous && ( base - oldBase ).LengthSqr( ) <= maxStepSqr && ( tip - oldTip ).LengthSqr( ) <= maxStepSqr ) {
		for ( int step = 1; step < SABER_SWEEP_STEPS; ++step ) {
			const float fraction = float( step ) / float( SABER_SWEEP_STEPS );
			if ( !trace( oldBase + ( base - oldBase ) * fraction, oldTip + ( tip - oldTip ) * fraction ) ) {
				return;
			}
		}
	}
	trace( base, tip );
}

} // namespace jkx

#endif
