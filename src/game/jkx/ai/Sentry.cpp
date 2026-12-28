#include "../../Game_local.h"
#include "../../Projectile.h"
#include "Sentry.h"
#include "FlyingDroid.inl"
#include "Motor.inl"
#include "../weapon/SaberBlade.h"
#include "../../mp/match/MatchDeadline.h"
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
		 ( gameLocal.isMultiplayer ? GetGameTitle( ) != jkx::GAME_JK3
								   : jkx::CampaignTitle( GetGameTitle( ), false ) == jkx::TITLE_UNSET ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	skill = jkx::FlyingSkill( );
	if ( !gameLocal.isMultiplayer ) {
		health = jkx::ProbeHealth( spawnArgs.GetInt( "health", "150" ), spawnArgs.GetInt( "map_health" ), skill );
	}
	SetMoveType( MOVETYPE_FLY );
	ResolveMuzzles( );
	SetPhase( SHIELDED, 0 );
	PlayClip( "sleep", true );
	if ( !gameLocal.isMultiplayer ) {
		SetHover( false );
	}
}

void jkxSentry::SetHover( bool engaged ) {
	const int hover = engaged ? 2 : 1;
	if ( spawnArgs.GetInt( "sentry_hover" ) != hover ) {
		const char *sound = engaged ? "snd_hover_combat" : "snd_hover_idle";
		if ( gameLocal.isMultiplayer ) {
			StartSound( sound, SND_CHANNEL_BODY, 0, true, NULL );
		} else {
			jkx::UpdateHoverSP( *this, hover, sound );
		}
		spawnArgs.SetInt( "sentry_hover", hover );
	}
}

void jkxSentry::ThinkMatchPaused( int deltaMsec ) {
	jkxNPC::ThinkMatchPaused( deltaMsec );
	mpMatchShiftOptionalDeadline( nextAction, deltaMsec );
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
	if ( !clip ) {
		return;
	}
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

bool jkxSentry::Fire( ) {
	const int muzzle = burstCount % 3;
	idVec3	  position;
	idMat3	  axis;
	if ( muzzleJoints[ muzzle ] == INVALID_JOINT ||
		 !GetJointWorldTransform( muzzleJoints[ muzzle ], gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffsets[ muzzle ] * axis;
	// Sentry_Fire uses the current facing, including aim error during a turn.
	const idVec3  direction = viewAxis[ 0 ];
	const idStr	  key		= va( "def_sentry_bolt_%d", skill );
	const idDict *definition =
		gameLocal.FindEntityDefDict( spawnArgs.GetString( key, va( "sentry_bolt_%d", skill ) ), false );
	idEntity *entity = NULL;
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
	if ( *spawnArgs.GetString( "fx_probe_muzzle" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_probe_muzzle", position, direction.ToMat3( ), false, vec3_origin,
							  gameLocal.isMultiplayer );
	}
	spawnArgs.SetInt( "sentry_shots", ++totalShots );
	return true;
}

void jkxSentry::Event_UseSentry( idEntity *activator ) {
	if ( health <= 0 || gameLocal.isClient ) {
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		Event_UseNPC( activator );
	} else if ( !*spawnArgs.GetString( "source_targetname" ) ) {
		Event_UseNPC( activator );
		return;
	}
	ActivateBehaviorSlot( "actor_use_function" );
	// sentry_use enters ACTIVE directly, preserving the burst and any outstanding attack delay.
	PlayClip( "powerup", false );
	if ( phase != EXPOSED ) {
		phase = SHIELDED;
		spawnArgs.SetInt( "sentry_phase", phase );
	}
	spawnArgs.SetBool( "sentry_active", true );
	spawnArgs.SetBool( "sentry_shielded", false );
}

void jkxSentry::Hunt( idActor &target, bool visible ) {
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	idVec3 forward	= jkx::OutcastActorOrigin( target ) - jkx::OutcastActorOrigin( *this );
	if ( jkx::AirborneStrafe( visible, gameLocal.time, spawnArgs.GetInt( "sentry_strafe_at" ) ) ) {
		jkx::StrafeDroid( *this, viewAxis[ 1 ], velocity, "sentry_strafe_at" );
	} else if ( jkx::SentryAdvance( visible, forward.ToVec2( ).LengthSqr( ) ) ) {
		if ( !visible && !gameLocal.isMultiplayer && AcademyBehavior( ) ) {
			MoveToEntity( &target, 12 );
			return;
		}
		if ( visible || jkx::FlyingRoute( *this, target, forward ) ) {
			forward.Normalize( );
			velocity += forward * ( 10.0f + 5.0f * skill );
		}
	}
	physicsObj.SetLinearVelocity( velocity );
}

void jkxSentry::AdjustFlySpeed( idVec3 &velocity ) {
	if ( gameLocal.isMultiplayer || health <= 0 || aifl.scripted || !jkx::DroidFlightOrderSP( spawnArgs ) ||
		 ForcedMarch( ) || move.moveCommand == MOVE_SLIDE_TO_POSITION ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	if ( move.fl.moving && move.goalEntity ) {
		idAI::AdjustFlySpeed( velocity );
		velocity.z =
			jkx::FlightStepHeight( physicsObj.GetLinearVelocity( ).z, move.seekPos.z - physicsObj.GetOrigin( ).z );
	} else {
		// The decision tick already applied friction and hover. Keep that command until the next one.
		velocity = physicsObj.GetLinearVelocity( );
	}
}

void jkxSentry::ThinkNPC( ) {
	idAI::Think( );
	const int hover = spawnArgs.GetInt( "sentry_hover" );
	jkx::UpdateHoverSP( *this, hover, hover == 2 ? "snd_hover_combat" : "snd_hover_idle" );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || !jkx::DroidFlightOrderSP( spawnArgs ) || IsFrozenSolid( ) ||
		 gameLocal.time < spawnArgs.GetInt( "sentry_think_at" ) ) {
		return;
	}
	spawnArgs.SetInt( "sentry_think_at", gameLocal.time + 100 );
	Decide( );
}

void jkxSentry::BehaviorJK3MP( ) {
	Decide( );
}

void jkxSentry::Decide( ) {
	const bool arena = gameLocal.isMultiplayer;
	const int  now	 = gameLocal.time;
	skill			 = jkx::FlyingSkill( );
	idEntity *target = GetEnemy( );
	if ( target &&
		 ( target->health <= 0 || target->fl.notarget || !( arena ? CheckEnemyJK3MP( false ) : CheckEnemySP( ) ) ) ) {
		ClearEnemy( target->health <= 0 );
	}
	target = GetEnemy( );
	jkx::HoverDroid( *this, move.goalEntity.GetEntity( ), target, true );
	SetHover( target != NULL );
	if ( !target ) {
		if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) || combat.fl.ignoreEnemies ) {
			PlayClip( "sleep", true );
			spawnArgs.SetBool( "sentry_shielded", true );
			if ( arena ) {
				IdleJK3MP( );
			}
			return;
		}
		if ( arena ? InfantryPatrolJK3MP( ) : CheckPlayerTeamStealth( ) ) {
			return;
		}
		if ( arena ) {
			UpdateGoalJK3MP( );
		}
	}
	if ( !combat.fl.noChatter && jkx::TimerDone( spawnArgs, "sentry_chatter_at", now ) &&
		 ( !target || jkx::TimerDone( spawnArgs, "angerNoise", now ) ) ) {
		StartSound( va( "snd_talk%d", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ), SND_CHANNEL_ANY, 0, arena,
					NULL );
		spawnArgs.SetInt( "sentry_chatter_at",
						  now + ( target ? DecisionDelay( 4000, 10000 ) : DecisionDelay( 2000, 4000 ) ) );
	}
	if ( !target || !target->IsType( idActor::Type ) ) {
		return;
	}
	idActor	  &actor   = *static_cast<idActor *>( target );
	const bool visible = arena ? CanSee( target, false ) : TargetVisibleSP( actor, false );
	TurnToward( target->GetPhysics( )->GetOrigin( ) );
	const bool chase = arena ? spawnArgs.GetBool( "chaseEnemies", "1" ) : !spawnArgs.GetBool( "no_enemy_chase" );
	if ( jkx::SentryReady( visible, now, nextAction ) ) {
		if ( jkx::SentryBurstOver( burstCount ) ) {
			// Start the exposed window after the final shot debounce, only with a clear target.
			if ( phase != EXPOSED ) {
				SetPhase( EXPOSED, DecisionDelay( 500, 2000 ) );
			} else {
				burstCount = 0;
				PlayClip( "shield", false );
				StartSound( "snd_shield_close", SND_CHANNEL_ANY, 0, arena, NULL );
				SetPhase( SHIELDED, DecisionDelay( 2000, 3500 ) );
			}
		} else if ( phase == SHIELDED ) {
			spawnArgs.SetBool( "sentry_shielded", false );
			if ( spawnArgs.GetBool( "sentry_active" ) ) {
				PlayClip( "powerup", false );
				StartSound( "snd_shield_open", SND_CHANNEL_ANY, 0, arena, NULL );
				SetPhase( POWERUP, 250 );
			} else {
				// The first Sentry_Fire on an uninitialized unit only enters ACTIVE.
				spawnArgs.SetBool( "sentry_active", true );
			}
		} else {
			if ( phase == POWERUP ) {
				PlayClip( "attack", false );
				SetPhase( BURST, 0 );
			}
			if ( Fire( ) ) {
				++burstCount;
				nextAction = now + jkx::SentryDebounce( skill );
			}
		}
	}
	if ( chase ) {
		Hunt( actor, visible );
	}
}

void jkxSentry::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						float damageScale, int location ) {
	const int previousHealth = health;
	jkxNPC::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( health <= 0 || health >= previousHealth ) {
		return;
	}
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( ( !damage || !damage->GetBool( "demp" ) ) && idStr::Icmp( damageDefName, "demp2_damage" ) &&
		 idStr::Icmp( damageDefName, "demp2_pulse_damage" ) ) {
		return;
	}
	burstCount = 0;
	spawnArgs.SetBool( "sentry_active", true );
	SetPhase( SHIELDED, DecisionDelay( 9000, 12000 ) );
	PlayClip( "shield", false );
	StartSound( "snd_pain", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
}

void jkxSentry::OnDeath( ) {
	idAI::OnDeath( );
	spawnArgs.Delete( "hoverPlaying" );
	StopSound( SND_CHANNEL_BODY, gameLocal.isMultiplayer );
	spawnArgs.SetBool( "sentry_shielded", false );
	if ( !gameLocal.isMultiplayer ) {
		DeathEffect( );
	}
}

void jkxSentry::DeathJK3MP( ) {
	DeathEffect( );
}

void jkxSentry::DeathEffect( ) {
	StartSound( "snd_death", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	gameLocal.PlayEffect( spawnArgs, "fx_sentry_death", origin, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin,
						  gameLocal.isMultiplayer );
}
