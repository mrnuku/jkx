#include "src/game/weapon/SaberSweep.h"

#include <cstring>

struct vector_t {
	float x;
	float y;

	vector_t operator+( const vector_t &other ) const {
		return { x + other.x, y + other.y };
	}

	vector_t operator-( const vector_t &other ) const {
		return { x - other.x, y - other.y };
	}

	vector_t operator*( float factor ) const {
		return { x * factor, y * factor };
	}

	float LengthSqr( ) const {
		return x * x + y * y;
	}

	float operator*( const vector_t &other ) const {
		return x * other.x + y * other.y;
	}
};

struct tracer_t {
	int	  rays		= 0;
	int	  stopAfter = jkx::SABER_SWEEP_STEPS;
	float firstBase = -1.0f;
	float lastTip	= -1.0f;

	bool operator( )( const vector_t &base, const vector_t &tip ) {
		if ( rays == 0 ) {
			firstBase = base.x;
		}
		lastTip = tip.x;
		++rays;
		return rays < stopAfter;
	}
};

int main( ) {
	using namespace jkx;
	vector_t	blade;
	vector_t	axis;
	const float impact =
		SaberClosestPoints( vector_t{ 0, 5 }, vector_t{ 20, 5 }, vector_t{ 16, 0 }, vector_t{ 16, 40 }, blade, axis );
	if ( impact != 0.8f || blade.x != 16.0f || axis.y != 5.0f ) {
		return 10;
	}
	if ( SaberStrikeDirection( 127, 127, SABER_R ) != SABER_TL ||
		 SaberStrikeDirection( 127, -127, SABER_R ) != SABER_TR ||
		 SaberStrikeDirection( -127, 127, SABER_R ) != SABER_BL ||
		 SaberStrikeDirection( -127, -127, SABER_R ) != SABER_BR ||
		 SaberStrikeDirection( 0, 127, SABER_R ) != SABER_L || SaberStrikeDirection( 0, -127, SABER_R ) != SABER_R ||
		 SaberStrikeDirection( -127, 0, SABER_R ) != SABER_T || SaberStrikeDirection( 0, 0, SABER_L ) != SABER_L ||
		 SaberStrikeEnd( SABER_T ) != SABER_B || SaberStrikeEnd( SABER_TR ) != SABER_BL ||
		 std::strcmp( SaberQuadrantName( SABER_R ), "_R" ) != 0 ) {
		return 6;
	}
	const float partial = SaberBladeLengthAt( 0, true, 250, 1000 );
	if ( partial != 10.0f || SaberBladeLengthAt( partial, false, 0, 300 ) != partial ||
		 SaberBladeLengthAt( partial, false, 75, 300 ) != 0 ||
		 SaberBladeLengthAt( partial, true, 2000, 1000 ) != SABER_BLADE_LENGTH ) {
		return 7;
	}
	if ( std::strcmp( jkx::SaberStyleDamageDef( 1 ), "damage_saber_1" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 2 ), "damage_saber_2" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 3 ), "damage_saber_3" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 4 ), "damage_saber_1" ) != 0 ) {
		return 8;
	}
	if ( jkx::SaberOffenseSupported( -1 ) || jkx::SaberOffenseSupported( 0 ) || !jkx::SaberOffenseSupported( 1 ) ||
		 !jkx::SaberOffenseSupported( 2 ) || !jkx::SaberOffenseSupported( 3 ) || jkx::SaberOffenseSupported( 4 ) ||
		 jkx::SaberDamageWindow( 14, 100 ) || !jkx::SaberDamageWindow( 15, 100 ) ||
		 !jkx::SaberDamageWindow( 85, 100 ) || jkx::SaberDamageWindow( 86, 100 ) || jkx::SaberDamageWindow( 0, 0 ) ||
		 jkx::SaberDamageWindow( 300, 2001 ) || !jkx::SaberDamageWindow( 301, 2000 ) ) {
		return 1;
	}
	const vector_t oldBase = { 0.0f, 0.0f };
	if ( jkx::FlipDamageWindow( 1299, 1000, 2000 ) || !jkx::FlipDamageWindow( 1300, 1000, 2000 ) ||
		 !jkx::FlipDamageWindow( 1699, 1000, 2000 ) || jkx::FlipDamageWindow( 1700, 1000, 2000 ) ||
		 jkx::FlipDamageWindow( 1300, 1000, 1600 ) ) {
		return 10;
	}
	const vector_t oldTip  = { 0.0f, 40.0f };
	const vector_t base	   = { 12.0f, 0.0f };
	const vector_t tip	   = { 12.0f, 40.0f };
	vector_t	   crossing;
	if ( !SaberIntercepts( oldBase, base, vector_t{ 6, -5 }, vector_t{ 6, 5 }, 1, &crossing ) || crossing.x != 6.0f ||
		 crossing.y != 0.0f || SaberIntercepts( oldBase, base, vector_t{ 14, -5 }, vector_t{ 14, 5 }, 1 ) ||
		 !SaberIntercepts( oldBase, base, vector_t{ 18, 1 }, vector_t{ 9, 1 }, 1 ) ||
		 SaberIntercepts( oldBase, base, vector_t{ 9, 2 }, vector_t{ 18, 2 }, 1 ) ||
		 SaberIntercepts( oldBase, base, oldBase, oldBase, 10 ) ) {
		return 9;
	}
	tracer_t	   trace;
	jkx::TraceSaberSweep( base, tip, oldBase, oldTip, true, trace );
	if ( trace.rays != 12 || trace.firstBase != 1.0f || trace.lastTip != 12.0f ) {
		return 2;
	}
	tracer_t teleport;
	jkx::TraceSaberSweep( base, { 120.0f, 40.0f }, oldBase, oldTip, true, teleport );
	if ( teleport.rays != 1 || teleport.firstBase != 12.0f ) {
		return 3;
	}
	tracer_t restored;
	jkx::TraceSaberSweep( base, tip, oldBase, oldTip, false, restored );
	if ( restored.rays != 1 ) {
		return 4;
	}
	tracer_t capped;
	capped.stopAfter = 2;
	jkx::TraceSaberSweep( base, tip, oldBase, oldTip, true, capped );
	return capped.rays == 2 ? 0 : 5;
}
