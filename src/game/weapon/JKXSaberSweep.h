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
	return rank == 1;
}

inline int SaberStyleIndex( int style ) {
	return style >= 1 && style <= 3 ? style - 1 : 0;
}

inline const char *SaberStyleDamageDef( int style ) {
	static const char *const damage[] = { "jkx_damage_saber_1", "jkx_damage_saber_2", "jkx_damage_saber_3" };
	return damage[ SaberStyleIndex( style ) ];
}

// Use the movement command sampled when the swing begins.
inline const char *SaberDirectionalClip( int forward, int right, bool alternateHorizontal, int style = 1 ) {
	static const char *const clips[ 3 ][ 7 ] = { { "BOTH_A1_BL_TR", "BOTH_A1_BR_TL", "BOTH_A1_TL_BR", "BOTH_A1_TR_BL",
												   "BOTH_A1_T__B_", "BOTH_A1__L__R", "BOTH_A1__R__L" },
												 { "BOTH_A2_BL_TR", "BOTH_A2_BR_TL", "BOTH_A2_TL_BR", "BOTH_A2_TR_BL",
												   "BOTH_A2_T__B_", "BOTH_A2__L__R", "BOTH_A2__R__L" },
												 { "BOTH_A3_BL_TR", "BOTH_A3_BR_TL", "BOTH_A3_TL_BR", "BOTH_A3_TR_BL",
												   "BOTH_A3_T__B_", "BOTH_A3__L__R", "BOTH_A3__R__L" } };
	const char *const		*stance			 = clips[ SaberStyleIndex( style ) ];
	if ( forward < 0 ) {
		return stance[ right < 0 ? 0 : 1 ];
	}
	if ( forward > 0 ) {
		if ( right < 0 ) {
			return stance[ 2 ];
		}
		return stance[ right > 0 ? 3 : 4 ];
	}
	if ( right < 0 || ( right == 0 && alternateHorizontal ) ) {
		return stance[ 5 ];
	}
	return stance[ 6 ];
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
