// Copyright (C) 2026 JKX
namespace jkx {

// NPC_AimWiggle and NPC_UpdateFiringAngles share a deadline. Offsets
// change together; either angular error can independently survive the draw.
static idAngles FollowerAimPoint( idDict &args, idActor &target, const idVec3 &muzzle, idVec3 &offsets,
								  idVec3 &errors ) {
	offsets = args.GetVector( "aimOfs" );
	errors	= args.GetVector( "lastAimError" );
	if ( args.GetInt( "aimErrorDebounceTime" ) < gameLocal.time ) {
		const idBounds &bounds = target.GetPhysics( )->GetBounds( );
		offsets.x = 0.3f * ( bounds[ 0 ].x + gameLocal.random.RandomFloat( ) * ( bounds[ 1 ].x - bounds[ 0 ].x ) );
		offsets.y = 0.3f * ( bounds[ 0 ].y + gameLocal.random.RandomFloat( ) * ( bounds[ 1 ].y - bounds[ 0 ].y ) );
		offsets.z = -Max( 0.0f, bounds[ 1 ].z - 24.0f ) * gameLocal.random.RandomFloat( );
		const float spread = 6 - args.GetInt( "aim", "3" );
		if ( jk2::RandomInteger( gameLocal.random, 2 ) ) {
			errors.y = spread * gameLocal.random.CRandomFloat( );
		}
		if ( jk2::RandomInteger( gameLocal.random, 2 ) ) {
			errors.x = spread * gameLocal.random.CRandomFloat( );
		}
		args.SetVector( "aimOfs", offsets );
		args.SetVector( "lastAimError", errors );
		args.SetInt( "aimErrorDebounceTime", gameLocal.time + 250 + jk2::RandomInteger( gameLocal.random, 1751 ) );
	}
	const idVec3 head = jk2::ActorHeadSpot( target );
	return ( head + offsets - muzzle ).ToAngles( );
}

// Raven decays a 140 degree/second turn over a fixed 50 ms command.
static void TurnFollowerAim( idAngles &aim, const idAngles &desired, const idVec3 &errors ) {
	aim.yaw += idMath::ClampFloat( -7.0f, 7.0f, idMath::AngleDelta( desired.yaw, aim.yaw ) ) + errors.y;
	aim.pitch += idMath::ClampFloat( -7.0f, 7.0f, idMath::AngleDelta( desired.pitch, aim.pitch ) ) + errors.x;
	aim.Normalize180( );
}

} // namespace jkx
