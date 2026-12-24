#include "../../Game_local.h"
#include "../../Projectile.h"
#include "Sentry.h"
#include "ProbeFlight.h"
#include "ImperialProbe.h"

// Copyright (C) 2026 DarkMatter Productions


CLASS_DECLARATION( jkxNPC, jkxSentry )
EVENT( EV_Activate, jkxSentry::Event_UseSentry )
END_CLASS

void jkxSentry::ResolveMuzzles( ) {
	for ( int i = 0; i < 3; ++i ) {
		muzzleJoints[ i ] =
			GetAnimator( )->GetJointHandle( spawnArgs.GetString( va( "sentry_muzzle_joint_%d", i + 1 ) ) );
		spawnArgs.GetVector( va( "sentry_muzzle_offset_%d", i + 1 ), "0 0 0", muzzleOffsets[ i ] );
	}
}

void jkxSentry::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// Raven NPC_Begin applies the integer quarter-health increment to NPC.cfg health.
	skill				 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "150" );
	health				 = jkx::ProbeHealth( baseHealth, spawnArgs.GetInt( "map_health" ), skill );
	SetMoveType( MOVETYPE_FLY );
	ResolveMuzzles( );
	SetPhase( SHIELDED, 0 );
	PlayClip( "sleep", true );
	StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
}

void jkxSentry::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( phase );
	savefile->WriteInt( nextAction );
	savefile->WriteInt( burstCount );
	savefile->WriteInt( totalShots );
	savefile->WriteInt( skill );
}

void jkxSentry::Restore( idRestoreGame *savefile ) {
	int savedPhase;
	savefile->ReadInt( savedPhase );
	phase = static_cast<phase_t>( savedPhase );
	savefile->ReadInt( nextAction );
	savefile->ReadInt( burstCount );
	savefile->ReadInt( totalShots );
	savefile->ReadInt( skill );
	ResolveMuzzles( );
}

void jkxSentry::PlayClip( const char *name, bool loop ) {
	idAnimator *animator = GetAnimator( );
	const int	clip	 = animator->GetAnim( name );
	if ( loop ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	} else {
		animator->PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
}

void jkxSentry::SetPhase( phase_t next, int duration ) {
	phase	   = next;
	nextAction = gameLocal.time + duration;
	spawnArgs.SetInt( "sentry_phase", phase );
	spawnArgs.SetBool( "sentry_shielded", phase == SHIELDED );
}

bool jkxSentry::Fire( idActor &target ) {
	const int muzzle = burstCount % 3;
	idVec3	  position;
	idMat3	  axis;
	if ( muzzleJoints[ muzzle ] == INVALID_JOINT ||
		 !GetJointWorldTransform( muzzleJoints[ muzzle ], gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffsets[ muzzle ] * axis;
	idVec3 direction = target.GetEyePosition( ) - position;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, position, target.GetEyePosition( ),
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
		return false;
	}
	const idDict *definition = gameLocal.FindEntityDefDict( va( "sentry_bolt_%d", skill ), false );
	idEntity	 *entity	 = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( this, position, direction );
	bolt->Launch( position, direction, vec3_origin );
	spawnArgs.SetInt( "sentry_shots", ++totalShots );
	return true;
}

void jkxSentry::Event_UseSentry( idEntity *activator ) {
	Event_UseNPC( activator );
	if ( health <= 0 || gameLocal.isMultiplayer ) {
		return;
	}
	ActivateBehaviorSlot( "actor_use_function" );
	// sentry_use enters ACTIVE directly. The dormant WAKEUP branch is not a second delay.
	PlayClip( "powerup", false );
	burstCount = 0;
	SetPhase( POWERUP, 0 );
}

void jkxSentry::Hunt( idActor &target, bool visible ) {
	idVec3 velocity		= physicsObj.GetLinearVelocity( );
	velocity.x			= jkx::ProbeDecay( velocity.x );
	velocity.y			= jkx::ProbeDecay( velocity.y );
	const idVec3 origin = physicsObj.GetOrigin( );
	velocity.z = jkx::ProbeCombatHeight( velocity.z, target.GetPhysics( )->GetAbsBounds( )[ 1 ].z - origin.z, 24 );
	if ( !spawnArgs.GetBool( "no_enemy_chase" ) ) {
		idVec3 forward = target.GetPhysics( )->GetOrigin( ) - origin;
		if ( visible && gameLocal.time > spawnArgs.GetInt( "sentry_strafe_at" ) ) {
			jkx::StrafeDroidSP( *this, viewAxis[ 1 ], velocity, "sentry_strafe_at" );
		} else if ( !visible && AcademyBehavior( ) ) {
			MoveToEntity( &target, 12 );
			return;
		} else if ( !visible || int( forward.ToVec2( ).LengthSqr( ) ) > 256 * 256 ) {
			if ( visible || FlightRouteJK2( target, forward ) ) {
				forward.Normalize( );
				velocity += forward * ( 10.0f + 5.0f * skill );
			}
		}
	}
	physicsObj.SetLinearVelocity( velocity );
}

void jkxSentry::ThinkNPC( ) {
	idAI::Think( );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || !jkx::DroidFlightOrderSP( spawnArgs ) ) {
		return;
	}
	idEntity  *target  = GetEnemy( );
	if ( target && ( target->health <= 0 || target->fl.notarget ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	const bool visible = target && target->IsType( idActor::Type ) && IsEnemyVisible( );
	if ( gameLocal.time >= spawnArgs.GetInt( "sentry_think_at" ) ) {
		spawnArgs.SetInt( "sentry_think_at", gameLocal.time + 100 );
		if ( target && target->IsType( idActor::Type ) ) {
			TurnToward( target->GetPhysics( )->GetOrigin( ) );
			Hunt( *static_cast<idActor *>( target ), visible );
		} else if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) || combat.fl.ignoreEnemies ) {
			if ( phase != SHIELDED ) {
				PlayClip( "sleep", true );
				SetPhase( SHIELDED, 0 );
			}
			return;
		} else if ( CheckPlayerTeamStealth( ) ) {
			return;
		}
		if ( !combat.fl.noChatter && gameLocal.time >= spawnArgs.GetInt( "sentry_chatter_at" ) ) {
			StartSound( va( "snd_talk%d", 1 + gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_ANY, 0, false, NULL );
			spawnArgs.SetInt( "sentry_chatter_at",
							  gameLocal.time + ( target ? 4000 + gameLocal.random.RandomInt( 6001 )
														: 2000 + gameLocal.random.RandomInt( 2001 ) ) );
		}
	}
	if ( gameLocal.time < nextAction ) {
		return;
	}
	switch ( phase ) {
		case SHIELDED:
			if ( visible ) {
				burstCount = 0;
				PlayClip( "powerup", false );
				StartSound( "snd_shield_open", SND_CHANNEL_ANY, 0, false, NULL );
				StartSound( "snd_hover_combat", SND_CHANNEL_BODY, 0, false, NULL );
				SetPhase( POWERUP, 250 );
			}
			break;
		case POWERUP:
			PlayClip( "attack", true );
			SetPhase( BURST, 0 );
			break;
		case BURST:
			if ( !visible ) {
				SetPhase( EXPOSED, 500 + gameLocal.random.RandomInt( 1501 ) );
			} else {
				const int interval = 250 - skill * 100;
				if ( Fire( *static_cast<idActor *>( target ) ) && ++burstCount == 7 ) {
					SetPhase( EXPOSED, 500 + gameLocal.random.RandomInt( 1501 ) );
				} else {
					nextAction = gameLocal.time + interval;
				}
			}
			break;
		case EXPOSED:
			PlayClip( "shield", false );
			StartSound( "snd_shield_close", SND_CHANNEL_ANY, 0, false, NULL );
			StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
			SetPhase( SHIELDED, 2000 + gameLocal.random.RandomInt( 1501 ) );
			break;
	}
}

void jkxSentry::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						float damageScale, int location ) {
	const int previousHealth = health;
	idAI::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( health <= 0 || health >= previousHealth ) {
		return;
	}
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( damage == NULL || !damage->GetBool( "demp" ) ) {
		return;
	}
	burstCount = 0;
	SetPhase( SHIELDED, 9000 + gameLocal.random.RandomInt( 3001 ) );
	PlayClip( "shield", false );
	StartSound( "snd_pain", SND_CHANNEL_ANY, 0, false, NULL );
	StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
}

void jkxSentry::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	spawnArgs.SetBool( "sentry_shielded", false );
	const idVec3 center = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	gameLocal.PlayEffect( spawnArgs, "fx_sentry_death", center, idVec3( 0, 0, 1 ).ToMat3( ) );
	int soundLength = 0;
	StartSound( "snd_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	Hide( );
	PostEventMS( &EV_Remove, soundLength > 1000 ? soundLength : 1000 );
}
