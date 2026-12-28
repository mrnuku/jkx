// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "../../../Projectile.h"
#include "../Player.h"
#include "../../ai/NPC.h"
#include "../../jk3mp/BrushDamage.h"
#include "../../jk3mp/Dispenser.h"
#include "ArenaEmplaced.h"
#include "EmplacedPolicy.h"

CLASS_DECLARATION( idAnimatedEntity, jkxArenaEmplaced )
EVENT( EV_Activate, jkxArenaEmplaced::Event_Use )
END_CLASS

void jkxArenaEmplaced::Spawn( ) {
	if ( !gameLocal.isMultiplayer || ( GetGameTitle( ) != jkx::GAME_JK2 && GetGameTitle( ) != jkx::GAME_JK3 ) ) {
		if ( !gameLocal.isClient ) {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	canRespawn			= ( spawnArgs.GetInt( "spawnflags" ) & 1 ) != 0;
	// SP_emplaced_gun overwrites the parsed splash fields in both arenas.
	spawnArgs.SetInt( "splashDamage", 80 );
	spawnArgs.SetInt( "splashRadius", 128 );
	health				= jkx::EmplacedHealthMP( canRespawn );
	const idVec3 angles = spawnArgs.GetVector( "source_angles" );
	baseAngles.Set( angles.x, angles.y, angles.z );
	aim		   = baseAngles;
	constraint = spawnArgs.GetFloat( "constraint", "60" );
	GetPhysics( )->SetAxis( mat3_identity );
	const idBounds bounds( idVec3( -30, -20, 8 ), idVec3( 30, 20, 60 ) );
	const idVec3   origin = GetPhysics( )->GetOrigin( );
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, origin, origin - idVec3( 0, 0, 1024 ), bounds, MASK_SOLID, this );
	if ( trace.fraction > 0 && trace.fraction < 1 ) {
		GetPhysics( )->SetOrigin( trace.endpos );
	}
	GetPhysics( )->SetClipBox( bounds, 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	barrel		  = GetAnimator( )->GetJointHandle( "Bone02" );
	fl.usable	  = true;
	fl.takedamage = true;
	nextThink	  = gameLocal.time + 50;
	UpdateAppearance( );
	BecomeActive( TH_THINK );
}

jkxArenaEmplaced::~jkxArenaEmplaced( ) {
	ClearWarningMP( );
	Release( );
}

bool jkxArenaEmplaced::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin = vec3_origin;
	axis   = baseAngles.ToMat3( );
	return true;
}

const idPlayer *jkxArenaEmplaced::OperatorJK3MP( ) const {
	const jkxMultiplayerPlayer *player = occupant.GetEntity( );
	return player && OccupiedBy( *player ) ? player : NULL;
}

bool jkxArenaEmplaced::OccupiedBy( const jkxMultiplayerPlayer &player ) const {
	return occupant.GetEntity( ) == &player && ownerLife == player.predicted.life &&
		   player.GetInstance( ) == GetInstance( );
}

static idVec3 EmplacedPlayerOrigin( const idActor &player ) {
	idVec3 origin = player.GetPhysics( )->GetOrigin( );
	origin.z += player.GetPhysics( )->GetBounds( )[ 0 ].z + 24;
	return origin;
}

void jkxArenaEmplaced::Event_Use( idEntity *activator ) {
	if ( !gameLocal.isServer || health <= 0 || occupant.GetEntity( ) || npc.GetEntity( ) || !activator ||
		 activator->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && activator->IsType( jkxNPC::Type ) ) {
		jkxNPC		&actor	  = *static_cast<jkxNPC *>( activator );
		idVec3		 toGun	  = GetPhysics( )->GetOrigin( ) - EmplacedPlayerOrigin( actor );
		const float	 z		  = -toGun.z;
		const float	 distance = toGun.Normalize( );
		const idVec3 forward  = baseAngles.ToForward( );
		idVec3		 eyes;
		idMat3		 axis;
		actor.GetViewPos( eyes, axis );
		if ( actor.health <= 0 || actor.IsHidden( ) || actor.IsInVehicle( ) || actor.spawnArgs.GetInt( "emplaced" ) ||
			 !jkx::EmplacedUseMP( true, gameLocal.time, actor.spawnArgs.GetInt( "emplacedTime" ), false,
								  actor.spawnArgs.GetInt( "forceHandExtend" ) != 0, actor.IsCrouching( ), z, distance,
								  axis[ 0 ] * forward, toGun * forward ) ) {
			return;
		}
		npc			 = &actor;
		ownerSpawnId = npc.GetSpawnId( );
		actor.spawnArgs.SetInt( "emplaced", gameLocal.GetSpawnId( this ) );
		actor.spawnArgs.SetInt( "emplacedIndex", entityNumber );
		nextShot = gameLocal.time;
		aim		 = Aim( axis.ToAngles( ) );
		return;
	}
	if ( !activator->IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( activator );
	if ( player.health <= 0 || player.spectating || player.IsJediMasterMP( ) || player.UsingEmplaced( ) ||
		 player.IsInVehicle( ) || player.spawnArgs.GetBool( "using_eweb" ) ) {
		return;
	}
	const bool	 academy  = GetGameTitle( ) == jkx::GAME_JK3;
	idVec3		 toGun	  = GetPhysics( )->GetOrigin( ) - EmplacedPlayerOrigin( player );
	const float	 z		  = -toGun.z;
	const float	 distance = toGun.Normalize( );
	const idVec3 forward  = baseAngles.ToForward( );
	// Outcast checks weaponTime. A hidden first-person model on the
	// dedicated server must not prevent an otherwise idle player mounting.
	const bool changing =
		player.weapon && ( player.GetCurrentWeapon( ) != player.GetIdealWeapon( ) || player.weapon->IsLowering( ) );
	const bool weaponBusy = player.SaberBusy( ) || changing || ( player.weapon && player.weapon->IsReloading( ) );
	const bool handBusy = player.predicted.hand != jkx::handExtend_t::None;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_MOUNT_CHECK slot=%d time=%d until=%d weaponBusy=%d handBusy=%d crouched=%d z=%.2f "
						  "distance=%.2f facing=%.2f approach=%.2f\n",
						  player.entityNumber, gameLocal.time, player.emplacedTime, int( weaponBusy ), int( handBusy ),
						  int( player.IsCrouching( ) ), z, distance, player.viewAngles.ToForward( ) * forward,
						  toGun * forward );
	}
	if ( !jkx::EmplacedUseMP( academy, gameLocal.time, player.emplacedTime, weaponBusy, handBusy, player.IsCrouching( ),
							  z, distance, player.viewAngles.ToForward( ) * forward, toGun * forward ) ) {
		// Raven emplaced_gun_use allows a technician facing the wrong way
		// to repair the gun, but only after passing the reach and posture gates.
		if ( academy && jkx::EmplacedReachMP( academy, gameLocal.time, player.emplacedTime, weaponBusy, handBusy,
											  player.IsCrouching( ), z, distance ) ) {
			TryHeal( player );
		}
		return;
	}
	// The MP emplacement neither binds nor teleports its user. Keep the
	// previous weapon equipped beneath the temporary gun command owner.
	occupant		= &player;
	ownerLife		= player.predicted.life;
	ownerSpawnId	= occupant.GetSpawnId( );
	player.emplaced = this;
	useHeld			= true;
	nextShot =
		academy && player.buttonHold.Active( ownerLife, gameLocal.time ) ? player.buttonHold.until : gameLocal.time;
	aim = Aim( player.viewAngles );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_EMPLACED enter gun=%d slot=%d life=%d time=%d weapon=%d\n", entityNumber,
						  player.entityNumber, ownerLife, gameLocal.time, player.GetCurrentWeapon( ) );
	}
}

bool jkxArenaEmplaced::TryHeal( idPlayer &actor ) {
	// SP_emplaced_gun sets maxHealth after reducing respawnable guns
	// to forty percent. Repairs cannot restore the other sixty percent.
	return GetGameTitle( ) == jkx::GAME_JK3 && jkx::TryHealJK3MP( actor, *this, jkx::EmplacedHealthMP( canRespawn ) );
}

void jkxArenaEmplaced::Release( ) {
	jkxNPC *actor = npc.GetEntity( );
	if ( actor && actor->spawnArgs.GetInt( "emplaced" ) == gameLocal.GetSpawnId( this ) ) {
		actor->spawnArgs.Delete( "emplaced" );
		actor->spawnArgs.Delete( "emplacedIndex" );
		actor->spawnArgs.SetInt( "emplacedTime", gameLocal.time + 1000 );
	}
	npc							   = NULL;
	jkxMultiplayerPlayer *player   = occupant.GetEntity( );
	const bool			  sameLife = player && ownerLife == player->predicted.life;
	if ( player && player->emplaced.GetEntity( ) == this ) {
		player->emplaced = NULL;
		if ( gameLocal.isServer && sameLife ) {
			player->emplacedTime = gameLocal.time + 1000;
		}
	}
	// A stale spawn ID still identifies the departing slot. Never attribute
	// a replacement player's weapon to that earlier occupant.
	if ( occupant.GetSpawnId( ) && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_EMPLACED %s gun=%d slot=%d life=%d time=%d weapon=%d\n",
						  gameLocal.isServer ? "exit" : "unbind", entityNumber, occupant.GetEntityNum( ), ownerLife,
						  gameLocal.time, sameLife ? player->GetCurrentWeapon( ) : -1 );
	}
	occupant	 = NULL;
	ownerLife	 = 0;
	ownerSpawnId = 0;
}

void jkxArenaEmplaced::UpdateUser( ) {
	if ( jkxNPC *actor = npc.GetEntity( ) ) {
		if ( actor->health <= 0 || health <= 0 || actor->IsHidden( ) || actor->GetInstance( ) != GetInstance( ) ||
			 actor->spawnArgs.GetInt( "emplaced" ) != gameLocal.GetSpawnId( this ) ||
			 ( GetPhysics( )->GetOrigin( ) - EmplacedPlayerOrigin( *actor ) ).LengthSqr( ) > 64 * 64 ) {
			Release( );
		}
		return;
	}
	jkxMultiplayerPlayer *player = occupant.GetEntity( );
	if ( !player || !OccupiedBy( *player ) || player->health <= 0 || player->spectating || player->noclip ||
		 player->emplaced.GetEntity( ) != this || player->IsJediMasterMP( ) || health <= 0 ||
		 ( GetPhysics( )->GetOrigin( ) - EmplacedPlayerOrigin( *player ) ).Length( ) > 64 ) {
		Release( );
		return;
	}
	if ( !( player->usercmd.buttons & BUTTON_USE ) ) {
		useHeld = false;
	} else if ( !useHeld ) {
		Release( );
	}
}

idAngles jkxArenaEmplaced::Aim( const idAngles &view ) const {
	idAngles result	  = view;
	result.pitch	  = jkx::EmplacedPitchMP( result.pitch );
	const float delta = idMath::AngleDelta( view.yaw, baseAngles.yaw );
	result.yaw		  = baseAngles.yaw + jkx::EmplacedYawMP( GetGameTitle( ) == jkx::GAME_JK3, delta, constraint );
	return result;
}

void jkxArenaEmplaced::Command( jkxMultiplayerPlayer &player, usercmd_t &cmd ) {
	const bool reciprocal = occupant.GetEntity( ) == &player && player.emplaced.GetEntity( ) == this;
	// Outcast TryUse runs after the duel update but before PM_Weapon.
	// It can occupy the gun this tick. Drop it before firing and still
	// apply the ordinary remount delay, even on a simultaneous attack.
	if ( reciprocal &&
		 jkx::EmplacedWeaponBlockedMP( player.IsJediMasterMP( ), player.spawnArgs.GetInt( "privateDuelOpponent" ) ) ) {
		Release( );
		return;
	}
	if ( !jkx::MountedUserMP( health, ownerLife, player.predicted.life, player.health, player.spectating,
							  fl.networkStale || player.fl.networkStale, player.GetInstance( ) == GetInstance( ) ) ||
		 !jkx::MountedCommandMP( reciprocal, player.noclip, gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) ) {
		return;
	}
	const bool	   academy = GetGameTitle( ) == jkx::GAME_JK3;
	const idAngles capped  = Aim( player.viewAngles );
	if ( academy ) {
		const float excess = idMath::Fabs( idMath::AngleDelta( capped.yaw, player.viewAngles.yaw ) );
		if ( excess > 1 ) {
			idAngles view = player.viewAngles;
			view.yaw	  = capped.yaw;
			player.SetViewAngles( view );
		} else {
			player.viewAngles.yaw = capped.yaw;
		}
	} else if ( player.IsLocalClient( ) ) {
		// Outcast constrains the local turn extent about the direction to
		// the gun. Its server fire path caps pitch only.
		const float yaw	  = ( GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetOrigin( ) ).ToYaw( );
		const float delta = idMath::AngleDelta( player.viewAngles.yaw, yaw );
		if ( idMath::Fabs( delta ) > 70 ) {
			idAngles view = player.viewAngles;
			view.yaw	  = yaw + idMath::ClampFloat( -70, 70, delta );
			player.SetViewAngles( view );
		}
	}
	aim = Aim( player.viewAngles );
	if ( gameLocal.isClient || !( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) || player.predicted.lifted ||
		 player.predicted.handUntil > gameLocal.time || player.predicted.gripUntil || player.predicted.lightningUntil ||
		 nextShot > gameLocal.time ) {
		return;
	}
	nextShot = jkx::EmplacedNextShotMP( gameLocal.time, nextShot, gameLocal.GetMSec( ) );
	Fire( player, player.viewAngles );
}

bool jkxArenaEmplaced::CommandNPC( jkxNPC &actor, const idAngles &view, bool attack ) {
	if ( !gameLocal.isServer || npc.GetEntity( ) != &actor ) {
		return false;
	}
	UpdateUser( );
	if ( npc.GetEntity( ) != &actor ) {
		return false;
	}
	aim = Aim( view );
	if ( attack && nextShot <= gameLocal.time && !gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
		nextShot = jkx::EmplacedNextShotMP( gameLocal.time, nextShot, gameLocal.GetMSec( ) );
		Fire( actor, aim );
	}
	return true;
}

void jkxArenaEmplaced::Fire( idActor &actor, const idAngles &view ) {
	const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
	const char *def		= spawnArgs.GetString( academy ? "def_projectile_jk3" : "def_projectile" );
	idDict		args;
	args.SetInt( "instance", GetInstance( ) );
	args.SetInt( "teamnodmg", spawnArgs.GetInt( "teamnodmg" ) );
	idEntity *shot = gameLocal.SpawnEntityDef( def, &args );
	if ( !shot || !shot->IsType( idProjectile::Type ) ) {
		if ( shot ) {
			shot->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "Missing emplaced projectile '%s'", def );
		return;
	}
	idVec3 right;
	view.ToVectors( NULL, &right, NULL );
	idVec3 muzzle = GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 46 );
	const int flash	 = jkx::EmplacedFlashMP( rightBarrel );
	muzzle += right * jkx::EmplacedOffsetMP( rightBarrel );
	rightBarrel = !rightBarrel;
	// Outcast PM_Weapon always emits EV_FIRE_WEAPON here. Academy maps
	// alt to primary before weapon dispatch, so neither adds alt spread.
	const idVec3  dir  = aim.ToForward( );
	idProjectile *bolt = static_cast<idProjectile *>( shot );
	bolt->Create( this, muzzle, dir, NULL, &actor );
	bolt->Launch( muzzle, dir, vec3_origin, 0, 1.0f );
	if ( actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( actor ).BreakSpawnProtection( );
	}
	StartSound( "snd_fire", SND_CHANNEL_ANY, 0, true, NULL );
	if ( academy ) {
		StartRecoil( gameLocal.time );
		ServerSendEvent( EVENT_RECOIL, NULL, false, -1 );
	}
	MuzzleFlash( flash, muzzle, dir );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_EMPLACED shot gun=%d slot=%d life=%d time=%d side=%d yaw=%.2f pitch=%.2f\n",
						  entityNumber, actor.entityNumber, ownerLife, gameLocal.time, int( rightBarrel ), aim.yaw,
						  aim.pitch );
	}
}

void jkxArenaEmplaced::StartRecoil( int time ) {
	const int clip = animator.GetAnim( "fire" );
	if ( clip ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, time, 300 );
	}
}

bool jkxArenaEmplaced::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_RECOIL ) {
		return idAnimatedEntity::ClientReceiveEvent( event, time, msg );
	}
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( gameLocal.isClient && viewer && viewer->GetInstance( ) == GetInstance( ) && GetGameTitle( ) == jkx::GAME_JK3 &&
		 health > 0 ) {
		StartRecoil( time );
	}
	return true;
}

void jkxArenaEmplaced::MuzzleFlash( int index, idVec3 origin, idVec3 direction ) {
	// CG_EntityEvent samples the animated flash bolt. The projectile itself
	// retains FireEmplaced's static offset even as the barrel recoils.
	const char	 *name	  = spawnArgs.GetString( "def_emplaced" );
	const idDict *binding = *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
	if ( binding ) {
		AimBarrel( );
		const jointHandle_t joint = animator.GetJointHandle( binding->GetString( va( "muzzle%d_bone", index ) ) );
		idMat3				axis;
		idVec3				point;
		if ( joint != INVALID_JOINT && GetJointWorldTransform( joint, gameLocal.time, point, axis ) ) {
			origin	  = point + binding->GetVector( va( "muzzle%d_offset", index ) ) * axis;
			direction = -binding->GetMatrix( va( "muzzle%d_axis", index ) )[ 0 ] * axis;
		}
	}
	gameLocal.PlayEffect( spawnArgs, "fx_emplaced_flash", origin, direction.ToMat3( ), false, vec3_origin, true );
}

void jkxArenaEmplaced::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							   float damageScale, int location ) {
	if ( gameLocal.isClient || !fl.takedamage ||
		 ( GetGameTitle( ) == jkx::GAME_JK3 && jkx::ProtectedBrush( *this, attacker ) ) ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

void jkxArenaEmplaced::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isClient || warningUntil ) {
		return;
	}
	health		  = 0;
	fl.takedamage = false;
	warningUntil  = gameLocal.time + 3000;
	respawnTime	  = 0;
}

void jkxArenaEmplaced::UpdateDamage( ) {
	const int now = gameLocal.time;
	if ( health <= 0 ) {
		if ( !respawnTime ) {
			respawnTime = jkx::EmplacedRespawnMP( now, canRespawn, spawnArgs.GetInt( "count", "600" ) );
		} else if ( respawnTime < now ) {
			health		  = jkx::EmplacedHealthMP( true );
			fl.takedamage = true;
			warningUntil  = 0;
			smokeUntil	  = 0;
		}
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const idMat3 up		= idVec3( 0, 0, 1 ).ToMat3( );
	if ( jkx::EmplacedBlastDueMP( warningUntil, now ) ) {
		warningUntil = -1;
		smokeUntil	 = now + 2500 + gameLocal.random.RandomInt( 1001 );
		gameLocal.PlayEffect( spawnArgs, "fx_emplaced_explode", origin + idVec3( 0, 0, 16 ), up, false, vec3_origin,
							  true );
		gameLocal.ExplosionDamage( *this, this, this, spawnArgs.GetString( "def_splash" ), origin );
	}
	if ( smokeUntil > now && nextSmoke < now ) {
		gameLocal.PlayEffect( spawnArgs, "fx_emplaced_smoke", origin + idVec3( 0, 0, 60 ), up, false, vec3_origin,
							  true );
		nextSmoke = now + 250 + gameLocal.random.RandomInt( 151 );
	}
}

void jkxArenaEmplaced::AimBarrel( ) {
	if ( barrel != INVALID_JOINT ) {
		idAngles relative = aim;
		const jkxMultiplayerPlayer *player	 = occupant.GetEntity( );
		if ( GetGameTitle( ) == jkx::GAME_JK2 && player && OccupiedBy( *player ) ) {
			// FireEmplaced still uses the command yaw. Only the displayed
			// barrel and its flash bolt use this separate turn limit.
			const float yaw = ( GetPhysics( )->GetOrigin( ) - player->GetPhysics( )->GetOrigin( ) ).ToYaw( );
			relative.yaw	= yaw + jkx::EmplacedBarrelDeltaJK2MP( idMath::AngleDelta( aim.yaw, yaw ) );
		}
		relative.yaw -= baseAngles.yaw;
		GetAnimator( )->SetJointAxis( barrel, JOINTMOD_WORLD, relative.ToMat3( ) );
	}
}

void jkxArenaEmplaced::ClearWarningMP( ) {
	if ( warningModel >= 0 ) {
		gameRenderWorld->FreeEntityDef( warningModel );
		warningModel = -1;
	}
}

void jkxArenaEmplaced::FreeModelDef( ) {
	ClearWarningMP( );
	idAnimatedEntity::FreeModelDef( );
}

void jkxArenaEmplaced::PresentWarningMP( ) {
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( warningUntil <= gameLocal.time || modelDefHandle < 0 || !viewer || viewer->GetInstance( ) != GetInstance( ) ||
		 IsHidden( ) || fl.networkStale ) {
		ClearWarningMP( );
		return;
	}
	if ( !gameLocal.isNewFrame || ( !gameLocal.isLastPredictFrame && warningModel >= 0 ) ) {
		return;
	}
	// Both mp.shader files use a culled, additive solidwhite pass for
	// turretflashdie. Keep the underlying chair skin and its lighting intact.
	const char *material = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/items/solidWhite_cull" : "jk2/items/solidWhite_cull";
	renderEntity_t warning = renderEntity;
	warning.customShader   = declManager->FindMaterial( material, false );
	if ( !warning.customShader ) {
		ClearWarningMP( );
		return;
	}
	warning.noShadow = true;
	warning.shaderParms[ SHADERPARM_RED ] =
		jkx::EmplacedWarningRedMP( warningUntil, gameLocal.time, idMath::Sin( gameLocal.time * 0.04f ) ) / 255.0f;
	warning.shaderParms[ SHADERPARM_GREEN ] = 0;
	warning.shaderParms[ SHADERPARM_BLUE ]	= 0;
	warning.shaderParms[ SHADERPARM_ALPHA ] = 100.0f / 255.0f;
	if ( warningModel < 0 ) {
		warningModel = gameRenderWorld->AddEntityDef( &warning );
	} else {
		gameRenderWorld->UpdateEntityDef( warningModel, &warning );
	}
}

void jkxArenaEmplaced::UpdateAppearance( ) {
	AimBarrel( );
	const char *damaged		  = spawnArgs.GetString( "mtr_damaged" );
	renderEntity.customShader = warningUntil == -1 && *damaged ? declManager->FindMaterial( damaged ) : NULL;
	UpdateVisuals( );
	UpdateAnimation( );
	Present( );
	PresentWarningMP( );
}

void jkxArenaEmplaced::Think( ) {
	if ( gameLocal.isServer && nextThink <= gameLocal.time ) {
		nextThink = gameLocal.time + 50;
		UpdateDamage( );
		UpdateUser( );
	}
	UpdateAppearance( );
}

void jkxArenaEmplaced::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteLong( health );
	msg.WriteLong( warningUntil );
	msg.WriteLong( ownerSpawnId );
	msg.WriteLong( ownerLife );
	msg.WriteFloat( aim.pitch );
	msg.WriteFloat( aim.yaw );
}

bool jkxArenaEmplaced::ClientStale( ) {
	ClearWarningMP( );
	Release( );
	return idAnimatedEntity::ClientStale( );
}

void jkxArenaEmplaced::ResolveUser( ) {
	idEntityPtr<idEntity> ref;
	idEntity			 *candidate = ownerSpawnId && ref.SetSpawnId( ownerSpawnId ) ? ref.GetEntity( ) : NULL;
	if ( candidate && candidate->IsType( jkxNPC::Type ) && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Only the server runs NPC commands. The client already has the capped barrel angles.
		return;
	}
	if ( candidate && candidate->IsType( jkxMultiplayerPlayer::Type ) ) {
		jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( candidate );
		if ( !player->IsJediMasterMP( ) &&
			 jkx::MountedUserMP( health, ownerLife, player->predicted.life, player->health, player->spectating,
								 fl.networkStale || player->fl.networkStale,
								 player->GetInstance( ) == GetInstance( ) ) ) {
			const bool changed = occupant.GetEntity( ) != player || player->emplaced.GetEntity( ) != this;
			occupant		 = player;
			player->emplaced = this;
			if ( changed && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_EMPLACED bind gun=%d slot=%d life=%d time=%d weapon=%d\n", entityNumber,
								  player->entityNumber, ownerLife, gameLocal.time, player->GetCurrentWeapon( ) );
			}
			return;
		}
	}
	Release( );
}

void jkxArenaEmplaced::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	health			   = msg.ReadLong( );
	fl.takedamage	   = health > 0;
	warningUntil	   = msg.ReadLong( );
	const int incoming = msg.ReadLong( );
	const int life	   = msg.ReadLong( );
	aim.pitch		   = msg.ReadFloat( );
	aim.yaw			   = msg.ReadFloat( );
	if ( incoming != ownerSpawnId || life != ownerLife ) {
		Release( );
		ownerSpawnId = incoming;
		ownerLife	 = life;
	}
}

void jkxArenaEmplaced::ClientPredictionThink( ) {
	UpdateAppearance( );
}
