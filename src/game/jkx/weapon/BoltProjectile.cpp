#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../../Projectile.h"
#include "../../spawner.h"
#include "BoltProjectile.h"
#include "../ai/AlertEvents.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( idProjectile, jkxBoltProjectile )
END_CLASS

jkxBoltProjectile::~jkxBoltProjectile( ) {
	FreeLayers( );
}

void jkxBoltProjectile::Think( ) {
	idProjectile::Think( );
	if ( !gameLocal.isNewFrame || gameLocal.isClient || gameLocal.isMultiplayer || state != LAUNCHED || !owner ) {
		return;
	}
	FlightAlerts( GetPhysics( )->GetOrigin( ) );
}

void jkxBoltProjectile::FlightAlerts( const idVec3 &position ) {
	// Outcast G_RunMissile submits a visible shot regardless of who fired it.
	jk2::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jk2::alertLevel_t::DISCOVERED, jk2::alertType_t::SIGHT );
	if ( !spawnArgs.GetString( "def_splash_damage" )[ 0 ] && jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 48.0f, jk2::alertLevel_t::DANGER, jk2::alertType_t::SIGHT );
	}
}

void jkxBoltProjectile::Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore,
								 const char *sndExplode ) {
	if ( state == LAUNCHED && owner && !gameLocal.isClient && !gameLocal.isMultiplayer ) {
		const idVec3 position = collision ? collision->endpos : GetPhysics( )->GetOrigin( );
		if ( collision ) {
			// G_RunMissile checks the last segment before G_MissileImpacted reports the hit.
			FlightAlerts( position );
		}
		const jk2::alertLevel_t sound = collision ? jk2::alertLevel_t::SUSPICIOUS : jk2::alertLevel_t::DISCOVERED;
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "JK2_BOLT_IMPACT t=%d owner=%s collision=%d position=%s\n", gameLocal.time,
							  owner->GetName( ), int( collision != NULL ), position.ToString( 1 ) );
		}
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 256.0f, sound, jk2::alertType_t::SOUND );
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jk2::alertLevel_t::DISCOVERED,
							jk2::alertType_t::SIGHT );
	}
	idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
}

void jkxBoltProjectile::FreeLayers( ) {
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t &layer = layers[ index ];
		if ( layer.handle != -1 ) {
			gameRenderWorld->FreeEntityDef( layer.handle );
			layer.handle = -1;
		}
	}
}

void jkxBoltProjectile::ReadLayers( ) {
	layerCount				 = 0;
	const char	 *profileKey = spawnArgs.GetBool( "bolt_charged" ) ? "def_bolt_charged" : "def_bolt";
	const idDict *profile	 = gameLocal.FindEntityDefDict( spawnArgs.GetString( profileKey ), false );
	const int	  count		 = profile == NULL ? 0 : profile->GetInt( "layers" );
	if ( count < 1 || count > MAX_BOLT_LAYERS ) {
		gameLocal.Warning( "Invalid JKX bolt profile for '%s'", GetName( ) );
		return;
	}
	for ( int index = 0; index < count; ++index ) {
		boltLayer_t &layer = layers[ index ];
		layer.extent	   = profile->GetVector( va( "layer%d_extent", index ) );
		layer.color		   = profile->GetVec4( va( "layer%d_color", index ) );
		layer.sprite	   = profile->GetBool( va( "layer%d_sprite", index ) );
		layer.material	   = declManager->FindMaterial( profile->GetString( va( "layer%d_material", index ) ), false );
		if ( layer.material == NULL || !( layer.extent.z > 0 && layer.extent.z <= 256 ) ||
			 !( idMath::Fabs( layer.extent.x ) <= 4096 && idMath::Fabs( layer.extent.y ) <= 4096 ) ||
			 ( !layer.sprite && layer.extent.x <= layer.extent.y ) ) {
			gameLocal.Warning( "Invalid JKX bolt layer %d for '%s'", index, GetName( ) );
			return;
		}
	}
	layerCount = count;
}

void jkxBoltProjectile::Hide( ) {
	idProjectile::Hide( );
	FreeLayers( );
}

void jkxBoltProjectile::Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity,
								float timeSinceFire, float damagePower ) {
	spawnArgs.SetInt( "bolt_birth", gameLocal.time - SEC2MS( timeSinceFire ) );
	spawnArgs.SetBool( "bolt_charged", damagePower > 1.0f && spawnArgs.GetString( "def_bolt_charged" )[ 0 ] != '\0' );
	idProjectile::Launch( start, direction, pushVelocity, timeSinceFire, damagePower );
}

void jkxBoltProjectile::Present( ) {
	idProjectile::Present( );
	if ( state != LAUNCHED || IsHidden( ) ) {
		FreeLayers( );
		return;
	}
	if ( layerCount < 0 ) {
		ReadLayers( );
	}
	idVec3 direction = GetPhysics( )->GetLinearVelocity( );
	if ( direction.Normalize( ) == 0 ) {
		FreeLayers( );
		return;
	}
	const int	 age	= gameLocal.time - spawnArgs.GetInt( "bolt_birth" );
	const float	 scale	= idMath::ClampFloat( 0.05f, 1.0f, age / 75.0f );
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t	  &layer  = layers[ index ];
		renderEntity_t entity = { };
		entity.entityNum	  = entityNumber;
		entity.axis			  = mat3_identity;
		entity.origin		  = origin + direction * ( layer.extent.x * scale );
		entity.hModel		  = renderModelManager->FindModel( layer.sprite ? "_sprite" : "_beam" );
		entity.customShader	  = layer.material;
		entity.noShadow = entity.noSelfShadow = true;
		for ( int channel = 0; channel < 4; ++channel ) {
			entity.shaderParms[ channel ] = layer.color[ channel ];
		}
		entity.bounds.Zero( );
		if ( layer.sprite ) {
			entity.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = layer.extent.z;
			entity.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = layer.extent.z;
		} else {
			const idVec3 end = origin + direction * ( layer.extent.y * scale );
			entity.bounds.AddPoint( end - entity.origin );
			entity.shaderParms[ SHADERPARM_BEAM_WIDTH ] = layer.extent.z;
			for ( int axis = 0; axis < 3; ++axis ) {
				entity.shaderParms[ SHADERPARM_BEAM_END_X + axis ] = end[ axis ];
			}
		}
		entity.bounds.ExpandSelf( layer.extent.z );
		if ( layer.handle == -1 ) {
			layer.handle = gameRenderWorld->AddEntityDef( &entity );
		} else {
			gameRenderWorld->UpdateEntityDef( layer.handle, &entity );
		}
	}
}
