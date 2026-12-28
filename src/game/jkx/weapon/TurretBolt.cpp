// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "TurretBolt.h"
#include "../mp/TurretLaunch.h"
#include "../mp/MissileLaunch.inl"

CLASS_DECLARATION( jkxBoltProjectile, jkxTurretBolt )
END_CLASS

void jkx::LaunchTurretMP( idProjectile &shot, idEntity &owner, idEntity *mount, idVec3 start, const idVec3 &direction,
						  bool turbo, float power ) {
	const turretLaunchMP_t launch = TurretLaunchMP( mount != NULL, turbo );
	if ( launch.snapOrigin ) {
		start.SnapInt( );
	}
	shot.spawnArgs.SetInt( "fuse", launch.fuse );
	shot.spawnArgs.SetInt( "bounce_count", launch.bounces );
	shot.spawnArgs.SetBool( "detonate_on_fuse", false );
	shot.SetInstance( owner.GetInstance( ) );
	// Keep the deployer as owner while passing through the gun itself.
	// SnapVector truncates the scaled velocity, not the unit direction.
	const float speed	 = idProjectile::GetVelocity( &shot.spawnArgs ).x;
	const idVec3 velocity = MissileVelocityMP( direction, speed );
	idVec3 aim = velocity;
	if ( aim.Normalize( ) == 0.0f ) {
		aim = direction;
	}
	shot.Create( &owner, start, aim, NULL, mount );
	// Keep a unit axis for Q4 and supply the rounding remainder as velocity.
	shot.Launch( start, aim, velocity - aim * speed, 0.0f, power );
}

void jkxTurretBolt::Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) {
	const bool	 burst	  = state == LAUNCHED && collision && !gameLocal.isClient;
	const idVec3 origin	  = collision ? collision->endpos : GetPhysics( )->GetOrigin( );
	idEntity	*attacker = GetOwner( );
	jkxBoltProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
	if ( burst && state == EXPLODED ) {
		// Raven copies the mount's blast values at launch.
		// They are independent of its direct-hit damage and survive loss of the mount.
		gameLocal.ExplosionDamage( *this, attacker, ignore, spawnArgs.GetString( "def_turret_splash" ), origin );
	}
}
