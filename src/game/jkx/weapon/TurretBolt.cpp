#include "../../Game_local.h"
#include "TurretBolt.h"

CLASS_DECLARATION( jkxBoltProjectile, jkxTurretBolt )
END_CLASS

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
