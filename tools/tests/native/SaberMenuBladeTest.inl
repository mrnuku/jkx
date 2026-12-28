// Copyright (C) 2026 JKX
// The standalone sweep fixture uses the canonical declaration spellings.
struct idStr {
	static int Icmp( const char *a, const char *b ) {
		return std::strcmp( a, b );
	}
};

#include "../../../src/game/jkx/jk3/weapon/SaberMenuBlade.h"

static bool CheckSaberMenuBlade( ) {
	const idVec3 x		= { -1, 0, 0 };
	const idVec3 y		= { 0, -1, 0 };
	const idVec3 z		= { 0, 0, 1 };
	const idVec3 socket = { 13, -17, 100 };

	struct preview_t {
		const char *type;
		int			blade;
		bool		multiplayer;
		idVec3		offset;
		idVec3		direction;
	};

	// Double UI scale affects only the campaign's legacy positions.
	const preview_t cases[] = { { "SABER_SINGLE", 0, false, { 0, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_SINGLE", 0, true, { 1, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_DAGGER", 0, true, { 0, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_LANCE", 0, true, { 0, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_STAFF", 0, false, { 0, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_STAFF", 1, false, { -32, 0, 0 }, { -1, 0, 0 } },
								{ "SABER_STAFF", 0, true, { 12, 0, 0 }, { 1, 0, 0 } },
								{ "SABER_STAFF", 1, true, { -12, 0, 0 }, { -1, 0, 0 } },
								{ "SABER_BROAD", 0, false, { 0, -2, 0 }, { 1, 0, 0 } },
								{ "SABER_PRONG", 1, true, { 0, -3, 0 }, { 1, 0, 0 } },
								{ "SABER_ARC", 0, false, { 16, 0, 0 }, { 0.75f, 0.176777f, -0.176777f } },
								{ "SABER_ARC", 1, true, { 0, 0, 0 }, { 0.25f, -0.53033f, -0.53033f } },
								{ "SABER_ARC", 2, true, { -8, 0, 0 }, { -0.25f, -0.53033f, -0.53033f } },
								{ "SABER_ARC", 3, false, { -32, 0, 0 }, { -0.75f, 0.176777f, -0.176777f } },
								{ "SABER_SAI", 1, true, { 0, 3, 0 }, { 1, 0, 0 } },
								{ "SABER_CLAW", 2, false, { 4, -4, 4 }, { 1, 0, 0 } },
								{ "SABER_STAR", 1, true, { 2.64f, 0, 5.36f }, { 0.33f, 0, 0.67f } },
								{ "SABER_STAR", 4, false, { -5.28f, 0, -10.72f }, { -0.33f, 0, -0.67f } },
								{ "SABER_TRIDENT", 1, true, { 24, 6, 0 }, { 1, 0, 0 } },
								{ "SABER_TRIDENT", 3, false, { -64, 0, 0 }, { -1, 0, 0 } } };
	for ( const preview_t &test : cases ) {
		idVec3 origin = socket;
		idVec3 direction;
		if ( !jkx::SaberMenuBlade( test.type, test.blade, true, test.multiplayer, x, y, z, origin, direction, 2.0f ) ||
			 ( origin - socket - test.offset ).LengthSqr( ) > 1e-8f ||
			 ( direction - test.direction ).LengthSqr( ) > 1e-8f ) {
			return false;
		}
		origin				 = socket;
		const idVec3 forward = x * -1.0f;
		if ( !jkx::SaberMenuBlade( test.type, test.blade, false, test.multiplayer, x, y, z, origin, direction ) ||
			 ( origin - socket ).LengthSqr( ) || ( direction - forward ).LengthSqr( ) ) {
			return false;
		}
	}
	idVec3 origin = socket;
	idVec3 direction;
	return !jkx::SaberMenuBlade( "SABER_SITH_SWORD", 0, false, true, x, y, z, origin, direction ) &&
		   !jkx::SaberMenuBlade( "SABER_SITH_SWORD", 0, true, false, x, y, z, origin, direction ) &&
		   !jkx::SaberMenuBlade( "SABER_STAR", -1, true, false, x, y, z, origin, direction );
}
