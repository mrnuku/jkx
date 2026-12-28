// Copyright (C) 2026 JKX
#include "src/bse/ParticleMath.h"
#include "src/game/client/EffectLifetime.h"
#include "src/bse/CameraShake.h"
#include "src/game/jkx/weapon/Terminal.h"
#include "src/game/jkx/jk3sp/ai/Spotlight.h"

static_assert( jkx::RocketSpotlightRadius( 0 ) == 128 );
static_assert( jkx::RocketSpotlightRadius( 513.5f ) == 513.5f );
static_assert( jkx::RocketSpotlightRadius( 2048 ) == 1024 );

static_assert( openq4::EffectStartMsec( 234, true, true ) == 235 );
static_assert( openq4::EffectStartMsec( -1, true, true ) == -1 );
static_assert( openq4::EffectStartMsec( 234, false, true ) == 234 );
static_assert( openq4::EffectStartMsec( 234, true, false ) == 234 );
static_assert( openq4::bse::ScheduleRavenBirth( 0, 0, true, 0 ) );
static_assert( openq4::bse::ScheduleRavenBirth( 0, 0, false, -1 ) );
static_assert( !openq4::bse::ScheduleRavenBirth( 0, 0, false, 0 ) );
// Academy kick_impact shares the same final smoke burst with its silent
// variant. Side rings sample the count range once before the burst starts.
static_assert( openq4::bse::RavenDelayMsec( 200, 7, 8, true, 0 ) == 175 );
static_assert( openq4::bse::RavenScheduledCount( 15.6f, 15, 16, false, 1 ) == 16 );
static_assert( openq4::bse::RavenScheduledCount( 15.4f, 15, 16, false, 1 ) == 15 );
static_assert( openq4::bse::RavenDelayMsec( 120, 0, 1, false, .75f ) == 90 );
// One ignition distributes all three material choices over a single
// 300 ms burst. Damage continues even after its last scheduled birth.
static_assert( openq4::bse::RavenDelayMsec( 300, 0, 30, true, 0 ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 300, 29, 30, true, 0 ) == 290 );
static_assert( openq4::bse::RavenDelayMsec( 300, 7, 8, true, 0 ) == 262 );
// explosion1 distributes eight dust particles across the 250..500 ms
// span. steam_jet's six-particle head flare likewise omits the endpoint.
static_assert( openq4::bse::RavenDelayMsec( 500 - 250, 7, 8, true, 0 ) == 218 );
static_assert( openq4::bse::RavenDelayMsec( 400, 5, 6, true, 0 ) == 333 );
static_assert( openq4::bse::RavenDelayMsec( 500, 3, 5, false, .5f ) == 250 );

static_assert( openq4::bse::RavenCylinderHeight( 10, -1 ) == -5 );
static_assert( openq4::bse::RavenCylinderHeight( 10, 1 ) == 5 );
static_assert( openq4::bse::RavenCylinderHeight( 0, .75f ) == 0 );
// red_cyc runs both shield rings at birth despite a 500 ms interval.
// Each beam's endpoint shares its transverse coordinates with the base.
static_assert( openq4::bse::RavenDelayMsec( 500, 0, 1, true, .9f ) == 0 );
static_assert( openq4::bse::RavenSpan( false, 0, -20, 416 ) == 436 );
static_assert( openq4::bse::RavenSpan( false, 1, -160, -160 ) == 0 );
// The mini beam starts behind its emitter, while Kejim lightning adds
// the lateral deflection before tracing. Academy's short bolts instead
// sample their two endpoints from independent emitter-relative boxes.
static_assert( openq4::bse::RavenSpan( true, 0, -2, 0 ) == 131072 );
static_assert( openq4::bse::RavenSpan( true, 1, 4, -12000 ) == -12000 );
static_assert( openq4::bse::RavenSpan( false, 0, -5, 80 ) == 85 );
static_assert( openq4::bse::RavenSpan( false, 2, 5, -20 ) == -25 );
static_assert( openq4::bse::RavenCylinderSides( false, 0, 90 ) == 40 );
static_assert( openq4::bse::RavenCylinderSides( true, 0, 90 ) == 32 );
static_assert( openq4::bse::RavenCylinderSides( false, 1024, 90 ) == 20 );
static_assert( openq4::bse::RavenCylinderSides( true, 1024, 90 ) == 8 );
static_assert( openq4::bse::RavenCylinderSides( true, 1024, 45 ) == 16 );

// The Artus spotlight keeps its four-unit lens fixed. Only the far
// radius is sampled over 90..91, independently of the 800-unit length.
constexpr bool OutcastSpotlightDimensions( ) {
	float		size[ 3 ]	= { };
	const float sample[ 3 ] = { 800, 90.0f / 91.0f, 1 };
	const float end[ 3 ]	= { 1, 1, 1 };
	openq4::bse::CylinderDimensions( size, sample, end, 1, 1 );
	return size[ 0 ] == 800 && size[ 1 ] * 91 == 90 && size[ 2 ] * 4 == 4;
}

static_assert( OutcastSpotlightDimensions( ) );
// Death Star rolls the plasma width independently from its cylinder.
static_assert( openq4::bse::EffectValue( 8, 4, .25f ) == 5 );
static_assert( openq4::bse::EffectValue( 90, 100, .75f ) == 92.5f );
static_assert( [] {
	float		size[ 3 ] = { };
	const float start[] = { 230, 214, 144 }, end[] = { 250, 216, 144 };
	openq4::bse::CylinderDimensions( size, start, end, -1, 0.5f );
	if ( size[ 0 ] != 270 || size[ 1 ] != 215 || size[ 2 ] != 144 ) {
		return false;
	}
	const float shock[] = { 14, 30, 120 }, expanded[] = { 28, 240, 500 };
	openq4::bse::CylinderDimensions( size, shock, expanded, 0.5f, 0.75f );
	if ( size[ 0 ] != 21 || size[ 1 ] != 82.5f || size[ 2 ] != 215 ) {
		return false;
	}
	const float reversed[] = { 480, -100, -80 };
	openq4::bse::CylinderDimensions( size, reversed, end, 1, 1 );
	return size[ 0 ] == 480 && size[ 1 ] == -100 && size[ 2 ] == -80;
}( ) );
static_assert( openq4::bse::SampleRavenSheet( 1, 7, 6, 1.0f ).first == 13 );
static_assert( openq4::bse::SampleRavenSheet( 1, 7, 6, 1.0f ).next == -1 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 7, 1.0f ).first == -1 );
// Outcast huge_explosion reverses the order of the two one-shot lists.
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 6, 1.0f ).first == 6 );
static_assert( openq4::bse::SampleRavenSheet( 1, 7, 7, 1.0f ).first == -1 );
// Academy powerbolt drops the narrow core before its outer glow.
static_assert( !openq4::bse::RavenInRange( 501 * 501, 500, true ) &&
			   openq4::bse::RavenInRange( 501 * 501, 1900, true ) );

constexpr bool BowcasterConeXL( ) {
	float		basis[ 3 ][ 3 ] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	const float size[]			= { 2.25f, 7.75f, 1 };
	openq4::bse::ScaleCylinderAxes( basis, size );
	return basis[ 0 ][ 0 ] == 2.25f && basis[ 1 ][ 1 ] == 7.75f && basis[ 2 ][ 2 ] == 7.75f;
}

static_assert( BowcasterConeXL( ) );

// misc/genrings randomizes the complete fade, including the terminal sample.
static_assert( openq4::bse::SpriteAlpha( 1, .75f, .5f, .5f ) == .4375f );
static_assert( openq4::bse::SpriteAlpha( 1, .75f, 0, .5f ) == .375f );

static_assert( openq4::bse::SkipImpact( openq4::bse::IMPACT_ACADEMY_PROBE, true ) );
static_assert( !openq4::bse::SkipImpact( openq4::bse::IMPACT_ACADEMY_PROBE, false ) );
static_assert( !openq4::bse::SkipImpact( openq4::bse::IMPACT_PROBE_SOLID, true ) );
static_assert( openq4::bse::ProbeImpact( openq4::bse::IMPACT_PROBE_SOLID, true ) );
static_assert( openq4::bse::ProbeImpact( openq4::bse::IMPACT_PROBE, true ) );
static_assert( openq4::bse::ProbeImpact( openq4::bse::IMPACT_ACADEMY_CAMPAIGN, false ) );
static_assert( !openq4::bse::ProbeImpact( openq4::bse::IMPACT_ACADEMY_CAMPAIGN, true ) );
static_assert( !openq4::bse::ProbeImpact( openq4::bse::IMPACT_DECAY, false ) );

static_assert( jkx::PlayDetonationGraph( true, false, false ) );
static_assert( jkx::PlayDetonationGraph( true, false, true ) );
static_assert( jkx::PlayDetonationGraph( true, true, true ) );
static_assert( !jkx::PlayDetonationGraph( true, true, false ) );
static_assert( jkx::PlayDetonationGraph( false, true, false ) );

static_assert( openq4::bse::NativeShakeSlot( -1, 4, 0 ) == 4 );
static_assert( openq4::bse::NativeShakeSlot( 4, 5, 0 ) == -2 );
static_assert( openq4::bse::NativeShakeSlot( -2, 6, 0 ) == -2 );
static_assert( openq4::bse::NativeShakeSlot( -1, 0, 300 ) == -2 );
static_assert( openq4::bse::CameraShakeAmplitude( 4, 400, 200 ) == 2 );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 150, 151 ) < 0 );
#include "src/game/jkx/weapon/ThermalCylinder.h"
static_assert( jkx::CylinderRim( false, -15, 1.5f, 2 ).radius == 2 );
static_assert( jkx::CylinderRim( false, -15, 1.5f, 2 ).t == 1 );
static_assert( jkx::CylinderRim( true, -15, 1.5f, 2 ).radius == 1.5f );
static_assert( jkx::CylinderRim( true, -15, 1.5f, 2 ).offset == -15 );
static_assert( jkx::CylinderRim( true, -15, 1.5f, 2 ).t == 0 );
static_assert( openq4::bse::RavenCylinderSides( false, 2048, 45 ) == jkx::ThermalSides( false, 2048, 45 ) );
#include "src/game/jkx/gamesys/Optics.h"
#include "src/game/jkx/common/gamesys/EffectFlash.h"
#include "src/game/jkx/sp/vehicle/WalkerDriver.h"

// The legacy side alternate has no per-primitive 400-unit echo cull.
static_assert( jkx::WalkerBarrelSP( true, true ) == 4 && jkx::WalkerBarrelSP( true, false ) == 3 );
static_assert( jkx::FlashEcho( true, 500 * 500, .5f ) && !jkx::FlashEcho( false, 500 * 500, .5f ) );
static_assert( jkx::FlashScale( 500.f, 1.f ) > 0 && jkx::FlashScale( 500.f, .4f ) == 0 );

static_assert( jkx::ToggleOpticsSP( true, false, true, false ) );
static_assert( !jkx::ToggleOpticsSP( false, false, true, false ) );
static_assert( jkx::ToggleOpticsSP( false, true, true, false ) );
static_assert( !jkx::ToggleOpticsSP( true, false, true, true ) );
static_assert( !jkx::ToggleOpticsSP( false, true, true, true ) );
static_assert( jkx::ToggleOpticsSP( true, false, false, true ) );

static_assert( jkx::RepeaterRippleUp( false, true ) && !jkx::RepeaterRippleUp( false, false ) );
static_assert( !jkx::RepeaterRippleUp( true, true ) && !jkx::RepeaterRippleUp( true, false ) );
// Repeater concussion and scepter slam schedule two unconditional ripples and two close-up rings.
static_assert( jkx::ImpactDelayJK3( 1, 2, 0, 700 ) == 350 );
static_assert( !jkx::CylinderVisible( -1, 800 ) && jkx::CylinderVisible( 0, 800 ) );
static_assert( jkx::CylinderVisible( 1150 - 350, 800 ) && !jkx::CylinderVisible( 1151 - 350, 800 ) );
static_assert( !jkx::CylinderVisible( 0, 0 ) );
static_assert( jkx::CylinderInView( false, -1, 1 ) && jkx::CylinderInView( true, 0, 16 ) );
static_assert( !jkx::CylinderInView( true, -1, 144 ) && !jkx::CylinderInView( true, 1, 15 ) );
static_assert( jkx::CylinderInView( true, 0, 0, 0 ) && !jkx::CylinderInView( true, -1, 0, 0 ) );
static_assert( jkx::CylinderInView( true, 1, 64, 64 ) && !jkx::CylinderInView( true, 1, 63, 64 ) );
static_assert( jkx::CylinderInView( false, -1, 0, 64 ) );
static_assert( jkx::ImpactVisibleJK3( 550, 302500 ) && !jkx::ImpactVisibleJK3( 550, 302501 ) );
static_assert( jkx::ImpactVisibleJK3( 550, 302501, true ) );
static_assert( jkx::ThermalRadius( 60, 140, 50, 0.5f ) == 80 );
// Swoop detonation starts at 20% opacity. The delayed half of the
// fade remains at its initial value through 60% of the ring lifetime.
static_assert( jkx::ThermalRadius( 1, 0, 60, 0.5f ) == 0.75f );
static_assert( jkx::ThermalRadius( 1, 0, 60, 1 ) == 0 );
static_assert( jkx::ThermalRadius( 40, 280, 40, 1 ) == 280 );
static_assert( jkx::ThermalRadius( 2, 140, 90, 0.5f ) == 36.5f );
static_assert( jkx::ThermalRadius( 1, 160, 90, 0.5f ) == 40.75f );

constexpr bool RavenQuadTurnXL( ) {
	float h = 0, v = 0;
	// Quarter-turn at radius 5. The two components stay in the plane even
	// when the muzzle basis rotates under a second independent texture spin.
	openq4::bse::QuadExtents( 1.0f, 0.0f, 1, 0, 5, h, v );
	if ( h != 0 || v != 5 ) {
		return false;
	}
	openq4::bse::QuadExtents( 0.0f, 1.0f, 1, 0, 5, h, v );
	return h == -5 && v == 0;
}

static_assert( RavenQuadTurnXL( ) );
static_assert( openq4::bse::QuadFollowsBolt( true, true, false ) );
static_assert( !openq4::bse::QuadFollowsBolt( true, false, false ) );
static_assert( !openq4::bse::QuadFollowsBolt( false, true, false ) );
static_assert( openq4::bse::QuadFollowsBolt( false, false, true ) );
static_assert( !openq4::bse::QuadVisible( -1, 999, true, 0 ) );
static_assert( !openq4::bse::QuadVisible( 0, 575, false, 0 ) );
static_assert( openq4::bse::QuadVisible( 0, 576, false, 0 ) );
static_assert( !openq4::bse::QuadVisible( 0, 255, true, 256 ) );
static_assert( openq4::bse::QuadVisible( 0, 256, true, 256 ) );
static_assert( openq4::bse::QuadVisible( 0, 0, true, 0 ) );

static_assert( openq4::bse::RavenInRange( 10000000, 0 ) );

static constexpr bool SoundPulseXC4( ) {
	using namespace openq4::bse;
	int starts = 0;
	for ( int i = 0; i < 5; ++i ) {
		const bool stopped = i == 2;
		const bool expired = i == 3;
		if ( !CanDispatchSegment( expired, stopped ) ||
			 !ServiceBetweenSnapshots( true, expired, i == 0 ? 1.0f : 1.25f, 1.25f ) ) {
			continue;
		}
		const bool portal = i == 4;
		if ( RavenPortalSound( true, portal ? -1 : 0 ) != ( starts == 1 ) ) {
			return false;
		}
		const float diversity = RavenSoundDiversity( 2, portal ? +[]( int, int high ) { return high; }
															 : +[]( int low, int ) { return low; } );
		if ( int( diversity * 2 ) != starts++ ) {
			return false;
		}
	}
	return starts == 2;
}

static_assert( SoundPulseXC4( ) );
static_assert( openq4::bse::RavenSoundDiversity( 0, nullptr ) == 0.0f );
static_assert( openq4::bse::SoundPlacement( true, false, false ) == openq4::bse::soundPlacement_t::AtBirth );
static_assert( openq4::bse::SoundPlacement( true, false, true ) == openq4::bse::soundPlacement_t::Recorded );
static_assert( openq4::bse::SoundPlacement( true, true, false ) == openq4::bse::soundPlacement_t::Bound );
static_assert( openq4::bse::SoundPlacement( false, false, false ) == openq4::bse::soundPlacement_t::Bound );
static_assert( openq4::bse::ServiceBetweenSnapshots( true, false, 1.25f, 1.25f ) );
static_assert( !openq4::bse::ServiceBetweenSnapshots( true, false, 1.0f, 1.25f ) );
static_assert( !openq4::bse::ServiceBetweenSnapshots( true, true, 1.5f, 1.25f ) );
static_assert( !openq4::bse::ServiceBetweenSnapshots( false, false, 1.5f, 1.25f ) );
static_assert( openq4::bse::RavenPortalSound( true, -1 ) );
static_assert( !openq4::bse::RavenPortalSound( false, -1 ) );
static_assert( !openq4::bse::RavenPortalSound( true, 0 ) );
static_assert( !openq4::bse::RavenPortalSound( true, 1 ) );
static_assert( openq4::bse::RavenInRange( 550 * 550, 550 ) );
static_assert( !openq4::bse::RavenInRange( 550 * 550 + 1, 550 ) );
static_assert( !openq4::bse::RavenInRange( 550 * 550 + 1, 550, false, true ) );
static_assert( !openq4::bse::RavenInRange( 550 * 550 + 1, 550, true, false ) );
static_assert( openq4::bse::RavenInRange( 550 * 550 + 1, 550, true, true ) );
static_assert( !openq4::bse::RavenInRange( 10001, 100, false, true, 7 ) );
static_assert( openq4::bse::RavenInRange( 10000, 100, false, true, 8 ) );
static_assert( openq4::bse::RavenInRange( 5000, 100, false, true, 16 ) );
static_assert( !openq4::bse::RavenInRange( 5001, 100, false, true, 16 ) );
static_assert( openq4::bse::RavenInRange( 10000, 100, false, false, 16 ) );
static_assert( openq4::bse::RavenInRange( 10001, 100, true, true, 16 ) );

// atst/side_main_impact.efx gates its light, report and decal separately.
// The even-distributed dust uses the delay span, not the low endpoint.
constexpr bool WalkerImpactRangesXL( bool academy ) {
	using openq4::bse::RavenInRange;
	return RavenInRange( 200 * 200, 200, academy ) && !RavenInRange( 201 * 201, 200, academy ) &&
		   RavenInRange( 1500 * 1500, 1500, academy ) && !RavenInRange( 1501 * 1501, 1500, academy ) &&
		   RavenInRange( 1501 * 1501, 1750, academy ) && !RavenInRange( 1751 * 1751, 1750, academy ) &&
		   RavenInRange( 1751 * 1751, 0, academy );
}

static_assert( WalkerImpactRangesXL( false ) && WalkerImpactRangesXL( true ) );
static_assert( openq4::bse::RavenDelayMsec( 500 - 250, 1, 4, true, 0 ) == 62 );
static_assert( openq4::bse::RavenDelayMsec( 500 - 250, 3, 4, true, 0 ) == 187 );
static_assert( !openq4::bse::RavenSpriteVisible( -1, 256, 256 ) );
static_assert( openq4::bse::RavenSpriteVisible( 0, 256, 256 ) );
static_assert( !openq4::bse::RavenSpriteVisible( 1, 143, 144 ) );
static_assert( openq4::bse::RavenSpriteVisible( 1, 16, 16 ) );
static_assert( openq4::bse::RavenSpanVisibleSP( -1, 0, false ) );
static_assert( !openq4::bse::RavenSpanVisibleSP( -1, 0, true ) );
static_assert( !openq4::bse::RavenSpanVisibleSP( -1, -1, false ) );
static_assert( openq4::bse::RavenSpanVisibleSP( 0, -1, true ) );

constexpr bool RavenLateMotionXL( ) {
	float position = 1.0f;
	float velocity = 4.0f;
	openq4::bse::RavenLateMotion( position, velocity, 8.0f, 0 );
	if ( position != 1.0f || velocity != 4.0f ) {
		return false;
	}
	openq4::bse::RavenLateMotion( position, velocity, 8.0f, 500 );
	return velocity == 8.0f && position == 6.0f;
}

static_assert( RavenLateMotionXL( ) );

constexpr bool RavenBoltStreamXL( ) {
	unsigned int seed = 1;
	return openq4::bse::BoltDraw( seed ) == 3534.0f / 65536.0f &&
		   openq4::bse::BoltOffset( seed ) == 1015.0f / 32768.0f &&
		   openq4::bse::BoltDraw( seed ) == 14284.0f / 65536.0f && seed == 3277404108u;
}

static_assert( RavenBoltStreamXL( ) );
static_assert( openq4::bse::BoltShapeOffset( true, 0 ) == 0.07f );
static_assert( openq4::bse::BoltShapeOffset( false, 0 ) == 0.08f );
static_assert( openq4::bse::BoltQuads( 16 ) == 9 && openq4::bse::BoltQuads( 20 ) == 3 );
static_assert( openq4::bse::BoltFraction( 40, 59, 20 ) == 1.0f );
static_assert( openq4::bse::BoltFraction( 40, 60, 20 ) < 1.0f );

static_assert( openq4::bse::RavenAlphaByte( 0.5f ) == 127 );
static_assert( openq4::bse::SpriteChannelJK3MP( 1.5f, 255, true ) == 254 );
static_assert( openq4::bse::SpriteChannelJK3MP( 0.5f, 127, true ) == 63 );
static_assert( openq4::bse::SpriteChannelJK3MP( 0.5f, 127, false ) == 128 );
static_assert( openq4::bse::SpriteChannelJK3MP( -1.0f, 127, false ) == 0 );

static_assert( !openq4::bse::RavenVisible( 0.999f, 1.0f, 2.0f ) );
static_assert( openq4::bse::RavenVisible( 1.0f, 1.0f, 2.0f ) );
static_assert( openq4::bse::RavenVisible( 2.0f, 1.0f, 2.0f ) );
static_assert( !openq4::bse::RavenVisible( 2.001f, 1.0f, 2.0f ) );

// Scepter impact can leave no scorch. Slam can leave two.
static_assert( openq4::bse::RavenBurstCount( 0.49f, true ) == 0 );
static_assert( openq4::bse::RavenBurstCount( 0.5f, true ) == 1 );
static_assert( openq4::bse::RavenBurstCount( 1.49f, true ) == 1 );
static_assert( openq4::bse::RavenBurstCount( 1.5f, true ) == 2 );

static_assert( openq4::bse::RavenBurstCount( 3.49f, true ) == 3 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, true ) == 4 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, false ) == 3 );
static_assert( openq4::bse::RavenScheduledCount( 3.5f, 3.5f, 3.5f, true, 0 ) == 4 );
static_assert( openq4::bse::RavenScheduledCount( 7.5f, 7, 8, true, 0 ) == 8 );
static_assert( openq4::bse::RavenScheduledCount( 7, 2, 8, true, .5f ) == 4 );
static_assert( openq4::bse::RavenScheduledCount( 7, 2, 8, true, 2 ) == 7 );
static_assert( openq4::bse::RavenScheduledCount( 7, 2, 8, true, 0 ) == 1 );
static_assert( openq4::bse::RavenScheduledCount( 7, 0, 8, true, 0 ) == 0 );
static_assert( openq4::bse::RavenScheduledCount( 7, 2, 8, false, 0 ) == 7 );
static_assert( !openq4::bse::RavenPulse( .5f, .5f, nullptr ) && openq4::bse::RavenPulse( .5f, .5f, nullptr, true ) );
static_assert( openq4::bse::RavenScheduledCount( 1.49f, 1, 2, false, 1 ) == 1 );
static_assert( openq4::bse::RavenScheduledCount( 1.5f, 1, 2, false, 1 ) == 2 );
static_assert( openq4::bse::RavenChildGap( 70, 10 ) == 60 && openq4::bse::RavenChildGap( 10, 70 ) == 60 );
static_assert( openq4::bse::RavenChildGap( 30, 30 ) == 0 );

// Outcast env/beam travels 3 units per millisecond. Its invisible emitter
// samples at 8 ms intervals, emitting the first light after crossing 100.
constexpr bool OutcastBeamTrail( ) {
	int		  lights = 0;
	const int last	 = openq4::bse::RavenTrailSamples(
		false, 100, 100, 1,
		[]( float, float ) {
			return 0.0f;
		},
		[ & ]( int ms ) {
			const float distance = ms * 3.0f;
			return lights && ms >= 16 ? -1.0f : distance * distance;
		},
		[ & ] {
			++lights;
		} );
	return lights == 1 && last == 32;
}

static_assert( OutcastBeamTrail( ) );
static_assert( openq4::bse::RavenPulse( 0, .6f, []( float, float high ) {
	return high;
} ) );
static_assert( !openq4::bse::RavenPulse( 0, .6f, []( float low, float ) {
	return low;
} ) );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 0, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 3, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 1, 3, true, 0.5f ) == 333 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 2, 3, true, 0.5f ) == 666 );
static_assert( openq4::bse::RavenDelayMsec( 35, 0, 3, false, 0.5f ) == 17 );
static_assert( openq4::bse::RavenDelayMsec( 35, 1, 3, false, 0.25f ) == 8 );

#include "src/game/jkx/jk3sp/vehicle/Effects.h"
#include "src/game/jkx/jk3mp/vehicle/Effects.h"

constexpr bool BurnerBirthsXL( ) {
	int next = 0, pending = -1;
	return !jkx::BurnerBirthJK3SP( 0, 50, true, next, pending ) &&
		   jkx::BurnerBirthJK3SP( 1, 50, true, next, pending ) &&
		   !jkx::BurnerBirthJK3SP( 50, 50, true, next, pending ) && pending == -1 &&
		   !jkx::BurnerBirthJK3SP( 51, 50, true, next, pending ) && pending == 51 &&
		   jkx::BurnerBirthJK3SP( 52, 50, false, next, pending ) && next == 0 &&
		   !jkx::BurnerBirthJK3SP( 53, 50, false, next, pending );
}

static_assert( BurnerBirthsXL( ) );
static_assert( jkx::CylinderVisible( 50, 50 ) && !jkx::CylinderVisible( 51, 50 ) );
static_assert( !jkx::VehiclePulseDueJK3MP( 49, 50 ) && jkx::VehiclePulseDueJK3MP( 50, 50 ) );

// tiebomber_explosion2 schedules the oriented rings over [0,200).
static_assert( openq4::bse::RavenDelayMsec( 200, 0, 1, true, 0 ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 200, 1, 3, true, 0 ) == 66 );
static_assert( openq4::bse::RavenDelayMsec( 200, 2, 3, true, 0 ) == 133 );
// The fighter explosion's delayed sparks sample their own 350..400 ms interval.
static_assert( 350 + openq4::bse::RavenDelayMsec( 50, 0, 15, false, .25f ) == 362 );
static_assert( 350 + openq4::bse::RavenDelayMsec( 50, 1, 15, false, .75f ) == 387 );
