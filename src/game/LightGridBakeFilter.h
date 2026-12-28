// Copyright (C) 2026 JKX
// Shared by the in-tree single-player and multiplayer game modules.
#pragma once

static bool Game_LightGridBakeTransient( const idEntity *entity ) {
	for ( int depth = 0; entity != NULL && depth < 32; ++depth, entity = entity->GetBindMaster( ) ) {
		if ( entity->IsType( idActor::GetClassType( ) ) || entity->IsType( rvViewWeapon::GetClassType( ) ) ||
			 entity->IsType( idProjectile::GetClassType( ) ) ||
			 entity->IsType( idAFEntity_Gibbable::GetClassType( ) ) ||
			 entity->IsType( idAFAttachment::GetClassType( ) ) || entity->IsType( idMoveableItem::GetClassType( ) ) ||
			 entity->spawnArgs.GetBool( "dropped" ) || entity->spawnArgs.GetBool( "lightGridBakeExclude" ) ) {
			return true;
		}
	}
	return entity != NULL;
}

static bool Game_LightGridBakeFilter( const idRenderWorld *world, lightGridBakeObject_t kind, int handle ) {
	if ( world != gameRenderWorld ) {
		return false;
	}
	if ( kind == LIGHTGRID_BAKE_EFFECT ) {
		for ( rvClientEntity *entity = gameLocal.clientSpawnedEntities.Next( ); entity != NULL;
			  entity				 = entity->spawnNode.Next( ) ) {
			const rvClientEffect *effect =
				entity->IsType( rvClientEffect::GetClassType( ) ) ? static_cast<rvClientEffect *>( entity ) : NULL;
			if ( effect != NULL && effect->GetEffectDefHandle( ) == handle ) {
				return Game_LightGridBakeTransient( entity->GetBindMaster( ).GetEntity( ) );
			}
		}
		return false;
	}
	if ( kind == LIGHTGRID_BAKE_ENTITY ) {
		const renderEntity_t *renderEntity = world->GetRenderEntity( handle );
		if ( renderEntity != NULL && renderEntity->hModel != NULL ) {
			const char	*name	= renderEntity->hModel->Name( );
			const size_t length = strlen( name );
			if ( idStr::Icmp( name, "_beam" ) == 0 || idStr::Icmp( name, "_sprite" ) == 0 ||
				 ( length >= 4 && idStr::Icmp( name + length - 4, ".prt" ) == 0 ) ) {
				return true;
			}
		}
	}
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( kind == LIGHTGRID_BAKE_LIGHT ) {
			const idLight *light = entity->IsType( idLight::GetClassType( ) ) ? static_cast<idLight *>( entity ) : NULL;
			if ( light != NULL && light->GetLightDefHandle( ) == handle ) {
				return Game_LightGridBakeTransient( entity );
			}
		} else if ( entity->GetModelDefHandle( ) == handle ) {
			return Game_LightGridBakeTransient( entity );
		}
	}
	if ( kind == LIGHTGRID_BAKE_LIGHT ) {
		// Lights without an authored game owner include muzzle flashes and personal lights.
		return true;
	}
	for ( rvClientEntity *entity = gameLocal.clientSpawnedEntities.Next( ); entity != NULL;
		  entity				 = entity->spawnNode.Next( ) ) {
		const rvClientMoveable *moveable =
			entity->IsType( rvClientMoveable::GetClassType( ) ) ? static_cast<rvClientMoveable *>( entity ) : NULL;
		if ( moveable != NULL && moveable->GetModelDefHandle( ) == handle ) {
			return true;
		}
		rvClientModel *model =
			entity->IsType( rvClientModel::GetClassType( ) ) ? static_cast<rvClientModel *>( entity ) : NULL;
		if ( model != NULL && model->GetModelDefHandle( ) == handle ) {
			return entity->IsType( rvClientAFEntity::GetClassType( ) ) ||
				   Game_LightGridBakeTransient( entity->GetBindMaster( ).GetEntity( ) );
		}
	}
	return false;
}
