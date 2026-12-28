// Copyright (C) 2026 JKX
#ifndef __GAME_WEAPON_SABER_BODY_TRACE_H__
#define __GAME_WEAPON_SABER_BODY_TRACE_H__

namespace jkx {

// Two attacks may reach the same guard. Only reciprocal sweeps describe the same clash.
inline bool SaberClashForSweep( int attacker, int defender, int otherDefender, bool otherStrike ) {
	return defender >= 0 && ( otherDefender != attacker || !otherStrike || attacker > defender );
}

// WP_SaberApplyDamage compares the victim's fraction strictly against the
// nearest interception. A broken guard allows the cut to carry through.
// JK2MP returns from the winning lock trace before applying body damage.
inline bool SaberDamageBeforeGuard( float bodyFraction, float guardFraction, bool intercepted, bool broken,
									bool duelPartner = false ) {
	return !duelPartner && ( broken || bodyFraction < ( intercepted ? guardFraction : 1.0f ) );
}

// WP_SaberDamageForTrace uses the remaining swipe length on a bounds hit.
// An inside-origin trace contributes half the swipe unless both endpoints are solid.
inline float SaberBoundsDamage( float amount, float length, float entryFraction, bool startsInside, bool endsInside,
								bool brushModel = false ) {
	const float fraction = startsInside ? ( endsInside ? 1.0f : 0.5f ) : 1.0f - entryFraction;
	const float base	 = brushModel && amount >= 1.0f ? 1.0f : amount;
	return base * ( length > 1.0f ? length : 1.0f ) * fraction;
}

struct saberBodyInterval_t {
	float enter;
	float exit;
	int	  joint;
	const char *surface;
	float		surfaceDistance;
	idVec3		normal;

	float ContactDistance( ) const {
		// A segment wholly inside the body has no surface crossing of its own.
		return surfaceDistance <= exit ? surfaceDistance : enter;
	}
};

// Outcast SP G2_RadiusTracePolys tests a ray-aligned square prism. The impact
// distance comes from the triangle plane even when the center ray misses its edges.
struct saberRadiusRay_t {
	idVec3 start;
	idVec3 delta;
	idVec3 side;
	idVec3 up;
	idVec3 depth;
	float  length;

	bool Set( const idVec3 &from, const idVec3 &to, float width ) {
		start  = from;
		delta  = to - from;
		length = delta.Length( );
		if ( length <= 0.0f || width <= 0.0f ) {
			return false;
		}
		side = delta.Cross( idVec3{ 0, 0, 1 } );
		if ( side.LengthSqr( ) < 0.1f ) {
			side = delta.Cross( idVec3{ -1, 0, 0 } ); // Authored +Y in the converted coordinate system.
		}
		up = delta.Cross( side );
		side.Normalize( );
		up.Normalize( );
		side				= side * ( 0.5f / width );
		up					= up * ( 0.5f / width );
		const float squared = delta.LengthSqr( );
		depth				= idVec3{ delta.x / squared, delta.y / squared, delta.z / squared };
		return true;
	}

	int Outside( const idVec3 &vertex ) const {
		const idVec3 relative = vertex - start;
		const float	 s		  = relative * up + 0.5f;
		const float	 t		  = relative * side + 0.5f;
		const float	 u		  = relative * depth;
		return ( s <= 0.0f ) | ( ( s >= 1.0f ) << 1 ) | ( ( t <= 0.0f ) << 2 ) | ( ( t >= 1.0f ) << 3 ) |
			   ( ( u <= 0.0f ) << 4 ) | ( ( u >= 1.0f ) << 5 );
	}

	float ContactDistance( const idVec3 &a, const idVec3 &b, const idVec3 &c, idVec3 &normal ) const {
		normal				 = ( b - a ).Cross( c - a );
		const float divisor	 = normal * delta;
		// G2_RadiusTracePolys calculates the plane constant from the three
		// vertices. Reassociation changes near-parallel intersections.
		idVec3 point;
		if ( divisor <= -1e-8f || divisor >= 1e-8f ) {
			const float determinant =
				a.x * ( b.y * c.z - c.y * b.z ) + b.x * ( c.y * a.z - a.y * c.z ) + c.x * ( a.y * b.z - b.y * a.z );
			const float fraction = ( normal * start - determinant ) / divisor;
			point				 = start - delta * fraction;
		} else {
			point = start + delta * ( ( a - start ).Length( ) / length );
		}
		normal.Normalize( );
		return ( point - start ).Length( );
	}
};

// Distances are measured along the same unit ray, in world units. The two
// cursors start outside the posed model, even if both blade ends are inside.
// Trace returns the nearest front-facing triangle and its joint.
template<class Trace>
int SaberBodyIntervals( float low, float high, float length, const Trace &trace, saberBodyInterval_t *out, int capacity,
						bool *openSkin = nullptr ) {
	struct crossing_t {
		float distance;
		int	  joint;
		int	  winding;
		const char *surface;
		idVec3		normal;
	};

	constexpr int MAX_CROSSINGS = 64;
	crossing_t	  crossings[ MAX_CROSSINGS ];
	int			  count = 0;
	for ( int direction = 1; direction >= -1; direction -= 2 ) {
		float		cursor = direction > 0 ? low : high;
		const float end	   = direction > 0 ? high : low;
		while ( ( end - cursor ) * direction > 0.0f ) {
			float distance;
			int	  joint;
			const char *surface = nullptr;
			idVec3		normal;
			if ( !trace( cursor, end, distance, joint, surface, normal ) ) {
				break;
			}
			if ( count == MAX_CROSSINGS || ( distance - cursor ) * direction < -0.001f ) {
				return -1;
			}
			int i = count;
			while ( i > 0 && crossings[ i - 1 ].distance > distance ) {
				crossings[ i ] = crossings[ i - 1 ];
				--i;
			}
			crossings[ i ] = { distance, joint, direction, surface, normal };
			++count;
			cursor = distance + direction * 0.001f;
		}
	}
	int	 balance = 0;
	bool closed	 = true;
	for ( int i = 0; i < count; ) {
		const float distance = crossings[ i ].distance;
		do {
			balance += crossings[ i ].winding;
			++i;
		} while ( i < count && crossings[ i ].distance - distance < 0.001f );
		if ( balance < 0 ) {
			closed = false;
		}
	}
	closed = closed && balance == 0;
	if ( openSkin != nullptr ) {
		*openSkin = !closed;
	}
	// An open skin can give Ghoul2 only an entry or only an exit. Outcast
	// measures that portion to the endpoint or from the start respectively.
	// Evidence outside the segment cannot establish contact for an open skin.
	if ( !closed ) {
		int used = 0;
		for ( int i = 0; i < count; ++i ) {
			if ( crossings[ i ].distance >= 0.0f && crossings[ i ].distance <= length ) {
				crossings[ used++ ] = crossings[ i ];
			}
		}
		count = used;
	}
	int	  intervals	 = 0;
	int	  winding	 = 0;
	crossing_t entry	  = { };
	for ( int i = 0; i < count; ) {
		const crossing_t first	= crossings[ i ];
		const int		 before = winding;
		do {
			winding += crossings[ i ].winding;
			++i;
		} while ( i < count && crossings[ i ].distance - first.distance < 0.001f );
		if ( winding < 0 ) {
			if ( closed || intervals >= capacity ) {
				return -1;
			}
			if ( intervals == 0 && first.distance > 0.0f ) {
				out[ intervals++ ] = { 0.0f, first.distance, first.joint, first.surface, first.distance, first.normal };
			}
			winding = 0;
		}
		if ( before == 0 && winding > 0 ) {
			entry = first;
		} else if ( before > 0 && winding == 0 ) {
			const float a = entry.distance > 0.0f ? entry.distance : 0.0f;
			const float b = first.distance < length ? first.distance : length;
			if ( a < b ) {
				if ( intervals >= capacity ) {
					return -1;
				}
				const crossing_t &surface = entry.distance < 0.0f ? first : entry;
				out[ intervals ]		  = { a, b, surface.joint, surface.surface, surface.distance, surface.normal };
				++intervals;
			}
		}
	}
	if ( winding > 0 && !closed && entry.distance < length && intervals < capacity ) {
		out[ intervals++ ] = { entry.distance, length, entry.joint, entry.surface, entry.distance, entry.normal };
		return intervals;
	}
	return winding == 0 ? intervals : -1;
}

} // namespace jkx

#endif
