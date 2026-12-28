// Copyright (C) 2026 JKX
#ifndef __GAME_WEAPON_SABER_SWEEP_H__
#define __GAME_WEAPON_SABER_SWEEP_H__

#include <float.h>
#include <math.h>

namespace jkx {

constexpr int	SABER_SWEEP_STEPS	 = 12;
constexpr float SABER_MAX_POSE_STEP	 = 64.0f;
constexpr int	SABER_MAX_SWING_MSEC = 2000;
constexpr int	SABER_RECOVERY_MSEC	 = 80;
constexpr float SABER_BLADE_LENGTH	 = 40.0f;

constexpr int  SABER_PARRY_MSEC	  = 300;
constexpr int  SABER_STAGGER_MSEC = 250;
constexpr char SABER_PARRY_ANIM[] = "BOTH_P1_S1_T_";

// WP_SaberUpdateOldBladeData keeps endpoints per hilt and blade. A changed
// attachment invalidates only its held samples. A thrown saber uses the time
// field independently, with no held frame.
constexpr bool ResetHeldSample( int frame, int bladeIndex, bool primary, bool secondary ) {
	return frame >= 0 && ( bladeIndex < 8 ? primary : secondary );
}

inline float SaberClampFraction( float value ) {
	if ( value < 0.0f ) {
		return 0.0f;
	}
	return value > 1.0f ? 1.0f : value;
}

template<class Vector>
float SaberClosestPoints( const Vector &start, const Vector &bodyHit, const Vector &guard, const Vector &guardTip,
						  Vector &crossing, Vector &nearest ) {
	const Vector attack = bodyHit - start;
	const Vector blade	= guardTip - guard;
	const Vector offset = start - guard;
	const float	 a		= attack.LengthSqr( );
	const float	 b		= attack * blade;
	const float	 c			 = blade.LengthSqr( );
	const float d			= attack * offset;
	const float e			= blade * offset;
	const float determinant = a * c - b * b;
	float		s = determinant > 0.000001f * a * c ? SaberClampFraction( ( b * e - c * d ) / determinant ) : 0.0f;
	const float	 t			 = c > 0.0f ? SaberClampFraction( ( b * s + e ) / c ) : 0.0f;
	if ( a > 0.0f ) {
		s = SaberClampFraction( ( b * t - d ) / a );
	}
	crossing = start + attack * s;
	nearest	 = guard + blade * t;
	return s;
}

template<class Vector>
bool SaberIntercepts( const Vector &start, const Vector &bodyHit, const Vector &guard, const Vector &guardTip,
					  float tolerance, Vector *crossing = nullptr ) {
	Vector point;
	Vector nearest;
	SaberClosestPoints( start, bodyHit, guard, guardTip, point, nearest );
	if ( ( guardTip - guard ).LengthSqr( ) < 0.25f || ( point - nearest ).LengthSqr( ) > tolerance * tolerance ) {
		return false;
	}
	if ( crossing != nullptr ) {
		*crossing = point;
	}
	return true;
}

template<class Vector>
bool SeparatedTriangles( const Vector ( &a )[ 3 ], const Vector ( &b )[ 3 ], const Vector &axis ) {
	float lowA	= 0.0f;
	float highA = 0.0f;
	float lowB	= ( b[ 0 ] - a[ 0 ] ) * axis;
	float highB = lowB;
	for ( int i = 1; i < 3; ++i ) {
		const float pa = ( a[ i ] - a[ 0 ] ) * axis;
		const float pb = ( b[ i ] - a[ 0 ] ) * axis;
		lowA		   = pa < lowA ? pa : lowA;
		highA		   = pa > highA ? pa : highA;
		lowB		   = pb < lowB ? pb : lowB;
		highB		   = pb > highB ? pb : highB;
	}
	return highA < lowB || highB < lowA;
}

// Include in-plane edge normals for coplanar sweeps and stationary blades.
template<class Vector> bool SweepTrianglesMeet( const Vector ( &a )[ 3 ], const Vector ( &b )[ 3 ] ) {
	const Vector na = ( a[ 1 ] - a[ 0 ] ).Cross( a[ 2 ] - a[ 0 ] );
	const Vector nb = ( b[ 1 ] - b[ 0 ] ).Cross( b[ 2 ] - b[ 0 ] );
	if ( ( na.LengthSqr( ) == 0 && nb.LengthSqr( ) == 0 ) || SeparatedTriangles( a, b, na ) ||
		 SeparatedTriangles( a, b, nb ) ) {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		const Vector ea = a[ ( i + 1 ) % 3 ] - a[ i ];
		const Vector eb = b[ ( i + 1 ) % 3 ] - b[ i ];
		if ( SeparatedTriangles( a, b, na.Cross( ea ) ) || SeparatedTriangles( a, b, nb.Cross( eb ) ) ) {
			return false;
		}
		for ( int j = 0; j < 3; ++j ) {
			if ( SeparatedTriangles( a, b, ea.Cross( b[ ( j + 1 ) % 3 ] - b[ j ] ) ) ) {
				return false;
			}
		}
	}
	return true;
}

// Academy scripts can write offense through SS_STAFF. This is only
// an admission check. The active stance still selects the move.
constexpr bool SaberOffenseSupported( int rank, bool academySP = false ) {
	return rank >= 0 && rank <= ( academySP ? 7 : 3 );
}

// Cmd_SaberAttackCycle_f. Outcast gives medium first, then fast, then
// strong. Offense rank one is not an upper bound on the numeric stance.
constexpr int CycleSaberStyleJK2( int pending, int offense ) {
	if ( offense == 1 ) {
		return 2;
	}
	return pending + 1 > offense ? 1 : pending + 1;
}

inline int SaberStyleIndex( int style ) {
	return style >= 1 && style <= 3 ? style - 1 : 0;
}

inline const char *SaberStyleDamageDef( int style ) {
	static const char *const damage[] = { "damage_saber_1", "damage_saber_2", "damage_saber_3" };
	return damage[ SaberStyleIndex( style ) ];
}

// The SDK takes a scale. Preserve the resolved whole points when its damage
// consumer rounds the reconstructed product up (player) or down (actor).
inline float SaberDamageScale( float points, float nominal, bool roundsUp ) {
	const float scale	= points / nominal;
	const float product = scale * nominal;
	if ( roundsUp && product > points ) {
		return nextafterf( scale, 0.0f );
	}
	if ( !roundsUp && product < points ) {
		return nextafterf( scale, FLT_MAX );
	}
	return scale;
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

inline float SaberBladeLengthAt( float initial, bool extending, int elapsed, int fullTravelMsec,
								 float maximum = SABER_BLADE_LENGTH ) {
	if ( elapsed <= 0 ) {
		return initial;
	}
	const float delta = maximum * float( elapsed ) / float( fullTravelMsec );
	if ( extending ) {
		return initial + delta < maximum ? initial + delta : maximum;
	}
	return initial > delta ? initial - delta : 0.0f;
}

// PM_PowerLevelForSaberAnim excludes the first and last 300 ms of both flips.
inline bool FlipDamageWindow( int now, int start, int end ) {
	return now - start >= 300 && end - now > 300;
}

// PM_PowerLevelForSaberAnim receives the playing clip. Non-flip specials
// retain full power until the animator actually changes the torso pose.
inline int SpecialSaberPower( const char *name, int now, int start, int end,
							  int ( *compare )( const char *, const char * ) ) {
	if ( !compare( name, "BOTH_JUMPFLIPSLASHDOWN1" ) || !compare( name, "BOTH_JUMPFLIPSTABDOWN" ) ) {
		return FlipDamageWindow( now, start, end ) ? 3 : 0;
	}
	return 3;
}

// Rotation about the hand can move the tip by two blade lengths in one damage pass.
// Detect discontinuous translation at the hilt; rotating the blade is the sweep itself.
template<class Vector>
bool HeldSweepContinuous( int previous, int frame, int time, const Vector &base, const Vector &oldBase ) {
	return previous == frame - 1 && time >= 0 &&
		   ( base - oldBase ).LengthSqr( ) <= SABER_MAX_POSE_STEP * SABER_MAX_POSE_STEP;
}

constexpr float SaberArcIncrement( bool useArc, float cosine ) {
	return useArc && cosine > -0.67f && cosine < 0.67f ? 0.33f / ( 1.0f - cosine ) : 1.0f;
}

constexpr bool SaberArcFinished( bool hitWorld, float guardFraction, float fraction ) {
	return hitWorld || guardFraction < 1.0f || fraction == 1.0f;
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
