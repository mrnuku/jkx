#include "src/game/weapon/JKXSaberSweep.h"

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
	struct directionCase_t {
		int			forward;
		int			right;
		bool		parity;
		const char *clip;
	};

	const directionCase_t cases[] = { { -127, -127, false, "BOTH_A1_BL_TR" }, { -127, 127, false, "BOTH_A1_BR_TL" },
									  { -127, 0, false, "BOTH_A1_BR_TL" },	  { 127, -127, false, "BOTH_A1_TL_BR" },
									  { 127, 127, false, "BOTH_A1_TR_BL" },	  { 127, 0, false, "BOTH_A1_T__B_" },
									  { 0, -127, false, "BOTH_A1__L__R" },	  { 0, 127, false, "BOTH_A1__R__L" },
									  { 0, 0, false, "BOTH_A1__R__L" },		  { 0, 0, true, "BOTH_A1__L__R" } };
	for ( const directionCase_t &entry : cases ) {
		if ( std::strcmp( jkx::SaberDirectionalClip( entry.forward, entry.right, entry.parity ), entry.clip ) != 0 ) {
			return 6;
		}
	}
	for ( int style = 2; style <= 3; ++style ) {
		for ( const directionCase_t &entry : cases ) {
			char expected[ 16 ];
			std::strcpy( expected, entry.clip );
			expected[ 6 ] = char( '0' + style );
			if ( std::strcmp( jkx::SaberDirectionalClip( entry.forward, entry.right, entry.parity, style ),
							  expected ) != 0 ) {
				return 7;
			}
		}
	}
	if ( std::strcmp( jkx::SaberStyleDamageDef( 1 ), "jkx_damage_saber_1" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 2 ), "jkx_damage_saber_2" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 3 ), "jkx_damage_saber_3" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 4 ), "jkx_damage_saber_1" ) != 0 ) {
		return 8;
	}
	if ( jkx::SaberOffenseSupported( 0 ) || !jkx::SaberOffenseSupported( 1 ) || jkx::SaberOffenseSupported( 2 ) ||
		 jkx::SaberDamageWindow( 14, 100 ) || !jkx::SaberDamageWindow( 15, 100 ) ||
		 !jkx::SaberDamageWindow( 85, 100 ) || jkx::SaberDamageWindow( 86, 100 ) || jkx::SaberDamageWindow( 0, 0 ) ||
		 jkx::SaberDamageWindow( 300, 2001 ) || !jkx::SaberDamageWindow( 301, 2000 ) ) {
		return 1;
	}
	const vector_t oldBase = { 0.0f, 0.0f };
	const vector_t oldTip  = { 0.0f, 40.0f };
	const vector_t base	   = { 12.0f, 0.0f };
	const vector_t tip	   = { 12.0f, 40.0f };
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
