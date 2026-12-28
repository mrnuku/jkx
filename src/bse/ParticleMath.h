// Copyright (C) 2026 DarkMatter Productions. GPL-3.0-or-later.
//
// Arithmetic the particle draw runs once or more per particle per view. Free of
// engine types so tools/tests/native/BSEParticleMathTest.cpp can hold it to the
// C library and to the scalar code it replaces.
#ifndef OPENQ4_BSE_PARTICLE_MATH_H
#define OPENQ4_BSE_PARTICLE_MATH_H

#include "EffectSchedule.h"
#include <cmath>
#include <cstddef>
#include <cstring>

#if ( defined( _MSC_VER ) && ( defined( _M_X64 ) || defined( _M_IX86 ) ) ) || defined( __SSE__ )
#include <xmmintrin.h>
#define OPENQ4_BSE_SSE 1
#endif

namespace openq4::bse {

// FxScheduler centers a cylinder on the emitter, with height along local X.
constexpr float RavenCylinderHeight( float height, float signedSample ) {
	return signedSample * 0.5f * height;
}

// FxScheduler compares the emitter origin before drawing a count. A large
// effect whose bounds reach the viewer can still be outside this range.
constexpr bool RavenInRange( float distanceSquared, float range, bool campaignOnly = false, bool arena = false,
							 int clients = 0 ) {
	// Academy's MP FxTemplate consumes the cullrange key but deliberately
	// leaves the range unset. Outcast MP still applies it.
	if ( ( campaignOnly && arena ) || range == 0.0f ) {
		return true;
	}
	// Outcast's scheduler scales the squared threshold, not the radius.
	float limit = range * range;
	if ( arena && clients >= 8 ) {
		limit *= 8.0f / clients;
	}
	return distanceSquared <= limit;
}

// A snapshot can cover several presentation frames. A due primitive
// needs one delivery on the first frame that reaches its own clock.
constexpr bool ServiceBetweenSnapshots( bool raven, bool expired, float presentation, float start ) {
	return raven && !expired && BirthDue( presentation, start );
}

// CFxScheduler queues even zero-delay particles for bolts and portal views.
constexpr bool ScheduleRavenBirth( int delay, float start, bool bolt, int viewID ) {
	return delay > 0 || start >= 0.001f || bolt || viewID == -1;
}

// CFxScheduler plays sounds in the sky scene at the listener. Ordinary
// first-person surfaces have a positive view ID and remain positional.
constexpr bool RavenPortalSound( bool ravenPulse, int viewID ) {
	return ravenPulse && viewID == -1;
}

enum class soundPlacement_t {
	Bound,
	AtBirth,
	Recorded
};

// Raven world FX use ENTITYNUM_NONE. Only explicitly converted one-shots
// detach. The sound world replays its own emitter commands during a demo.
constexpr soundPlacement_t SoundPlacement( bool pulse, bool looping, bool readingDemo ) {
	if ( !pulse || looping ) {
		return soundPlacement_t::Bound;
	}
	return readingDemo ? soundPlacement_t::Recorded : soundPlacement_t::AtBirth;
}

// CMediaHandles::GetHandle draws an inclusive integer even for a
// singleton. Give StartSound the midpoint of that entry's diversity bin.
constexpr float RavenSoundDiversity( int entries, int ( *draw )( int, int ) ) {
	return entries > 0 ? ( draw( 0, entries - 1 ) + 0.5f ) / entries : 0.0f;
}

// Stopping an owner cancels pending births, including delayed sounds.
// Already dispatched world one-shots finish on their own emitters.
constexpr bool CanDispatchSegment( bool expired, bool stopped ) {
	return !expired && !stopped;
}

constexpr bool RavenSpriteVisible( float forward, float distanceSquared, float nearSquared ) {
	return forward >= 0.0f && distanceSquared >= nearSquared;
}

// RunnerRing bakes the largest radius into the mesh for conservative bounds.
constexpr bool ValidCylinder( float start, float end, float nearSquared ) {
	return start > 0 && start <= 1 && end > 0 && end <= 1 && nearSquared >= 0 && nearSquared <= 65536;
}

// RB_SurfaceCylinder adjusts midpoint distance for zoom before truncating
// the budget. Raven kept eight sides to hide the jump at long distances.
constexpr int RavenCylinderSides( bool arena, float distance, float fovX ) {
	const int	maximum = arena ? 32 : 40;
	const float detail	= 1.0f - distance * ( fovX / 90.0f ) / ( arena ? 1024.0f : 2048.0f );
	const int	sides	= int( maximum * detail );
	return sides < 8 ? 8 : sides > maximum ? maximum : sides;
}

// CCylinder::Draw projects the endpoint along axis[0]. A free ring keeps
// its birth direction as the effect owner turns, so scale each local basis
// vector before transforming the ring into the current effect space.
template<typename Basis> constexpr void ScaleCylinderAxes( Basis &axis, const float *size ) {
	// Raven samples length and radius independently. A box spawn must
	// reuse that same radius on both sides of the circular cross-section.
	for ( int i = 0; i < 3; ++i ) {
		for ( int j = 0; j < 3; ++j ) {
			axis[ i ][ j ] *= size[ i == 0 ? 0 : 1 ];
		}
	}
}

// Only Academy MP forwards org2fromTrace to FX_AddCylinder. Both SP
// schedulers leave the authored length envelope in charge.
template<typename Trace>
constexpr float CylinderTraceLength( bool multiplayer, int time, int &stamp, float previous, Trace trace ) {
	if ( !multiplayer ) {
		return -1.0f;
	}
	if ( stamp == time && previous >= 0.0f ) {
		return previous;
	}
	stamp = time;
	return trace( 16384.0f );
}

// CCylinder::UpdateSize2 modulates the start weight, leaving the far ring
// alone. A second render view must reuse the sample from this update.
template<typename Draw>
constexpr float CylinderNearScale( float start, float end, int time, int &stamp, float previous, Draw draw ) {
	if ( start == end ) {
		return start;
	}
	if ( time == stamp ) {
		return previous;
	}
	stamp			   = time;
	const float weight = draw( 0.0f, 1.0f );
	return start * weight + end * ( 1.0f - weight );
}

// SP CTail checks only the head. CLine and CElectricity survive as long
// as either endpoint is in front, even while the head is behind the view.
constexpr bool RavenSpanVisibleSP( float head, float end, bool tail ) {
	return head >= 0.0f || ( !tail && end >= 0.0f );
}

// FxScheduler samples a total count once, then schedules each primitive in
// integer milliseconds. Even distribution starts at zero and excludes the end.
constexpr int RavenBurstCount( float sample, bool ranged ) {
	return static_cast<int>( ranged ? sample + 0.5f : sample );
}

// Academy's arena scheduler uses Round even on fixed counts. Its quality
// setting only reduces wide ranges, retaining one guaranteed primitive.
constexpr int RavenScheduledCount( float sample, float low, float high, bool academyArena, float scale ) {
	if ( !academyArena ) {
		return RavenBurstCount( sample, low != high );
	}
	if ( high - low > 1.0f || low - high > 1.0f ) {
		sample *= scale <= 0.0f ? 0.0f : scale < 1.0f ? scale : 1.0f;
	}
	const int count = static_cast<int>( sample + 0.5f );
	return low >= 1.0f && count < 1 ? 1 : count;
}

// FxScheduler samples spawn counts and delays in primitive order.
// A fixed range leaves the next primitive's choice untouched.
constexpr float RavenRange( float low, float high, float ( *draw )( float, float ) ) {
	return low == high ? low : draw( low, high );
}

constexpr bool RavenPulse( float low, float high, float ( *draw )( float, float ), bool academyArena = false ) {
	// Each sound or single child pulse has count in [0,1], outside the scalable range.
	return RavenScheduledCount( RavenRange( low, high, draw ), low, high, academyArena, 1.0f ) != 0;
}

// Keep a relative gap so advancing a prewarmed segment moves both births.
// Zero is a second birth due in the same frame, not an expired child.
constexpr float RavenChildGap( float first, float second ) {
	return second < first ? first - second : second - first;
}

// CFxScheduler passes GetVal to integer killTime and CameraShake time
// parameters. Convert the authored endpoints back to milliseconds *before*
// sampling. A fixed lifetime consumes no random draw.
inline float RavenClockSeconds( float low, float high, float ( *draw )( float, float ) ) {
	const float first = std::round( low * 1000.0f );
	const float last  = std::round( high * 1000.0f );
	return std::trunc( RavenRange( first, last, draw ) ) * 0.001f;
}

// The same truncation applies when queuing a delayed sound or child.
inline float RavenSoundDelay( float low, float high, float ( *draw )( float, float ) ) {
	return RavenClockSeconds( low, high, draw );
}

constexpr int RavenDelayMsec( int span, int index, int count, bool even, float random ) {
	return span > 0 && count > 0 ? static_cast<int>( even ? index * ( float( span ) / count ) : span * random ) : 0;
}

// FxScheduler::CreateEffect advances velocity first. Its position estimate
// deliberately uses that updated velocity in BOTH terms in all four games.
constexpr void RavenLateMotion( float &position, float &velocity, float acceleration, int lateMsec ) {
	if ( lateMsec > 0 ) {
		const float elapsed	   = lateMsec * 0.001f;
		const float halfSquare = elapsed * elapsed * 0.5f;
		velocity += elapsed * acceleration;
		position = position + elapsed * velocity + halfSquare * velocity;
	}
}

// Raven chooses media at birth. A single shader must not consume a draw.
template<typename Draw> constexpr int ParticleMaterialIndex( int choices, Draw draw ) {
	return choices > 1 ? draw( 0, choices - 1 ) : 0;
}

// A second positive rate gives particles a choice of two additive
// sequences. Zero selects the single alpha sequence which holds its last
// frame. The single additive sequence still fades to black.
constexpr int RAVEN_SINGLE_ADDITIVE = -1;

constexpr int RavenSheetMaterials( int frames, int secondRate ) {
	return frames * ( secondRate > 0 ? 2 : 1 );
}

// Two adjacent oneshotanimmap stages use complementary sawtooth waves.
// The last frame blends to black, never back to the first image.
struct RavenSheetSample {
	int			  first;
	int			  next;
	unsigned char weight;
};

constexpr RavenSheetSample SampleRavenSheet( int slot, int frames, int rate, float elapsed, bool alpha = false ) {
	const float phase = elapsed * rate;
	// Both one-shot passes hold the same terminal frame after the final
	// transition. Additive droid sheets end in black and can be dropped.
	if ( alpha && phase >= frames - 1 ) {
		return { frames - 1, -1, 0 };
	}
	if ( !( phase >= 0 && phase < frames ) ) {
		return { -1, -1, 0 };
	}
	const int frame = static_cast<int>( phase );
	const int first = slot * frames + frame;
	return { first, frame + 1 < frames ? first + 1 : -1,
			 static_cast<unsigned char>( ( phase - frame ) * 255.0f + 0.5f ) };
}

enum ImpactRule : unsigned char {
	IMPACT_NATIVE,
	IMPACT_CAMPAIGN,
	IMPACT_SOLID,
	IMPACT_DECAY,
	IMPACT_PROBE,
	IMPACT_PROBE_SOLID,
	IMPACT_ACADEMY_PROBE,
	IMPACT_ACADEMY_CAMPAIGN
};

// CParticle::UpdateOrigin uses an endpoint contents test for inexpensive
// collisions. Academy MP does not run that branch at all.
constexpr bool SkipImpact( ImpactRule rule, bool arena ) {
	return rule == IMPACT_ACADEMY_PROBE && arena;
}

constexpr bool ProbeImpact( ImpactRule rule, bool expensive ) {
	return rule == IMPACT_PROBE || rule == IMPACT_PROBE_SOLID || rule == IMPACT_ACADEMY_PROBE ||
		   ( rule == IMPACT_ACADEMY_CAMPAIGN && !expensive );
}

// Academy MP uses the previous elasticity for this bounce and halves it
// for the next one. Its rest test uses the full velocity, even on walls.
constexpr float BounceElasticity( ImpactRule rule, float &elasticity ) {
	const float applied = elasticity;
	if ( rule == IMPACT_DECAY ) {
		elasticity *= 0.5f;
	}
	return applied;
}

// CParticle::UpdateOrigin tests world Z after reflection and restitution,
// ignoring lateral speed. Even a shallow upward slope can stop a spark.
constexpr bool RestAfterImpactSP( float normalZ, float velocityZ ) {
	return normalZ > 0.0f && velocityZ < 4.0f;
}

constexpr bool RestAfterImpact( ImpactRule rule, float normalZ, float velocityZ, float speedSquared ) {
	return rule == IMPACT_DECAY ? speedSquared < 100.0f : RestAfterImpactSP( normalZ, velocityZ );
}

// A physics frame has already applied the full velocity update. Raven adds
// a further fraction of the frame's acceleration before reflecting it.
constexpr float ImpactAccelerationStepSP( float seconds, float fraction ) {
	return seconds * fraction;
}

// FX_Add compares strictly against killTime, so the final frame can
// still hit a surface. An earlier impact removal does not run deathFX.
constexpr bool RavenExpired( float now, float deadline ) {
	return now > deadline;
}

// Keep the cached head, individual retirement and final light submission
// on the same clock. Native BSE still retires a little before the endpoint.
constexpr bool ParticleExpired( float now, float deadline, float epsilon, bool raven ) {
	return raven ? RavenExpired( now, deadline ) : now >= deadline - epsilon;
}

constexpr bool RavenVisible( float now, float birth, float deadline ) {
	return now >= birth && !RavenExpired( now, deadline );
}

// CEmitter accumulates angular velocity in degrees per 100 ms. Resting
// debris slows once per presentation step, independent of the number of views.
constexpr float EmitterSpinStep( float &rate, int elapsed, bool stopped, float damping ) {
	if ( elapsed <= 0 ) {
		return 0.0f;
	}
	if ( stopped ) {
		rate *= damping;
	}
	return ( elapsed * 0.01f ) * rate;
}

constexpr bool RavenTrailDue( float distanceSquared, float density ) {
	return distanceSquared >= density * density;
}

// Keep CEmitter's old time on the integer FX clock. Accumulating 8 or
// 12 milliseconds in absolute float seconds can skip an inclusive sample.
struct RavenTrailClock {
	int	  last		  = 0;
	float motionStart = 0.0f;

	constexpr int Elapsed( int now, float trajectory, bool active ) {
		if ( !active || trajectory != motionStart || now < last ) {
			// A bounce starts a new native motion segment. Do not spend the
			// old segment's unconsumed distance on the reflected trajectory.
			motionStart = trajectory;
			last		= now;
			return -1;
		}
		return now - last;
	}
};

template<typename Draw> constexpr float RavenTrailStep( bool academyArena, float density, float variance, Draw &draw ) {
	// Academy MP uses flrand directly. The other three versions multiply
	// crandom by variance. A constant step still advances the random stream.
	return density + ( academyArena ? draw( -variance, variance ) : draw( -1.0f, 1.0f ) * variance );
}

// CEmitter::Draw picks once per presentation, then again before each
// child is issued. A negative step is squared, never clamped to zero.
template<typename Draw, typename Sample, typename Emit>
constexpr int RavenTrailSamples( bool arena, int elapsed, float density, float variance, Draw draw, Sample sample,
								 Emit emit, bool academyArena = false ) {
	const int rate = arena ? 12 : 8;
	float	  step = RavenTrailStep( academyArena, density, variance, draw );
	int		  last = 0;
	int		  dif  = 0;
	// Raven's first prediction is one step ahead at the old timestamp.
	// Limit catch-up for a stalled frame just as for other BSE trails.
	for ( int t = 0; t <= elapsed && t < 256 * rate; t += rate ) {
		dif += rate;
		const float distanceSquared = sample( dif );
		if ( distanceSquared < 0 ) {
			break;
		}
		if ( RavenTrailDue( distanceSquared, step ) ) {
			step = RavenTrailStep( academyArena, density, variance, draw );
			emit( );
			dif	 = 0;
			last = t;
		}
	}
	return last;
}

// A missing directive leaves the native envelope active. An explicit
// zero holds the start value, even if the EFX also gives an end value.
struct SpriteCurve {
	int	  flags	  = -1;
	float minimum = 0.0f;
	float maximum = 0.0f;

	bool operator!=( const SpriteCurve &other ) const {
		return flags != other.flags || minimum != other.minimum || maximum != other.maximum;
	}

	static constexpr int CLAMP_BEFORE_FADE = 32;

	bool Valid( bool rgb = false ) const {
		const int shape = flags & ~( 16 | ( rgb ? CLAMP_BEFORE_FADE : 0 ) );
		return ( ( shape >= 0 && shape <= 5 ) || shape == 8 || shape == 9 ) && std::isfinite( minimum ) &&
			   std::isfinite( maximum ) && minimum <= maximum;
	}

	bool Randomized( ) const {
		return flags >= 0 && ( flags & 16 ) != 0;
	}

	float Sample( float fraction ) const {
		return minimum + fraction * ( maximum - minimum );
	}

	// CParticle::UpdateAlpha and UpdateSize weight the start endpoint.
	// Nonlinear waits for the breakpoint, clamp finishes there. Linear
	// averages with either of those but multiplies the cosine wave.
	float StartWeight( float age, float elapsed, float parameter ) const {
		const float t	   = age < 0.0f ? 0.0f : age > 1.0f ? 1.0f : age;
		const float linear = ( flags & 1 ) ? 1.0f - t : 1.0f;
		if ( flags & 8 ) {
			return linear * std::cos( elapsed * parameter * 3.14159265358979323846f );
		}
		const float point = parameter * 0.01f;
		float		weight;
		if ( flags & 2 ) {
			weight = t > point ? 1.0f - ( t - point ) / ( 1.0f - point ) : 1.0f;
		} else if ( flags & 4 ) {
			weight = t < point ? ( point - t ) / point : 0.0f;
		} else {
			return linear;
		}
		return ( flags & 1 ) ? ( linear + weight ) * 0.5f : weight;
	}
};

// CLight and CTail both interpolate raw values. In particular a light's
// colour is not quantized to the vertex colour range.
constexpr float EffectValue( float start, float end, float weight ) {
	return start * weight + end * ( 1.0f - weight );
}

// The converter supplies a shared curve only when both rim envelopes
// agree or one rim stays fixed. Length retains its own timing. A wave
// can overshoot its endpoint and signed radii reverse the shell's seam.
constexpr void CylinderDimensions( float *size, const float *start, const float *end, float lengthWeight,
								   float rimWeight ) {
	size[ 0 ] = EffectValue( start[ 0 ], end[ 0 ], lengthWeight );
	size[ 1 ] = EffectValue( start[ 1 ], end[ 1 ], rimWeight );
	size[ 2 ] = EffectValue( start[ 2 ], end[ 2 ], rimWeight );
}

// Keep the last moving interval through pause. The bolted CTail path
// constructs its old point three milliseconds behind the current one.
constexpr int TailStep( int previous, int elapsed, bool relative ) {
	return relative ? 3 : elapsed > 0 ? elapsed : previous;
}

// Preserve the incoming sample through all contacts and views of one tick.
struct TailRestart {
	int stamp = -1;

	constexpr bool Capture( int now ) {
		if ( stamp == now ) {
			return false;
		}
		stamp = now;
		return true;
	}

	constexpr bool Use( int now, bool relative ) const {
		return !relative && stamp >= 0 && stamp == now;
	}
};

// Render views at the same presentation time share one local random
// sequence. Neither a pause nor a portal advances another emitter's RNG.
constexpr unsigned int SpriteCurveSeed( unsigned int spawnSeed, int time ) {
	return spawnSeed ^ ( static_cast<unsigned int>( time ) * 0x9e3779b9u );
}

// The PC clients truncate an explicit alpha channel. Academy MP additionally
// packs RGB to bytes before UpdateAlpha and uses an eight-bit shift for the
// additive modulation. Even full white at full opacity therefore becomes 254.
constexpr int RavenAlphaByte( float alpha ) {
	return alpha >= 1.0f ? 255 : alpha > 0.0f ? int( alpha * 255.0f ) : 0;
}

constexpr int SpriteChannelJK3MP( float value, int alpha, bool additive ) {
	// VectorToInt used the default nearest-even integer conversion.
	const float scaled	 = value >= 1.0f ? 255.0f : value > 0.0f ? value * 255.0f : 0.0f;
	const int	low		 = int( scaled );
	const float fraction = scaled - low;
	const int	channel	 = low + ( fraction > 0.5f || ( fraction == 0.5f && ( low & 1 ) ) ? 1 : 0 );
	return additive ? ( channel * alpha ) >> 8 : channel;
}

// CParticle::UpdateRGB modulates one start weight for all three channels.
// Academy MP packs color before UpdateAlpha. The other three paths
// multiply by the additive fade first. A wave can exceed both endpoints.
inline void SpriteRGB( const float *start, const float *end, float weight, float scale, float fade, bool clampFirst,
					   float *color ) {
	weight *= scale;
	for ( int i = 0; i < 3; ++i ) {
		float value = start[ i ] * weight + end[ i ] * ( 1.0f - weight );
		if ( !clampFirst ) {
			value *= fade;
		}
		value	   = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
		color[ i ] = clampFirst ? value * fade : value;
	}
}

inline void SampleTint( float *dest, const float *low, const float *high, float fraction ) {
	for ( int channel = 0; channel < 3; ++channel ) {
		dest[ channel ] = low[ channel ] + fraction * ( high[ channel ] - low[ channel ] );
	}
}

constexpr float SpriteAlpha( float start, float end, float weight, float scale = 1.0f ) {
	const float value = start * weight + end * ( 1.0f - weight );
	// Alpha randomizes the clamped result. Size randomizes the weight.
	return scale * ( value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value );
}

// Raven sprite rates are degrees per 100 ms. Only Academy MP damps the
// rate, after the visible step. Separate views can share one sample.
// The campaign near cutoff is fixed. Arena FX supplies its own cutoff.
constexpr bool QuadVisible( float forward, float distanceSquared, bool multiplayer, float arenaNearSquared ) {
	return forward >= 0.0f && distanceSquared >= ( multiplayer ? arenaNearSquared : 24.0f * 24.0f );
}

// Academy shares the vehicle weapon graph. g_weapon uses a world flash,
// cg_event uses a moving relative effect at the muzzle instead.
constexpr bool QuadFollowsBolt( bool vehicleMuzzle, bool arena, bool locked ) {
	return vehicleMuzzle ? arena : locked;
}

// Pitch, yaw and roll from the bolt's origin2 have already oriented this
// plane. Texture spin now rotates only the two half-extents.
template<class Vector>
constexpr void QuadExtents( const Vector &left, const Vector &up, float sine, float cosine, float radius,
							Vector &horizontal, Vector &vertical ) {
	horizontal = ( left * cosine - up * sine ) * radius;
	vertical   = ( up * cosine + left * sine ) * radius;
}

struct SpriteRotation {
	float degrees = 0.0f;
	float rate	  = 0.0f;
	int	  sample  = -1;

	void Advance( int time, int frameMsec, bool decay, float forward, float distanceSquared, float nearSquared ) {
		if ( time <= sample || frameMsec <= 0 || forward < 0.0f || distanceSquared < nearSquared ) {
			return;
		}
		sample = time;
		degrees += frameMsec * 0.01f * rate;
		if ( decay ) {
			rate *= 1.0f - frameMsec * 0.0007f;
		}
	}
};

// The particle position remains the physics sample. Only the rendered
// endpoint moves behind it when a line is authored as a tail.
constexpr float GeneratedLineLength( float magnitude, bool trailing ) {
	return trailing ? -magnitude : magnitude;
}

// CFxScheduler::CreateEffect reads org2 relative to the emitter. A traced
// endpoint instead starts at the sampled org and adds any authored offset
// before tracing so a deflected ray strikes the correct surface.
constexpr float RavenSpan( bool trace, int axis, float origin, float origin2 ) {
	return trace ? origin2 + ( axis == 0 ? 131072.0f : 0.0f ) : origin2 - origin;
}

// RB_SurfaceElectricity uses elapsed lifetime in Outcast and both maintained
// OpenJK campaigns. Academy's original 0..5 ms random offset was superseded.
constexpr float BoltGrowth( float age, float inverseDuration ) {
	const float fraction = age * inverseDuration;
	return fraction < 0.0f ? 0.0f : fraction > 1.0f ? 1.0f : fraction;
}

constexpr float BoltRadiusScale( float fraction ) {
	return 1.0f - fraction * fraction;
}

// DoBoltSeg stretches the last full step to the tip. A bolt shorter
// than one step draws nothing, including during the growth interval.
constexpr float BoltFraction( int distance, float length, int step = 16 ) {
	return distance + step > length ? 1.0f : distance / length;
}

constexpr int MAX_BOLT_BRANCHES = 3;

// Q_random advances only the electricity entity's coarse frame stream.
// Fine subdivision must not move fork decisions or the following segment.
constexpr float BoltDraw( unsigned int &seed ) {
	seed = 69069u * seed + 1u;
	return float( seed & 0xffffu ) / 65536.0f;
}

constexpr float BoltOffset( unsigned int &seed ) {
	return 2.0f * BoltDraw( seed ) - 1.0f;
}

constexpr float BoltShapeOffset( bool arena, float draw ) {
	return arena ? 0.07f + draw * 0.025f : 0.08f + draw * 0.02f;
}

constexpr int BoltQuads( int step ) {
	return step == 20 ? 3 : 9;
}

constexpr bool BoltBranches( int remaining, float fraction, float draw ) {
	return remaining > 0 && draw > 0.93f && 1.0f - fraction > 0.8f;
}

// Angles at or past this many radians go to the C library: the three-part
// reduction below keeps its precision only while the octant count is small.
constexpr float SIN_COS_KERNEL_LIMIT = 8192.0f;

/*
Sine and cosine of one angle from a shared range reduction (the Cephes
single-precision kernels). Within 2 units in the last place of sinf and cosf;
about half the cost of the two library calls.
*/
inline void SinCos( float a, float &s, float &c ) {
	const float x = std::fabs( a );
	if ( !( x < SIN_COS_KERNEL_LIMIT ) ) {
		s = std::sin( a );
		c = std::cos( a );
		return;
	}

	// the octant, rounded up to even so the remainder lies within pi/4 of zero
	int j = static_cast<int>( x * 1.27323954473516f );
	j = ( j + 1 ) & ~1;
	const float y = static_cast<float>( j );
	// pi/4 in three parts, so the subtraction keeps its low bits
	const float r = ( ( x - y * 0.78515625f ) - y * 2.4187564849853515625e-4f ) - y * 3.77489497744594108e-8f;
	const float z = r * r;

	const float sinPoly = ( ( -1.9515295891e-4f * z + 8.3321608736e-3f ) * z - 1.6666654611e-1f ) * z * r + r;
	const float cosPoly = ( ( 2.443315711809948e-5f * z - 1.388731625493765e-3f ) * z + 4.166664568298827e-2f ) * z * z - 0.5f * z + 1.0f;

	// j is 0, 2, 4 or 6 (mod 8): quarter turns
	float sinValue, cosValue;
	if ( j & 2 ) {
		sinValue = cosPoly;
		cosValue = -sinPoly;
	}
	else {
		sinValue = sinPoly;
		cosValue = cosPoly;
	}
	if ( j & 4 ) {
		sinValue = -sinValue;
		cosValue = -cosValue;
	}
	s = ( a < 0.0f ) ? -sinValue : sinValue;
	c = cosValue;
}

/*
The low byte of lrintf( x ): round to nearest, ties to even, in the default
rounding mode. Visual C++ reaches the conversion through two library calls; this
is the instruction itself. Out of long's range the two differ (0 and
0x80000000), but not in the low byte.
*/
inline unsigned char RoundToByte( float x ) {
#if defined( _MSC_VER ) && defined( OPENQ4_BSE_SSE )
	return static_cast<unsigned char>( _mm_cvtss_si32( _mm_set_ss( x ) ) );
#else
	return static_cast<unsigned char>( std::lrint( x ) );
#endif
}

/*
Bounds of count positions, three floats each, strideBytes apart. mins and maxs
come in holding the empty bounds and are tightened exactly as
"if ( p < min ) min = p; if ( p > max ) max = p;" would, operand for operand, so
a position that is not a number leaves them alone. Each position must be
followed by at least four more readable bytes (in a vertex, its next member).
*/
inline void BoundPositions( const float *positions, std::size_t strideBytes, int count, float mins[3], float maxs[3] ) {
	const unsigned char *cursor = reinterpret_cast<const unsigned char *>( positions );
#if defined( OPENQ4_BSE_SSE )
	if ( count <= 0 ) {
		return;
	}
	__m128 lo = _mm_set_ps( 0.0f, mins[2], mins[1], mins[0] );
	__m128 hi = _mm_set_ps( 0.0f, maxs[2], maxs[1], maxs[0] );
	for ( int i = 0; i < count; ++i, cursor += strideBytes ) {
		// the fourth lane holds whatever follows the position and is never stored
		const __m128 v = _mm_loadu_ps( reinterpret_cast<const float *>( cursor ) );
		lo = _mm_min_ps( v, lo );
		hi = _mm_max_ps( v, hi );
	}
	float out[4];
	_mm_storeu_ps( out, lo );
	mins[0] = out[0]; mins[1] = out[1]; mins[2] = out[2];
	_mm_storeu_ps( out, hi );
	maxs[0] = out[0]; maxs[1] = out[1]; maxs[2] = out[2];
#else
	for ( int i = 0; i < count; ++i, cursor += strideBytes ) {
		float p[3];
		std::memcpy( p, cursor, sizeof( p ) );
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( p[axis] < mins[axis] ) {
				mins[axis] = p[axis];
			}
			if ( p[axis] > maxs[axis] ) {
				maxs[axis] = p[axis];
			}
		}
	}
#endif
}

}
#endif
