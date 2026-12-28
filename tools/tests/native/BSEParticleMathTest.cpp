// Copyright (C) 2026 DarkMatter Productions. GPL-3.0-or-later.
#include "src/bse/ParticleMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)

// Units in the last place between two floats of the same sign region.
static std::int64_t Ulps(float a, float b) {
	std::int32_t x, y;
	std::memcpy(&x, &a, 4);
	std::memcpy(&y, &b, 4);
	const std::int64_t lx = x < 0 ? std::int64_t(INT32_MIN) - x : x, ly = y < 0 ? std::int64_t(INT32_MIN) - y : y;
	return lx > ly ? lx - ly : ly - lx;
}

static bool SameBits(float a, float b) { return std::memcmp(&a, &b, 4) == 0; }

struct Vert { float xyz[3]; unsigned char color[4]; float rest[12]; };

static void CheckSpriteCurves( ) {
	using namespace openq4::bse;
	CHECK( !QuadVisible( -1, 1000, true, 0 ) );
	CHECK( !QuadVisible( 0, 575, false, 0 ) && QuadVisible( 0, 576, false, 0 ) );
	CHECK( !QuadVisible( 1, 255, true, 256 ) && QuadVisible( 1, 256, true, 256 ) );
	CHECK( QuadVisible( 0, 0, true, 0 ) );
	SpriteCurve curve;
	CHECK( !curve.Valid( ) );
	curve.flags = 0;
	CHECK( curve.Valid( ) && curve.StartWeight( 0.75f, 0.15f, 0 ) == 1.0f );
	curve.flags = 1;
	CHECK( curve.StartWeight( 0.75f, 0.15f, 0 ) == 0.25f );
	curve.flags = 2;
	CHECK( curve.StartWeight( 0.5f, 0.15f, 50 ) == 1.0f );
	CHECK( curve.StartWeight( 0.75f, 0.15f, 50 ) == 0.5f );
	CHECK( curve.StartWeight( 1.0f, 0.15f, 100 ) == 1.0f );
	CHECK( curve.StartWeight( 1.0f, 0.15f, 50 ) == 0.0f );
	curve.flags	  = 3;
	curve.minimum = 70;
	curve.maximum = 80;
	CHECK( curve.Valid( ) && curve.Sample( 0.5f ) == 75.0f );
	CHECK( curve.Sample( 0 ) == 70.0f && curve.Sample( 1 ) == 80.0f );
	// The first small_fire particle combines both linear blends.
	CHECK( curve.StartWeight( 0.5f, 0.25f, 80 ) == 0.75f );
	curve.flags = 4;
	CHECK( curve.StartWeight( 0.0f, 0.0f, 0 ) == 0.0f );
	CHECK( curve.StartWeight( 0.0f, 0.0f, 50 ) == 1.0f );
	CHECK( curve.StartWeight( 0.25f, 0.15f, 50 ) == 0.5f );
	CHECK( curve.StartWeight( 0.5f, 0.15f, 50 ) == 0.0f );
	curve.flags = 5;
	CHECK( curve.StartWeight( 0.5f, 0.25f, 50 ) == 0.25f );
	// Bowcaster deflection combines linear and clamp on the length.
	CHECK( EffectValue( 8.0f, 1.0f, curve.StartWeight( 0.5f, 0.25f, 40 ) ) == 2.75f );
	CHECK( EffectValue( -40.0f, -280.0f, 0.5f ) == -160.0f );
	CHECK( EffectValue( 120.0f, 10.0f, 0.5f ) == 65.0f );
	CHECK( EffectValue( 0.0f, 1.0f, -0.5f ) == 1.5f );
	CHECK( TailStep( 10, 16, false ) == 16 && TailStep( 16, 0, false ) == 16 && TailStep( 16, 16, true ) == 3 );
	curve.flags = 6;
	CHECK( !curve.Valid( ) );
	curve.flags = 8;
	CHECK( curve.Valid( ) && std::fabs( curve.StartWeight( 0.75f, 0.5f, 2 ) + 1.0f ) < 0.00001f );
	curve.flags = 9;
	CHECK( curve.Valid( ) && std::fabs( curve.StartWeight( 0.75f, 0.5f, 2 ) + 0.25f ) < 0.00001f );
	CHECK( SpriteAlpha( 1.0f, 0.0f, -0.5f ) == 0.0f );
	CHECK( SpriteAlpha( 0.0f, 1.0f, -0.5f ) == 1.0f );
	CHECK( SpriteAlpha( 0.0f, 0.25f, -0.5f ) == 0.375f );
	// RAND can accompany each shape, including an otherwise fixed value.
	for ( int i = 0; i <= 9; ++i ) {
		curve.flags = 16 | i;
		CHECK( curve.Valid( ) == ( i != 6 && i != 7 ) );
		CHECK( curve.Randomized( ) );
	}
	curve.flags = 16;
	CHECK( curve.StartWeight( 0.5f, 0.1f, 40 ) == 1.0f );
	CHECK( SpriteAlpha( 0.0f, 1.0f, -0.5f, 0.5f ) == 0.5f );
	CHECK( SpriteAlpha( 0.5f, 0.75f, 1.0f, 0.5f ) == 0.25f );
	const float start[] = { 1.0f, 0.0f, 0.5f };
	const float end[]	= { 0.0f, 1.0f, 0.25f };
	float		tint[]	= { 0.0f, 0.0f, 0.0f, 0.75f };
	SpriteRGB( start, end, curve.StartWeight( 0.5f, 0.1f, 40 ), 0.5f, 1.0f, false, tint );
	CHECK( tint[ 0 ] == 0.5f && tint[ 1 ] == 0.5f && tint[ 2 ] == 0.375f && tint[ 3 ] == 0.75f );
	SpriteRGB( start, end, -0.5f, 1.0f, 0.5f, false, tint );
	CHECK( tint[ 0 ] == 0.0f && tint[ 1 ] == 0.75f && tint[ 2 ] == 0.0625f && tint[ 3 ] == 0.75f );
	SpriteRGB( start, end, -0.5f, 1.0f, 0.5f, true, tint );
	CHECK( tint[ 0 ] == 0.0f && tint[ 1 ] == 0.5f && tint[ 2 ] == 0.0625f && tint[ 3 ] == 0.75f );
	const unsigned int frame = SpriteCurveSeed( 11, 120 );
	CHECK( frame == SpriteCurveSeed( 11, 120 ) );
	CHECK( frame != SpriteCurveSeed( 11, 121 ) );
	CHECK( frame != SpriteCurveSeed( 12, 120 ) );
	const float low[]  = { 0.0f, 0.25f, 1.0f };
	const float high[] = { 1.0f, 0.25f, 0.0f };
	SampleTint( tint, low, high, 0.25f );
	CHECK( tint[ 0 ] == 0.25f && tint[ 1 ] == 0.25f && tint[ 2 ] == 0.75f );
	curve.flags = 32;
	CHECK( !curve.Valid( ) && curve.Valid( true ) );
	curve.flags = 64;
	CHECK( !curve.Valid( true ) );
	curve.flags	  = 9;
	curve.minimum = 90;
	CHECK( !curve.Valid( ) );
}

int main() {
	CheckSpriteCurves( );
	using namespace openq4::bse;
	// The same timestamp can be rendered by a main view and a portal.
	SpriteRotation steady;
	steady.rate = -4.0f;
	steady.Advance( 100, 100, false, 1.0f, 256.0f, 256.0f );
	steady.Advance( 100, 100, false, 1.0f, 256.0f, 256.0f );
	CHECK( steady.degrees == -4.0f && steady.rate == -4.0f );
	steady.Advance( 150, 50, false, -1.0f, 256.0f, 256.0f );
	steady.Advance( 200, 50, false, 1.0f, 255.0f, 256.0f );
	steady.Advance( 250, 0, false, 1.0f, 256.0f, 256.0f );
	CHECK( steady.degrees == -4.0f );
	steady.Advance( 300, 50, false, 0.0f, 256.0f, 256.0f );
	CHECK( steady.degrees == -6.0f );

	SpriteRotation damped;
	damped.rate = 10.0f;
	damped.Advance( 100, 100, true, 1.0f, 15.0f, 16.0f );
	CHECK( damped.rate == 10.0f && damped.degrees == 0.0f );
	damped.Advance( 100, 100, true, 1.0f, 16.0f, 16.0f );
	CHECK( std::fabs( damped.rate - 9.3f ) < 0.00001f && damped.degrees == 10.0f );
	damped.Advance( 150, 50, true, 1.0f, 16.0f, 16.0f );
	damped.Advance( 150, 50, true, 1.0f, 16.0f, 16.0f );
	CHECK( std::fabs( damped.degrees - 14.65f ) < 0.00001f );
	CHECK( std::fabs( damped.rate - 8.9745f ) < 0.00001f );
	// Compare the native forward line with an Outcast shot spray, whose
	// 130-unit tail ends behind the moving head even for oblique shots.
	const float forward = GeneratedLineLength( 130.0f, false );
	const float tail	= GeneratedLineLength( 130.0f, true );
	CHECK( 400.0f + forward == 530.0f );
	CHECK( 400.0f + tail == 270.0f );
	CHECK( 0.6f * tail == -78.0f && 0.8f * tail == -104.0f );
	CHECK( GeneratedLineLength( 0.0f, true ) == 0.0f );
	CHECK( BoltGrowth( -0.01f, 4.0f ) == 0.0f );
	CHECK( BoltGrowth( 0.125f, 4.0f ) == 0.5f );
	CHECK( BoltGrowth( 0.275f, 4.0f ) == 1.0f );
	CHECK( BoltRadiusScale( 0.0f ) == 1.0f );
	CHECK( BoltRadiusScale( 0.5f ) == 0.75f );
	CHECK( BoltRadiusScale( 1.0f ) == 0.0f );
	CHECK( BoltFraction( 20, 39.0f, 20 ) == 1.0f );
	CHECK( BoltFraction( 20, 40.0f, 20 ) == 0.5f );
	CHECK( BoltFraction( 5120, 5121.0f, 20 ) == 1.0f );
	CHECK( BoltFraction( 16, 31.0f ) == 1.0f );
	CHECK( BoltFraction( 16, 32.0f ) == 0.5f );
	CHECK( BoltFraction( 2000, 2000.0f ) == 1.0f );
	CHECK( MAX_BOLT_BRANCHES == 3 && BoltBranches( 1, 0.19f, 0.94f ) );
	CHECK( !BoltBranches( 0, 0.19f, 1.0f ) );
	CHECK( !BoltBranches( 1, 0.19f, 0.93f ) );
	CHECK( !BoltBranches( 1, 0.20f, 1.0f ) );
	std::mt19937 random(1234);

	// Sine and cosine against the library, over a particle's rotation in radians:
	// 2 units in the last place with Visual C++, one more allowed for libraries
	// that round differently, and never further than half a unit of 1.
	std::int64_t worst = 0;
	double worstAbs = 0.0;
	for (const float range : {8.0f, 200.0f, SIN_COS_KERNEL_LIMIT - 1.0f}) {
		std::uniform_real_distribution<float> angle(-range, range);
		for (int i = 0; i < 2000000; ++i) {
			const float a = angle(random);
			float s, c;
			SinCos(a, s, c);
			const float rs = std::sin(a), rc = std::cos(a);
			worstAbs = std::fmax(worstAbs, std::fmax(std::fabs(double(s) - rs), std::fabs(double(c) - rc)));
			// near a zero crossing the value is tiny and the error is the reduction's
			if (std::fabs(rs) > 1e-3f) worst = std::max(worst, Ulps(s, rs));
			if (std::fabs(rc) > 1e-3f) worst = std::max(worst, Ulps(c, rc));
		}
	}
	CHECK(worst <= 3);
	CHECK(worstAbs <= 6.0e-8);
	// past the kernel's range, and for values that are not angles, the library answers
	for (const float a : {SIN_COS_KERNEL_LIMIT, -SIN_COS_KERNEL_LIMIT, 123456.0f, -1.0e9f}) {
		float s, c;
		SinCos(a, s, c);
		CHECK(SameBits(s, std::sin(a)) && SameBits(c, std::cos(a)));
	}
	{
		float s, c;
		SinCos(std::numeric_limits<float>::quiet_NaN(), s, c);
		CHECK(std::isnan(s) && std::isnan(c));
		SinCos(0.0f, s, c);
		CHECK(s == 0.0f && c == 1.0f);
	}

	// Colour bytes: the low byte of lrintf for every value, including halves
	// (ties to even), negatives, and values a byte or a long cannot hold.
	for (std::uint32_t bits = 0; bits < 0xFF800000u; bits += 4099) {
		float x;
		std::memcpy(&x, &bits, 4);
		CHECK(RoundToByte(x) == static_cast<unsigned char>(std::lrint(x)));
	}
	const float edges[] = {0.5f, 1.5f, 2.5f, -0.5f, -1.5f, 126.5f, 254.5f, 255.5f, 256.0f, 637.5f, -3.0f, 2147483648.0f,
		-2147483648.0f, 3.0e9f, -3.0e9f, 1.0e30f, -1.0e30f, std::numeric_limits<float>::infinity(),
		-std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()};
	for (const float x : edges) CHECK(RoundToByte(x) == static_cast<unsigned char>(std::lrint(x)));
	CHECK(RoundToByte(2.5f * 255.0f) == 126);	// 637.5 rounds to 638: a colour past 1 wraps, it is not clamped

	CHECK( openq4::bse::RavenRange( 3, 3, nullptr ) == 3 );
	CHECK( openq4::bse::RavenRange( 2, 4, []( float low, float high ) {
			   return ( low + high ) * .5f;
		   } ) == 3 );
	// FX_AddLight and CameraShake receive integer lifetimes, even though
	// GetVal interpolates the authored endpoints in floating point.
	CHECK( openq4::bse::RavenClockSeconds( .029f, .029f, nullptr ) == 29 * .001f );
	CHECK( openq4::bse::RavenClockSeconds( .500f, .800f, []( float low, float high ) {
			   return low == 500 && high == 800 ? high - .25f : -1.0f;
		   } ) == 799 * .001f );
	CHECK( openq4::bse::RavenClockSeconds( .400f, .401f, []( float low, float high ) {
			   return ( low + high ) * .5f;
		   } ) == 400 * .001f );
	CHECK( openq4::bse::RavenSoundDelay( .029f, .029f, nullptr ) == 29 * .001f );
	CHECK( openq4::bse::RavenSoundDelay( 0, .020f, []( float, float high ) {
			   return high - .25f;
		   } ) == 19 * .001f );

	// Bounds: the same bits as adding every point in turn to cleared bounds,
	// including points that are not numbers and signed zeros.
	const float INF = 1.0e30f;	// idMath::INFINITY
	std::uniform_real_distribution<float> coord(-4096.0f, 4096.0f);
	for (const int count : {0, 1, 2, 3, 4, 5, 7, 64, 1000}) {
		for (int round = 0; round < 20; ++round) {
			std::vector<Vert> verts(count + 1);
			for (int i = 0; i < count; ++i) {
				for (int axis = 0; axis < 3; ++axis) {
					const int kind = random() % 40;
					verts[i].xyz[axis] = kind == 0 ? std::numeric_limits<float>::quiet_NaN() : kind == 1 ? -0.0f : kind == 2 ? 0.0f : coord(random);
				}
				for (unsigned char &b : verts[i].color) b = static_cast<unsigned char>(random());
			}
			float mins[3] = {INF, INF, INF}, maxs[3] = {-INF, -INF, -INF};
			float wantMins[3] = {INF, INF, INF}, wantMaxs[3] = {-INF, -INF, -INF};
			for (int i = 0; i < count; ++i) {
				for (int axis = 0; axis < 3; ++axis) {
					if (verts[i].xyz[axis] < wantMins[axis]) wantMins[axis] = verts[i].xyz[axis];
					if (verts[i].xyz[axis] > wantMaxs[axis]) wantMaxs[axis] = verts[i].xyz[axis];
				}
			}
			BoundPositions(verts[0].xyz, sizeof(Vert), count, mins, maxs);
			for (int axis = 0; axis < 3; ++axis) CHECK(SameBits(mins[axis], wantMins[axis]) && SameBits(maxs[axis], wantMaxs[axis]));
		}
	}
	std::printf("BSE particle math: sine and cosine within %d ulp, colour bytes and bounds identical to the scalar code\n", int(worst));
}
