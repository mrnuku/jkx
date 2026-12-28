// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberWristFrame.h"

static void TestSaberWristFrame( ) {
	// A translated tag with a skewed long side. Its frame must remove
	// the component along the short edge without mirroring the blade.
	idVec3 points[ 3 ] = { { 10, 22, 30 }, { 10, 19, 34 }, { 10, 20, 30 } };
	idVec3 basis[ 3 ];
	Check( jkx::SaberWristBasis( points, basis ) && basis[ 0 ][ 0 ] == 0 && basis[ 0 ][ 1 ] == 1 &&
			   basis[ 0 ][ 2 ] == 0 && basis[ 1 ][ 0 ] == 0 && basis[ 1 ][ 1 ] == 0 && basis[ 1 ][ 2 ] == 1 &&
			   basis[ 2 ][ 0 ] == 1 && basis[ 2 ][ 1 ] == 0 && basis[ 2 ][ 2 ] == 0,
		   "wrist bolt lost Ghoul2 basis" );
	points[ 0 ][ 1 ] = 18;
	Check( jkx::SaberWristBasis( points, basis ) && basis[ 0 ][ 1 ] == -1 && basis[ 2 ][ 0 ] == -1,
		   "reversed wrist edge did not reverse the normal" );
	points[ 1 ][ 2 ] = 30;
	Check( !jkx::SaberWristBasis( points, basis ), "accepted collinear wrist tag" );
	points[ 0 ][ 1 ] = 20;
	Check( !jkx::SaberWristBasis( points, basis ), "accepted collapsed wrist edge" );
}
