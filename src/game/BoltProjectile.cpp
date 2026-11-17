#include "Game_local.h"
#include "ai/AI_Manager.h"
#include "Projectile.h"
#include "spawner.h"
#include "BoltProjectile.h"

CLASS_DECLARATION( idProjectile, idJKXBoltProjectile )
END_CLASS

idJKXBoltProjectile::~idJKXBoltProjectile( ) {
	FreeLayers( );
}

void idJKXBoltProjectile::FreeLayers( ) {
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t &layer = layers[ index ];
		if ( layer.handle != -1 ) {
			gameRenderWorld->FreeEntityDef( layer.handle );
			layer.handle = -1;
		}
	}
}

void idJKXBoltProjectile::ReadLayers( ) {
	layerCount				 = 0;
	const char	 *profileKey = spawnArgs.GetBool( "jkx_bolt_charged" ) ? "def_jkx_bolt_charged" : "def_jkx_bolt";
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

void idJKXBoltProjectile::Hide( ) {
	idProjectile::Hide( );
	FreeLayers( );
}

void idJKXBoltProjectile::Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity,
								  float timeSinceFire, float damagePower ) {
	spawnArgs.SetInt( "jkx_bolt_birth", gameLocal.time - SEC2MS( timeSinceFire ) );
	spawnArgs.SetBool( "jkx_bolt_charged",
					   damagePower > 1.0f && spawnArgs.GetString( "def_jkx_bolt_charged" )[ 0 ] != '\0' );
	idProjectile::Launch( start, direction, pushVelocity, timeSinceFire, damagePower );
}

void idJKXBoltProjectile::Present( ) {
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
	const int	 age	= gameLocal.time - spawnArgs.GetInt( "jkx_bolt_birth" );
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
