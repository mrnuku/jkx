#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../../Projectile.h"
#include "../../spawner.h"
#include "DeployedCharge.h"
#include "ProjectileLaunch.h"
#include "../../mp/match/MatchDeadline.h"
#include "../entity/ObjectTrajectory.h"
#include "../entity/Push.h"
#include "../mp/ObjectTrajectory.h"
#include "../mp/Player.h"
#include "../mp/Deployment.h"
#include "../mp/SiegeBrush.h"
#include "../jk3mp/Deployment.h"
#include "../ai/AlertEvents.h"
#include "../entity/IonCannon.h"

static constexpr float TRIPWIRE_EMITTER_OFFSET = 6.6f;


CLASS_DECLARATION( idProjectile, jkxDeployedCharge )
END_CLASS

jkxDeployedCharge::~jkxDeployedCharge( ) {
	ClearBeam( );
}

void jkxDeployedCharge::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( armedAt );
}

void jkxDeployedCharge::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( armedAt );
	beamValid = false;
}

void jkxDeployedCharge::TraceMount( ) const {
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "JKX_MOUNT spawn=%d armed=%d origin=(%s) axis=(%s)\n", gameLocal.GetSpawnId( this ), armedAt,
						  GetPhysics( )->GetOrigin( ).ToString( 3 ), GetPhysics( )->GetAxis( ).ToString( 3 ) );
	}
}

void jkxDeployedCharge::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idProjectile::WriteToSnapshot( msg );
	if ( !gameLocal.isMultiplayer ) {
		return;
	}
	msg.WriteBits( state == STUCK, 1 );
	if ( state == STUCK ) {
		// Native particle snapshots carry the world origin but only a master-relative axis.
		const idCQuat mount = GetPhysics( )->GetAxis( ).ToCQuat( );
		msg.WriteLong( armedAt );
		msg.WriteFloat( mount.x );
		msg.WriteFloat( mount.y );
		msg.WriteFloat( mount.z );
	}
}

void jkxDeployedCharge::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool mounted = state == STUCK;
	idProjectile::ReadFromSnapshot( msg );
	if ( !gameLocal.isMultiplayer || msg.IsReadOverflowed( ) || !msg.ReadBits( 1 ) ) {
		return;
	}
	const int deadline = msg.ReadLong( );
	idCQuat	  mount;
	mount.x = msg.ReadFloat( );
	mount.y = msg.ReadFloat( );
	mount.z = msg.ReadFloat( );
	if ( msg.IsReadOverflowed( ) || state != STUCK ) {
		return;
	}
	armedAt		  = deadline;
	applyRotation = false;
	GetPhysics( )->SetAxis( mount.ToMat3( ) );
	GetPhysics( )->PutToRest( );
	UpdateVisuals( );
	if ( !mounted ) {
		TraceMount( );
	}
}

bool jkxDeployedCharge::ActiveDeployment( ) const {
	return !IsHidden( ) && ( state == LAUNCHED || state == STUCK );
}

void jkxDeployedCharge::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, float timeSinceFire,
								float damagePower ) {
	const jkx::gameVariant_t variant		 = gameLocal.GameVariant( );
	const int				 role			 = spawnArgs.GetInt( "deploy" );
	const float				 deploymentSpeed = jkx::DeploymentSpeed( variant, role, spawnArgs.GetBool( "proximity" ) );
	if ( deploymentSpeed > 0.0f ) {
		spawnArgs.SetFloat( "speed", deploymentSpeed );
	}
	const bool arena =
		deploymentSpeed > 0.0f && ( variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP );
	nextTrapThink = 0;
	if ( arena && role == 1 ) {
		// ET_GENERAL mines run only TrapThink. Never integrate a projectile
		// prestep during creation or the first synchronized client snapshot.
		predictedProjectiles = false;
		prePredictTime		 = 0;
		trajectoryBase		 = start;
		trajectoryBase.SnapInt( );
		trajectoryTime = gameLocal.time;
		nextTrapThink  = mpMatchAddMillisecondsClamped( gameLocal.time, jkx::MineThinkDelayMP( true ) );
	}
	idProjectile::Launch( start, dir, arena ? vec3_origin : pushVelocity, timeSinceFire, damagePower );
	if ( arena ) {
		physicsObj.SetGravity( idVec3( 0, 0, -jkx::objectGravityMP ) );
	}
	const bool limited = variant == jkx::gameVariant_t::JK3MP
							 ? jkx::LimitDeploymentsJK3( role, cvarSystem->GetCVarBool( "net_allowCheats" ) )
							 : role == 1;
	if ( !limited || gameLocal.isClient ) {
		return;
	}
	idList<jkxDeployedCharge *> traps;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent != NULL; ent = ent->spawnNode.Next( ) ) {
		if ( ent != this && ent->IsType( Type ) ) {
			jkxDeployedCharge *trap = static_cast<jkxDeployedCharge *>( ent );
			if ( trap->GetOwner( ) == GetOwner( ) && trap->spawnArgs.GetInt( "deploy" ) == role &&
				 trap->ActiveDeployment( ) ) {
				traps.Append( trap );
			}
		}
	}
	// Raven leaves room for the incoming mine. This list excludes it,
	// so retain at most nine earlier deployments from the same owner.
	for ( int i = 0; i + 9 < traps.Num( ); ++i ) {
		traps[ i ]->Hide( );
		traps[ i ]->GetPhysics( )->SetContents( 0 );
		traps[ i ]->CancelEvents( &EV_Explode );
		traps[ i ]->PostEventMS( &EV_Remove, 0 );
	}
}

void jkxDeployedCharge::ThinkMatchPaused( int deltaMsec ) {
	idProjectile::ThinkMatchPaused( deltaMsec );
	if ( nextTrapThink && state == LAUNCHED ) {
		mpMatchShiftTimeOrigin( trajectoryTime, deltaMsec );
		mpMatchShiftOptionalDeadline( nextTrapThink, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( armedAt, deltaMsec );
}

void jkxDeployedCharge::RunProjectilePhysics( ) {
	if ( !nextTrapThink || state != LAUNCHED ) {
		idProjectile::RunProjectilePhysics( );
		return;
	}
	if ( !gameLocal.isClient && !IsHidden( ) && jkx::MineThinkDueMP( gameLocal.time, nextTrapThink ) ) {
		RunObjectMP( );
	}
}

void jkxDeployedCharge::RunObjectMP( ) {
	// G_RunThink services one deadline, without replaying missed ticks.
	const int now		   = gameLocal.time;
	nextTrapThink		   = mpMatchAddMillisecondsClamped( now, jkx::MineThinkDelayMP( false ) );
	const idVec3 oldOrigin = physicsObj.GetOrigin( );
	const idVec3 delta	   = physicsObj.GetLinearVelocity( );
	const float	 elapsed   = MS2SEC( now - trajectoryTime );
	idVec3		 end	   = trajectoryBase + delta * elapsed;
	end.z				   = trajectoryBase.z + jkx::ObjectTravelMP( delta.z, elapsed );
	if ( end == oldOrigin ) {
		return;
	}

	// The first trace starts at the unsnapped muzzle. LT_SIZE is half
	// the mounted extent and the flight hull never rotates with the model.
	const idBounds bounds( idVec3( -1.5f, -1.5f, -1.5f ), idVec3( 1.5f, 1.5f, 1.5f ) );
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, oldOrigin, end, bounds, MASK_SHOT_BOUNDINGBOX, this );
	if ( trace.fraction > 0.0f ) {
		physicsObj.SetOrigin( trace.endpos );
		UpdateVisuals( );
	}
	const bool pushed =
		gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && jkxPush::MoverTouchPushTriggers( *this, oldOrigin );
	const float gravity = -gameLocal.GetGravity( ).z;
	if ( pushed || ( trace.fraction == 1.0f && gravity == 0.0f ) ) {
		trajectoryBase = physicsObj.GetOrigin( );
		trajectoryTime = now;
	}
	if ( trace.fraction == 1.0f ) {
		if ( gravity == 0.0f ) {
			physicsObj.SetLinearVelocity( physicsObj.GetLinearVelocity( ) * jkx::ObjectFriction( gravity ) );
		}
		return;
	}

	// touchLaserTrap replaces the trajectory on both terminal paths.
	// The shared charge contact owns attachment and delayed explosions.
	bool hitTeleporter = false;
	Collide( trace, physicsObj.GetLinearVelocity( ), hitTeleporter );
}

bool jkxDeployedCharge::HasDetPacks( const idEntity *source, const char *weaponName ) {
	if ( idStr::Icmp( weaponName, "weapon_detpack" ) ) {
		return false;
	}
	if ( gameLocal.isClient && source && source->IsType( jkxMultiplayerPlayer::Type ) ) {
		return static_cast<const jkxMultiplayerPlayer *>( source )->HasDetPackPlanted( );
	}
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent != NULL; ent = ent->spawnNode.Next( ) ) {
		if ( ent->IsType( Type ) ) {
			const jkxDeployedCharge *pack = static_cast<jkxDeployedCharge *>( ent );
			if ( pack->GetOwner( ) == source && pack->spawnArgs.GetInt( "deploy" ) == 2 && pack->ActiveDeployment( ) &&
				 !pack->spawnArgs.GetBool( "remoteTriggered" ) ) {
				return true;
			}
		}
	}
	return false;
}

int jkxDeployedCharge::DetonateDetPacks( idEntity *source ) {
	int count = 0;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent != NULL; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( Type ) ) {
			continue;
		}
		jkxDeployedCharge *pack = static_cast<jkxDeployedCharge *>( ent );
		if ( pack->GetOwner( ) == source && pack->spawnArgs.GetInt( "deploy" ) == 2 && pack->ActiveDeployment( ) &&
			 !pack->spawnArgs.GetBool( "remoteTriggered" ) ) {
			// OpenJK charge_stick (Sil's fix) preserves the short detonation
			// deadline if a primed pack lands. Stick must leave this event queued.
			pack->spawnArgs.SetBool( "remoteTriggered", true );
			pack->CancelEvents( &EV_Explode );
			pack->PostEventMS( &EV_Explode, 100 + gameLocal.random.RandomInt( gameLocal.isMultiplayer ? 201 : 101 ) );
			++count;
		}
	}
	return count;
}

bool jkxDeployedCharge::Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) {
	if ( gameLocal.isClient && gameLocal.isMultiplayer ) {
		return idProjectile::Collide( collision, velocity, hitTeleporter );
	}
	idEntity *hit = collision.c.entityNum >= 0 && collision.c.entityNum < ENTITYNUM_MAX_NORMAL
						? gameLocal.entities[ collision.c.entityNum ]
						: NULL;
	// G_MissileImpact checks the ion shield before EF_MISSILE_STICK.
	if ( state == LAUNCHED && hit && hit->IsType( jkxIonCannon::Type ) &&
		 static_cast<jkxIonCannon *>( hit )->Shielded( ) ) {
		return idProjectile::Collide( collision, velocity, hitTeleporter );
	}
	if ( state == LAUNCHED && gameLocal.isMultiplayer && hit ) {
		const bool mine = spawnArgs.GetInt( "deploy" ) == 1;
		const bool moverTop =
			collision.c.normal.z > 0.0f && ( hit->IsType( idMover::Type ) || hit->IsType( idMover_Binary::Type ) ||
											 hit->IsType( idMover_Periodic::Type ) );
		const bool					   stationaryBrush = hit->IsType( jkxSiegeBrush::Type ) && !hit->GetBindMaster( );
		const jkx::deploymentContact_t contact =
			jkx::DeploymentContact( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, mine, hit == GetOwner( ),
									stationaryBrush, moverTop, hit->IsType( idProjectile::Type ) );
		hitTeleporter = false;
		if ( contact == jkx::deploymentContact_t::SKIP_OWNER ) {
			return false;
		}
		if ( contact == jkx::deploymentContact_t::REBOUND ) {
			idVec3 normal = collision.c.normal;
			normal.Normalize( );
			idVec3 rebound;
			for ( int i = 0; i < 3; ++i ) {
				// Preserve the Y normal for Z in both Raven versions of charge_stick.
				rebound[ i ] = jkx::DetPackRebound( velocity[ i ], normal[ i == 2 ? 1 : i ],
													1 + gameLocal.random.RandomInt( 10 ) );
			}
			// SlideMove must not reflect the adjusted velocity a second time.
			physicsObj.SetBouncyness( 0.0f, false );
			physicsObj.SetLinearVelocity( rebound );
			physicsObj.SetAxis( normal.ToMat3( ) );
			return false;
		}
		if ( contact == jkx::deploymentContact_t::DELAY || contact == jkx::deploymentContact_t::EXPLODE ) {
			physicsObj.SetOrigin( collision.endpos );
			HoldStuck( );
			physicsObj.SetContents( 0 );
			armedAt = -1;
			CancelEvents( &EV_Explode );
			PostEventMS( &EV_Explode, mine ? 100 : 0 );
			return true;
		}
	}
	if ( state == LAUNCHED && collision.c.entityNum != ENTITYNUM_NONE &&
		 ( hit == NULL || !hit->IsType( idActor::Type ) ) ) {
		const idVec3 normal	 = collision.c.normal;
		idVec3		 tangent = idMath::Fabs( normal.x ) < 0.9f ? idVec3( 1, 0, 0 ) : idVec3( 0, 1, 0 );
		tangent -= normal * ( tangent * normal );
		tangent.Normalize( );
		const bool	 tripMine = spawnArgs.GetInt( "deploy" ) == 1;
		if ( owner && !gameLocal.isClient && !gameLocal.isMultiplayer ) {
			float soundRadius = 128.0f;
			float sightRadius = 256.0f;
			if ( tripMine ) {
				const idDict *damage = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_splash_damage" ), false );
				const float	  radius = damage ? damage->GetFloat( "radius" ) : 0.0f;
				soundRadius			 = radius * 0.5f;
				sightRadius			 = radius * 2.0f;
			}
			jkx::AddAlertEvent( *owner.GetEntity( ), collision.endpos, soundRadius, jkx::alertLevel_t::DISCOVERED,
								jkx::alertType_t::SOUND );
			jkx::AddAlertEvent( *owner.GetEntity( ), collision.endpos, sightRadius, jkx::alertLevel_t::DISCOVERED,
								jkx::alertType_t::SIGHT );
		}
		const idMat3 mount	  = tripMine ? normal.ToMat3( ) : idMat3( tangent, normal.Cross( tangent ), normal );
		GetPhysics( )->SetAxis( mount );
		applyRotation	= false;
		trace_t contact = collision;
		contact.endpos	= tripMine ? collision.c.point + normal * CM_CLIP_EPSILON : collision.endpos + normal * 2.0f;
		Stick( contact, hit, velocity.ToNormal( ) );
		const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		armedAt = gameLocal.time +
				  ( academy && tripMine ? jkx::TrapActivationJK3( spawnArgs.GetBool( "proximity" ) ) : 1000 );
		if ( gameLocal.isMultiplayer ) {
			TraceMount( );
		}
		GetPhysics( )->SetContents( CONTENTS_BODY );
		if ( GetPhysics( )->GetClipModel( ) != NULL ) {
			GetPhysics( )->GetClipModel( )->SetOwner( this );
		}
		GetPhysics( )->LinkClip( );
		health		  = tripMine && !academy ? 15 : 5;
		fl.takedamage = true;
		BecomeActive( TH_THINK );
		hitTeleporter = false;
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_DEPLOY_STUCK name=%s role=%d proximity=%d armed=%d normal=(%s) origin=(%s)\n",
							  GetName( ), spawnArgs.GetInt( "deploy" ), int( spawnArgs.GetBool( "proximity" ) ),
							  armedAt, normal.ToString( 3 ), GetPhysics( )->GetOrigin( ).ToString( 3 ) );
		}
		return true;
	}
	return idProjectile::Collide( collision, velocity, hitTeleporter );
}

bool jkxDeployedCharge::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	if ( state != STUCK || spawnArgs.GetInt( "deploy" ) != 1 ) {
		return idProjectile::GetPhysicsToVisualTransform( origin, axis );
	}
	// The static mine model points along local +X, like the beam.
	origin.Zero( );
	axis = mat3_identity;
	return true;
}

void jkxDeployedCharge::ClearBeam( ) {
	if ( beamHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( beamHandle );
		beamHandle = -1;
	}
}

void jkxDeployedCharge::Hide( ) {
	idProjectile::Hide( );
	ClearBeam( );
}

bool jkxDeployedCharge::CheckProximity( const idVec3 &start ) {
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		const idEntity *source = GetOwner( );
		if ( !source || !source->IsType( idPlayer::Type ) || jkx::ProximityExpiredJK3( gameLocal.time, armedAt ) ) {
			return true;
		}
		const idPlayer &placer		 = *static_cast<const idPlayer *>( source );
		const bool		friendlyFire = gameLocal.serverInfo.GetBool( "si_teamDamage" );
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			const idPlayer *player = gameLocal.GetClientByNum( i );
			if ( !player || player == source || player->spectating || player->health <= 0 ||
				 player->GetInstance( ) != placer.GetInstance( ) ) {
				continue;
			}
			const float distanceSquared =
				( player->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( );
			if ( jkx::TriggersProximityJK3( distanceSquared, jkxMultiplayerPlayer::OnSameTeam( placer, *player ),
											friendlyFire ) ) {
				return true;
			}
		}
		return false;
	}
	bool tripped = gameLocal.time >= armedAt + SEC2MS( 40 );
	for ( int i = 0; !tripped && i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity == NULL || entity == GetOwner( ) || !entity->IsType( idActor::Type ) || entity->health <= 0 ||
			 ( entity->GetPhysics( )->GetOrigin( ) - start ).LengthSqr( ) >= 128.0f * 128.0f ) {
			continue;
		}
		idVec3 hit;
		if ( CanDamage( entity->GetPhysics( )->GetAbsBounds( ).GetCenter( ), hit ) ) {
			tripped = true;
			break;
		}
	}
	return tripped;
}

bool jkxDeployedCharge::TraceLaserTrap( const idVec3 &start ) {
	trace_t		   trace;
	const idBounds beamBounds( idVec3( -4.0f, -4.0f, -4.0f ), idVec3( 4.0f, 4.0f, 4.0f ) );
	gameLocal.TraceBounds( this, trace, start, start + GetPhysics( )->GetAxis( )[ 0 ] * 2048.0f, beamBounds,
						   MASK_SHOT_BOUNDINGBOX, this );
	beamEnd			 = trace.endpos;
	beamValid		 = true;
	idEntity *entity = trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL
						   ? gameLocal.entities[ trace.c.entityNum ]
						   : NULL;
	return entity != NULL && entity->IsType( idActor::Type );
}

void jkxDeployedCharge::Think( ) {
	idProjectile::Think( );
	beamValid = false;
	if ( state != STUCK || IsHidden( ) || spawnArgs.GetInt( "deploy" ) != 1 || armedAt < 0 ||
		 gameLocal.time < armedAt ) {
		ClearBeam( );
		return;
	}
	const idVec3 start	   = GetPhysics( )->GetOrigin( ) + GetPhysics( )->GetAxis( )[ 0 ] * TRIPWIRE_EMITTER_OFFSET;
	bool		 tripped   = false;
	const bool	 proximity = spawnArgs.GetBool( "proximity" );
	if ( gameLocal.isClient && gameLocal.isMultiplayer ) {
		if ( !proximity ) {
			TraceLaserTrap( start );
		}
		Present( );
		return;
	}
	if ( proximity ) {
		const int detonateAt = spawnArgs.GetInt( "proximity_detonate_at" );
		if ( detonateAt != 0 ) {
			if ( gameLocal.time >= detonateAt ) {
				Explode( NULL, true );
			}
			return;
		}
		tripped = CheckProximity( start );
	} else {
		tripped = TraceLaserTrap( start );
	}
	if ( tripped ) {
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_DEPLOY_TRIGGER name=%s proximity=%d\n", GetName( ),
							  int( spawnArgs.GetBool( "proximity" ) ) );
		}
		if ( proximity ) {
			spawnArgs.SetInt( "proximity_detonate_at",
							  gameLocal.time +
								  ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? gameLocal.msec : 200 ) );
		} else {
			Explode( NULL, true );
		}
		ClearBeam( );
		return;
	}
	Present( );
}

void jkxDeployedCharge::Present( ) {
	idProjectile::Present( );
	if ( !beamValid || !ActiveDeployment( ) ) {
		ClearBeam( );
		return;
	}
	const idMaterial *material = declManager->FindMaterial( spawnArgs.GetString( "mtr_trip_beam" ), false );
	if ( material == NULL ) {
		ClearBeam( );
		return;
	}
	renderEntity_t beam;
	memset( &beam, 0, sizeof( beam ) );
	beam.entityNum	  = entityNumber;
	beam.origin		  = GetPhysics( )->GetOrigin( ) + GetPhysics( )->GetAxis( )[ 0 ] * TRIPWIRE_EMITTER_OFFSET;
	beam.axis		  = mat3_identity;
	beam.hModel		  = renderModelManager->FindModel( "_beam" );
	beam.customShader = material;
	beam.noShadow	  = true;
	beam.noSelfShadow = true;
	beam.bounds		  = idBounds( vec3_origin );
	beam.bounds.AddPoint( beamEnd - beam.origin );
	beam.bounds.ExpandSelf( 2.0f );
	for ( int i = 0; i < 4; ++i ) {
		beam.shaderParms[ i ] = 1.0f;
	}
	for ( int i = 0; i < 3; ++i ) {
		beam.shaderParms[ SHADERPARM_BEAM_END_X + i ] = beamEnd[ i ];
	}
	beam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = 2.125f;
	if ( beamHandle == -1 ) {
		beamHandle = gameRenderWorld->AddEntityDef( &beam );
	} else {
		gameRenderWorld->UpdateEntityDef( beamHandle, &beam );
	}
}
