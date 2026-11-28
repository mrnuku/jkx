#ifndef __GAME_WEAPON_SABER_BODY_TRACE_H__
#define __GAME_WEAPON_SABER_BODY_TRACE_H__

namespace jkx {

// WP_SaberApplyDamage compares the victim's fraction strictly against the
// nearest interception. A broken guard allows the cut to carry through.
inline bool SaberDamageBeforeGuard( float bodyFraction, float guardFraction, bool intercepted, bool broken ) {
	return broken || bodyFraction < ( intercepted ? guardFraction : 1.0f );
}

struct saberBodyInterval_t {
	float enter;
	float exit;
	int	  joint;
	const char *surface;
	float		surfaceDistance;

	float ContactDistance( ) const {
		// A segment wholly inside the body has no surface crossing of its own.
		return surfaceDistance <= exit ? surfaceDistance : enter;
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
			if ( !trace( cursor, end, distance, joint, surface ) ) {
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
			crossings[ i ] = { distance, joint, direction, surface };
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
	float entry		 = 0.0f;
	int	  entryJoint = -1;
	const char *entrySurface = nullptr;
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
				out[ intervals++ ] = { 0.0f, first.distance, first.joint, first.surface, first.distance };
			}
			winding = 0;
		}
		if ( before == 0 && winding > 0 ) {
			entry	   = first.distance;
			entryJoint = first.joint;
			entrySurface = first.surface;
		} else if ( before > 0 && winding == 0 ) {
			const float a = entry > 0.0f ? entry : 0.0f;
			const float b = first.distance < length ? first.distance : length;
			if ( a < b ) {
				if ( intervals >= capacity ) {
					return -1;
				}
				out[ intervals ] = { a, b, entry < 0.0f ? first.joint : entryJoint,
									 entry < 0.0f ? first.surface : entrySurface,
									 entry < 0.0f ? first.distance : entry };
				++intervals;
			}
		}
	}
	if ( winding > 0 && !closed && entry < length && intervals < capacity ) {
		out[ intervals++ ] = { entry, length, entryJoint, entrySurface, entry };
		return intervals;
	}
	return winding == 0 ? intervals : -1;
}

} // namespace jkx

#endif
