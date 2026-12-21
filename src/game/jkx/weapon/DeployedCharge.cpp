#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../../Projectile.h"
#include "../../spawner.h"
#include "DeployedCharge.h"
#include "ProjectileLaunch.h"
#include "../mp/ObjectContact.h"
#include "../../mp/match/MatchDeadline.h"
#include "../entity/ObjectTrajectory.h"
#include "../entity/ItemMotion.h"
#include "../entity/Push.h"
#include "../mp/ObjectTrajectory.h"
#include "../mp/Player.h"
#include "../mp/Deployment.h"
#include "../mp/SiegeBrush.h"
#include "../jk3mp/Deployment.h"
#include "../ai/AlertEvents.h"
#include "../ai/NPC.h"
#include "../sp/weapon/StickyImpact.h"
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
	arenaPack		 = arena && role == 2;
	nextTrapThink = 0;
	detPackBlowAt	 = 0;
	idVec3 origin	 = start;
	idVec3 direction = dir;
	if ( arenaPack ) {
		direction.Normalize( );
		// WP_DropDetPack backs off four units from the firing muzzle.
		origin -= direction * 4.0f;
		throwAngles = direction.ToAngles( );
	}
	if ( arena ) {
		// Both use server object trajectories. Detpacks additionally move
		// as items each frame and keep the unsnapped launch point.
		predictedProjectiles = false;
		prePredictTime		 = 0;
		trajectoryBase		 = origin;
		if ( !arenaPack ) {
			trajectoryBase.SnapInt( );
		}
		trajectoryTime = gameLocal.time;
		nextTrapThink  = mpMatchAddMillisecondsClamped( gameLocal.time, jkx::MineThinkDelayMP( !arenaPack ) );
	}
	idProjectile::Launch( origin, direction, arena ? vec3_origin : pushVelocity, timeSinceFire, damagePower );
	if ( arenaPack ) {
		health			 = 1;
		fl.takedamage	 = !gameLocal.isClient;
		idEntity *placer = GetOwner( );
		if ( placer && !gameLocal.isClient && placer->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( placer )->PredictDetPack( true );
		}
	} else if ( arena ) {
		fl.takedamage = false;
	}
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
	}
	mpMatchShiftOptionalDeadline( nextTrapThink, deltaMsec );
	mpMatchShiftOptionalDeadline( armedAt, deltaMsec );
	mpMatchShiftOptionalDeadline( detPackBlowAt, deltaMsec );
}

void jkxDeployedCharge::RunProjectilePhysics( ) {
	if ( !nextTrapThink || state != LAUNCHED ) {
		// The first sweep after a rebound gets G_MissileStick's 10 ms head start.
		// Keep it in saved spawn args across a save between the two frames.
		if ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "sticky_rebound" ) ) {
			predictTime += jkx::STICKY_LEAD_SP;
			spawnArgs.Delete( "sticky_rebound" );
		}
		idProjectile::RunProjectilePhysics( );
		// Particle physics applies a full frame of gravity after Collide. Commit
		// the trajectory sampled at the actual hit time only after that step.
		if ( stickyContact == stickyContact_t::REBOUND ) {
			physicsObj.SetLinearVelocity( stickyVelocity );
			spawnArgs.SetBool( "sticky_rebound", true );
		} else if ( stickyContact == stickyContact_t::STOP ) {
			physicsObj.PutToRest( );
			// Only the unmounted detpack has a free-entity think. A trip mine
			// without a mount has no think yet and must not arm here.
			if ( spawnArgs.GetInt( "deploy" ) == 2 && !spawnArgs.GetBool( "remoteTriggered" ) ) {
				PostEventMS( &EV_Remove, 100 );
			}
		}
		stickyContact = stickyContact_t::NONE;
		return;
	}
	if ( gameLocal.isClient || IsHidden( ) ) {
		return;
	}
	if ( arenaPack ) {
		RunDetPackMP( );
	} else if ( jkx::MineThinkDueMP( gameLocal.time, nextTrapThink ) ) {
		RunObjectMP( );
	}
}

void jkxDeployedCharge::RetireDetPackMP( ) {
	fl.takedamage = false;
	detPackBlowAt = 0;
	CancelEvents( NULL );
	Hide( );
	physicsObj.SetContents( 0 );
	physicsObj.PutToRest( );
	PostEventMS( &EV_Remove, 0 );
}

void jkxDeployedCharge::DetPackPainMP( ) {
	if ( gameLocal.isClient || !fl.takedamage || !ActiveDeployment( ) ) {
		return;
	}
	fl.takedamage	= false;
	const int delay = jkx::DetPackDamageDelayMP( gameLocal.random.RandomInt( 51 ) );
	detPackBlowAt	= mpMatchAddMillisecondsClamped( gameLocal.time, delay );
}

bool jkxDeployedCharge::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !arenaPack ) {
		return idProjectile::Pain( inflictor, attacker, damage, dir, location );
	}
	DetPackPainMP( );
	return true;
}

void jkxDeployedCharge::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !arenaPack ) {
		idProjectile::Killed( inflictor, attacker, damage, dir, location );
		return;
	}
	DetPackPainMP( );
}

void jkxDeployedCharge::DetPackBlowMP( ) {
	detPackBlowAt	 = 0;
	fl.takedamage	 = false;
	idEntity *target = GetBindMaster( );
	if ( target && target->IsType( jkxSiegeBrush::Type ) && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		// charge_stick records a direct target only for stationary breakables.
		idEntityPtr<idEntity> self( this );
		target->Damage( this, GetOwner( ), physicsObj.GetAxis( )[ 2 ], "detpack_damage", 1.0f, INVALID_JOINT );
		if ( !self.GetEntity( ) || !ActiveDeployment( ) ) {
			return;
		}
	}
	// The shared declaration has 100 direct damage. Both arenas apply
	// 200 splash at the same radius through the native radius callback.
	damagePower = 2.0f;
	Explode( NULL, true );
}

void jkxDeployedCharge::RunDetPackMP( ) {
	// G_RunItem links the entire frame's sweep before G_RunThink. A due
	// G_RunObject can therefore trace the remainder and touch first.
	const int	 now	 = gameLocal.time;
	const float	 elapsed = MS2SEC( now - trajectoryTime );
	const idVec3 delta	 = physicsObj.GetLinearVelocity( );
	idVec3		 end	 = trajectoryBase + delta * elapsed;
	end.z				 = trajectoryBase.z + jkx::ObjectTravelMP( delta.z, elapsed );
	const idBounds bounds( idVec3( -2, -2, -2 ), idVec3( 2, 2, 2 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, physicsObj.GetOrigin( ), end, bounds, MASK_SHOT_BOUNDINGBOX, this );
	physicsObj.SetOrigin( trace.endpos );
	UpdateVisuals( );
	if ( detPackBlowAt ) {
		if ( now >= detPackBlowAt ) {
			DetPackBlowMP( );
			return;
		}
	} else if ( jkx::MineThinkDueMP( now, nextTrapThink ) ) {
		idAngles angles = throwAngles;
		angles.pitch += jkx::ObjectTravelMP( 300.0f, elapsed );
		physicsObj.SetAxis( angles.ToMat3( ) );
		idEntityPtr<idEntity> self( this );
		RunObjectMP( );
		if ( !self.GetEntity( ) || !ActiveDeployment( ) ) {
			return;
		}
	}
	if ( !jkx::DetPackContactMP( trace.fraction ) ) {
		return;
	}
	if ( jkx::NoDrop( *this, physicsObj.GetOrigin( ) ) ) {
		RetireDetPackMP( );
		return;
	}
	// drop_charge never sets physicsBounce. G_BounceItem still calls
	// charge_stick with zero trDelta, leaving the original base and clock
	// intact when an actor rejects the charge.
	if ( state == LAUNCHED ) {
		physicsObj.SetLinearVelocity( vec3_origin );
		bool hitTeleporter = false;
		Collide( trace, vec3_origin, hitTeleporter );
	} else if ( state == STUCK && !GetBindMaster( ) ) {
		const idVec3 origin =
			trace.c.normal.z > 0.0f ? jkx::RestItem( trace.endpos, true ) : physicsObj.GetOrigin( ) + trace.c.normal;
		SetOrigin( origin );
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
	const float	   extent = arenaPack ? 2.0f : 1.5f;
	const idBounds bounds( idVec3( -extent, -extent, -extent ), idVec3( extent, extent, extent ) );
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

	const idVec3 velocity = physicsObj.GetLinearVelocity( );
	const int	 number	  = trace.c.entityNum;
	idEntity	*other	  = number >= 0 && number < ENTITYNUM_MAX_NORMAL ? gameLocal.entities[ number ] : NULL;
	if ( other && other != GetOwner( ) && ( trace.fraction > 0.0f || other->fl.takedamage ) ) {
		idEntityPtr<idEntity> self( this );
		jkx::ObjectContactMP( *this, *other, velocity, gravity );
		if ( !self.GetEntity( ) || state != LAUNCHED || IsHidden( ) ) {
			return;
		}
	}
	// A level floor stops an object before its touch callback. A pack
	// has no EF_BOUNCE flags, so a steep impact retains its delta here.
	const bool stopped = arenaPack && jkx::ObjectStopsMP( gravity, trace.fraction, trace.c.normal.z );
	if ( stopped ) {
		trajectoryBase = physicsObj.GetOrigin( );
		trajectoryTime = now;
		physicsObj.SetLinearVelocity( vec3_origin );
	}
	bool hitTeleporter = false;
	Collide( trace, stopped ? vec3_origin : velocity, hitTeleporter );
}

bool jkxDeployedCharge::HasDetPacks( const idEntity *source, const char *weaponName ) {
	if ( idStr::Icmp( weaponName, "weapon_detpack" ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer && source && source->IsType( jkxMultiplayerPlayer::Type ) ) {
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

void jkxDeployedCharge::RemoveDetPacks( idEntity &source ) {
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( Type ) ) {
			continue;
		}
		jkxDeployedCharge *pack = static_cast<jkxDeployedCharge *>( ent );
		if ( pack->arenaPack && pack->GetOwner( ) == &source && pack->ActiveDeployment( ) ) {
			pack->RetireDetPackMP( );
		}
	}
}

int jkxDeployedCharge::DetonateDetPacks( idEntity *source ) {
	if ( gameLocal.isMultiplayer && source && source->IsType( jkxMultiplayerPlayer::Type ) ) {
		jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( source );
		if ( gameLocal.isClient || !player->HasDetPackPlanted( ) ) {
			return 0;
		}
		// G_FreeEntity does not clear this bit when the last pack enters
		// a no-drop volume. Only the next remote command consumes it.
		player->PredictDetPack( false );
	}
	int count = 0;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent != NULL; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( Type ) ) {
			continue;
		}
		jkxDeployedCharge *pack = static_cast<jkxDeployedCharge *>( ent );
		if ( pack->GetOwner( ) == source && pack->spawnArgs.GetInt( "deploy" ) == 2 && pack->ActiveDeployment( ) &&
			 !pack->spawnArgs.GetBool( "remoteTriggered" ) ) {
			// OpenJK charge_stick (Sil's fix) preserves the short detonation
			// deadline if a primed pack lands. SP retains the native event.
			pack->spawnArgs.SetBool( "remoteTriggered", true );
			pack->CancelEvents( &EV_Explode );
			if ( pack->arenaPack ) {
				const int delay		= jkx::DetPackRemoteDelayMP( gameLocal.random.RandomFloat( ) );
				pack->detPackBlowAt = mpMatchAddMillisecondsClamped( gameLocal.time, delay );
			} else {
				pack->PostEventMS( &EV_Explode, 100 + gameLocal.random.RandomInt( 101 ) );
			}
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
			if ( arenaPack ) {
				DetPackBlowMP( );
			} else {
				PostEventMS( &EV_Explode, mine ? 100 : 0 );
			}
			return true;
		}
	}
	const bool reboundSP =
		hit && !gameLocal.isMultiplayer &&
		jkx::StickyReboundSP( gameLocal.GameVariant( ), hit->IsType( jkxNPC::Type ),
							  !idStr::Icmp( hit->spawnArgs.GetString( "source_classname" ), "misc_model_breakable" ) );
	if ( state == LAUNCHED && collision.c.entityNum != ENTITYNUM_NONE &&
		 ( reboundSP || hit == NULL || !hit->IsType( idActor::Type ) ) ) {
		const idVec3 normal	 = collision.c.normal;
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
		if ( reboundSP ) {
			const int	 elapsed  = predictTime + static_cast<int>( ( gameLocal.time - gameLocal.GetPreviousTime( ) ) *
																	collision.fraction );
			const idVec3 incoming = velocity + physicsObj.GetGravity( ) * MS2SEC( elapsed );
			stickyVelocity		  = incoming + normal * jkx::StickyImpulseSP( incoming * normal );
			stickyContact =
				jkx::StickyStopsSP( normal.z, stickyVelocity.z ) ? stickyContact_t::STOP : stickyContact_t::REBOUND;
			physicsObj.SetBouncyness( 0.0f, false );
			hitTeleporter = false;
			return false;
		}
		idVec3 tangent = idMath::Fabs( normal.x ) < 0.9f ? idVec3( 1, 0, 0 ) : idVec3( 0, 1, 0 );
		tangent -= normal * ( tangent * normal );
		tangent.Normalize( );
		const idMat3 mount	  = tripMine ? normal.ToMat3( ) : idMat3( tangent, normal.Cross( tangent ), normal );
		GetPhysics( )->SetAxis( mount );
		applyRotation	= false;
		trace_t contact = collision;
		if ( !tripMine && !arenaPack ) {
			contact.endpos = collision.endpos + normal * 2.0f;
		} else if ( !gameLocal.isMultiplayer ) {
			contact.endpos = collision.c.point + normal * CM_CLIP_EPSILON;
		}
		Stick( contact, hit, velocity.ToNormal( ) );
		const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const bool arenaMine = gameLocal.isMultiplayer && tripMine;
		const bool alternate = spawnArgs.GetBool( "proximity" );
		const int  delay	 = arenaMine ? jkx::TrapActivationMP( alternate ) : 1000;
		armedAt				 = mpMatchAddMillisecondsClamped( gameLocal.time, delay );
		nextTrapThink		 = arenaMine ? armedAt : 0;
		if ( gameLocal.isMultiplayer ) {
			TraceMount( );
		}
		GetPhysics( )->SetContents( CONTENTS_BODY );
		if ( GetPhysics( )->GetClipModel( ) != NULL ) {
			GetPhysics( )->GetClipModel( )->SetOwner( this );
		}
		GetPhysics( )->LinkClip( );
		if ( arenaPack ) {
			detPackBlowAt = mpMatchAddMillisecondsClamped( gameLocal.time,
														   jkx::DetPackMountDelayMP( gameLocal.time, detPackBlowAt ) );
		} else {
			health		  = tripMine && !arenaMine ? 15 : 5;
			fl.takedamage = !arenaMine || !jkx::TimedTrapMP( academy, alternate );
		}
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
	if ( gameLocal.isMultiplayer ) {
		const idVec3 origin = GetPhysics( )->GetOrigin( );
		gameLocal.TracePoint( this, trace, origin, origin + GetPhysics( )->GetAxis( )[ 0 ] * 1024.0f,
							  MASK_SHOT_BOUNDINGBOX, this );
		beamEnd		  = trace.endpos;
		beamValid	  = true;
		idEntity *hit = trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL
							? gameLocal.entities[ trace.c.entityNum ]
							: NULL;
		return jkx::TripwireTriggeredMP( hit && hit->IsType( idActor::Type ), trace.fraction == 0.0f );
	}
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
	if ( arenaPack && !gameLocal.isClient && state == STUCK && !IsHidden( ) && detPackBlowAt > 0 &&
		 gameLocal.time >= detPackBlowAt ) {
		DetPackBlowMP( );
		return;
	}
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
		if ( gameLocal.isMultiplayer ) {
			if ( jkx::TimedTrapMP( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, proximity ) ) {
				Explode( NULL, true );
			} else if ( CheckProximity( start ) ) {
				// proxMineThink changes think at level.time, serviced next frame.
				armedAt = -1;
				CancelEvents( &EV_Explode );
				PostEventMS( &EV_Explode, gameLocal.msec );
			}
			return;
		}
		const int detonateAt = spawnArgs.GetInt( "proximity_detonate_at" );
		if ( detonateAt != 0 ) {
			if ( gameLocal.time >= detonateAt ) {
				Explode( NULL, true );
			}
			return;
		}
		tripped = CheckProximity( start );
	} else {
		if ( gameLocal.isMultiplayer ) {
			if ( !jkx::MineThinkDueMP( gameLocal.time, nextTrapThink ) ) {
				beamValid = true;
				return;
			}
			nextTrapThink = mpMatchAddMillisecondsClamped( gameLocal.time, jkx::MineThinkDelayMP( false ) );
		}
		tripped = TraceLaserTrap( start );
	}
	if ( tripped ) {
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_DEPLOY_TRIGGER name=%s proximity=%d\n", GetName( ),
							  int( spawnArgs.GetBool( "proximity" ) ) );
		}
		if ( proximity ) {
			spawnArgs.SetInt( "proximity_detonate_at", gameLocal.time + 200 );
		} else if ( gameLocal.isMultiplayer ) {
			armedAt = -1;
			CancelEvents( &EV_Explode );
			PostEventMS( &EV_Explode, 50 );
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
