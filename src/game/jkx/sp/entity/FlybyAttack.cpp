// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../weapon/BoltProjectile.h"
#include "FlybyAttack.h"
#include "FlybyAttackPolicy.h"
#include "TieBomb.h"

namespace jkx {
bool FlybyShot( idEntity &owner, const idVec3 &origin, const idVec3 &velocity, bool paired, int soundIndex ) {
	if ( !FlybyAttackEnabled( GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer ), paired ) ) {
		return false;
	}
	const char *definition = owner.spawnArgs.GetString( paired ? "def_projectile_pair" : "def_projectile" );
	idVec3		direction  = velocity;
	const float speed	   = direction.Normalize( );
	if ( !*definition || !speed ) {
		return false;
	}
	idDict args;
	args.Set( "title", GameTitleName( owner.GetGameTitle( ) ) );
	args.SetVector( "velocity", idVec3( speed, 0, 0 ) );
	idEntity *entity = gameLocal.SpawnEntityDef( definition, &args );
	if ( !entity || !entity->IsType( jkxBoltProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX_FLYBY_SHOT: invalid projectile '%s'", definition );
		return false;
	}
	jkxBoltProjectile *bolt = static_cast<jkxBoltProjectile *>( entity );
	bolt->Create( &owner, origin, direction );
	bolt->Launch( origin, direction, vec3_origin, 0.0f, 1.0f );
	// Preserve the already snapped trajectory components from the ship.
	bolt->GetPhysics( )->SetLinearVelocity( velocity );
	if ( FlybyFireSound( paired, soundIndex ) ) {
		const char *sound = owner.spawnArgs.GetString( va( "snd_fire%d", soundIndex ) );
		if ( *sound ) {
			bolt->StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_VOICE, 0, false, NULL );
		}
	}
	return true;
}

bool FlybyBomb( idEntity &owner, const idVec3 &origin, const idVec3 &velocity ) {
	if ( CampaignTitle( owner.GetGameTitle( ), gameLocal.isMultiplayer ) != GAME_JK3 ) {
		return false;
	}
	idDict args;
	args.Set( "title", GameTitleName( owner.GetGameTitle( ) ) );
	args.Set( "fx_bomb_falling", owner.spawnArgs.GetString( "fx_bomb_falling" ) );
	args.Set( "fx_bomb_explode", owner.spawnArgs.GetString( "fx_bomb_explode" ) );
	args.SetInt( "splashDamage", TIE_BOMB_DAMAGE );
	args.SetInt( "splashRadius", TIE_BOMB_RADIUS );
	idEntity *entity = gameLocal.SpawnEntityDef( "tie_bomb", &args );
	if ( !entity || !entity->IsType( jkxTieBomb::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX_FLYBY_BOMB: invalid tie_bomb binding" );
		return false;
	}
	static_cast<jkxTieBomb *>( entity )->Launch( owner, origin, velocity );
	return true;
}
} // namespace jkx
