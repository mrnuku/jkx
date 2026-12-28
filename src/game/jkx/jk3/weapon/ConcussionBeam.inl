// Copyright (C) 2026 JKX
namespace jkx {
// Use the original muzzle throughout the penetration loop. The SP shot
// and MP impact each describe a single path regardless of actor count.
static bool ConcussionBeam( bool arena, const idVec3 &start, const idVec3 &end, const idVec3 &forward ) {
	if ( g_perfTest_weaponNoFX.GetBool( ) || start == end || !gameLocal.GetLocalPlayer( ) ) {
		return true;
	}
	const idDecl *beam	   = declManager->FindType( DECL_EFFECT, "effects/jk3/concussion_beam", false );
	const char	 *ringName = arena ? "effects/jk3/concussion_ring_mp" : "effects/jk3/concussion_ring";
	const idDecl *ring	   = declManager->FindType( DECL_EFFECT, ringName, false );
	if ( !beam || !ring ) {
		gameLocal.Warning( "Missing %s, refresh the Academy concussion-beam import",
						   !beam ? "effects/jk3/concussion_beam" : ringName );
		return false;
	}
	idVec3		direction = end - start;
	const float distance  = direction.Normalize( );
	const int	count	  = ConcussionRings( distance );
	const float length	  = ConcussionBeamLength( arena, distance );
	if ( length > 0.0f ) {
		gameLocal.PlayEffect( beam, start, direction.ToMat3( ), false, arena ? start + direction * length : end );
	}
	const idMat3 axis = forward.ToMat3( );
	for ( int i = 0; i < count; ++i ) {
		gameLocal.PlayEffect( ring, start + direction * ( i * 64.0f ), axis );
	}
	return true;
}
} // namespace jkx
