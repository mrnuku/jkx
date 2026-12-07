// Loose pickups and articulated corpses use different native physics from living Jedi.
static bool IsLooseForceTarget( const idEntity &entity ) {
	return entity.IsType( jkxSeveredLimb::Type ) || ( entity.IsType( idItem::Type ) && entity.spawnArgs.GetBool( "dropped" ) ) ||
		   ( entity.IsType( idActor::Type ) && entity.health <= 0 &&
			 static_cast<const idActor &>( entity ).IsActiveAF( ) );
}

static idEntity *FindAimedLooseTarget( const idVec3 &eye, const idVec3 &forward, float distance, idEntity *nearest ) {
	// Pickup triggers and ragdoll bodies are outside the ordinary shot mask.
	// Only consider intersections in front of the first ordinary obstruction.
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( !IsLooseForceTarget( *entity ) || entity->IsHidden( ) || entity->GetBindMaster( ) ||
			 entity->spawnArgs.GetBool( "force_immune" ) ) {
			continue;
		}
		idPhysics *physics = entity->GetPhysics( );
		for ( int i = 0; i < physics->GetNumClipModels( ); ++i ) {
			const idClipModel *clip = physics->GetClipModel( i );
			float			   entry;
			if ( clip != NULL &&
				 clip->GetBounds( ).RayIntersection( ( eye - clip->GetOrigin( ) ) * clip->GetAxis( ).Transpose( ),
													 forward * clip->GetAxis( ).Transpose( ), entry ) &&
				 entry >= 0.0f && entry < distance ) {
				distance = entry;
				nearest	 = entity;
			}
		}
	}
	return nearest;
}

static bool ThrowLooseTarget( idPlayer &player, idEntity &entity, bool pull, int rank ) {
	idPhysics	*physics = entity.GetPhysics( );
	const idVec3 up		 = -player.GetPhysics( )->GetGravityNormal( );
	idVec3		 origin	 = player.GetPhysics( )->GetOrigin( );
	const bool	 item	 = entity.IsType( idItem::Type );
	if ( pull && item ) {
		origin += up * ( player.GetPhysics( )->GetBounds( ).Size( ).z / 3.0f );
	}
	idVec3		direction = physics->GetAbsBounds( ).GetCenter( ) - origin;
	const float distance  = direction.Normalize( );
	if ( distance <= 0.0f ) {
		return false;
	}
	if ( pull ) {
		direction = -direction;
	}
	if ( item ) {
		// Outcast ForceThrow adds velocity and guarantees lift for an item on the floor.
		const float knockback = pull ? Min( distance, 200.0f ) : Max( 200.0f - distance, 100.0f );
		idVec3		velocity  = physics->GetLinearVelocity( ) + direction * ( 4.0f * knockback );
		velocity += up * ( 3.5f * knockback * ( direction * up ) );
		velocity += up * Max( 0.0f, knockback - velocity * up );
		physics->SetLinearVelocity( velocity );
	} else {
		// Apply the blast to a detached limb or to each articulated body. Q4 handles contacts, tumbling and settling.
		entity.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
		const float	 speed = 200.0f + 70.0f * rank;
		const idVec3 kick  = direction * speed + up * Max( 0.0f, 0.55f * speed - direction * up * speed );
		for ( int i = 0; i < physics->GetNumClipModels( ); ++i ) {
			physics->ApplyImpulse( i, physics->GetAbsBounds( i ).GetCenter( ), kick * physics->GetMass( i ) );
		}
	}
	return true;
}
