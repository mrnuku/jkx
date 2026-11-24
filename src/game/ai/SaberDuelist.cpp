#include "../Game_local.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/ForcePresentation.h"
#include "../weapon/SaberOffense.h"
#include "../weapon/SaberSweep.h"
#include "../weapon/WeaponSaber.h"
#include "../weapon/WeaponFire.h"
#include "SaberDuelist.h"

// Source behavior reference: Raven Software's Outcast AI_Jedi.cpp and bg_pmove.cpp.
// Native SDK choreography for Outcast saber duelists.


// Powers and ranks are supplied by the retail actor definitions. The combat
// scheduler adapts Outcast's distance and availability checks to SDK AI.


CLASS_DECLARATION( idAI, jkxSaberDuelist )
END_CLASS

CLASS_STATES_DECLARATION( jkxSaberDuelist )
STATE( "Torso_SaberMove", jkxSaberDuelist::State_Torso_SaberMove )
END_CLASS_STATES

stateResult_t jkxSaberDuelist::State_Torso_SaberMove( const stateParms_t &parms ) {
	// The SDK evaluates this state before UpdatePhase selects the next clip.
	// Keep the channel through a chained cut, including its boundary frame.
	return phase == READY ? SRESULT_DONE : SRESULT_WAIT;
}

const jkxSaberDuelist::move_t jkxSaberDuelist::moves[] = {
	{ "BOTH_S%d_S1_T_", "BOTH_A%d_T__B_", "BOTH_R%d_B__S1", "BOTH_B%d_T____" },
	{ "BOTH_S%d_S1__L", "BOTH_A%d__L__R", "BOTH_R%d__R_S1", "BOTH_B%d__L___" },
	{ "BOTH_S%d_S1__R", "BOTH_A%d__R__L", "BOTH_R%d__L_S1", "BOTH_B%d__R___" },
	{ "BOTH_S%d_S1_TL", "BOTH_A%d_TL_BR", "BOTH_R%d_BR_S1", "BOTH_B%d_TL___" },
	{ "BOTH_S%d_S1_BR", "BOTH_A%d_BR_TL", "BOTH_R%d_TL_S1", "BOTH_B%d_BR___" },
	{ "BOTH_S%d_S1_BL", "BOTH_A%d_BL_TR", "BOTH_R%d_TR_S1", "BOTH_B%d_BL___" },
	{ "BOTH_S%d_S1_TR", "BOTH_A%d_TR_BL", "BOTH_R%d_BL_S1", "BOTH_B%d_TR___" } };

const jkxSaberDuelist::forceMove_t jkxSaberDuelist::forceMoves[ FORCE_POWER_COUNT ] = {
	{ "force_push_level", "snd_push", "BOTH_FORCEPUSH", 36.0f, 512.0f, 15 },
	{ "force_pull_level", "snd_pull", "BOTH_FORCEPULL", 75.0f, 448.0f, 15 },
	{ "force_speed_level", "snd_speed", NULL, 48.0f, 550.0f, 50 },
	{ "force_grip_level", "snd_grip", "BOTH_FORCEGRIP_HOLD", 52.0f, 512.0f, 20 },
	{ "force_lightning_level", "snd_lightning", "BOTH_FORCELIGHTNING_HOLD", 56.0f, 512.0f, 12 },
	{ "force_saber_throw_level", NULL, "BOTH_SABERTHROW1START", 68.0f, 512.0f, 20 } };

static void ApplyBladeContactDamage( idActor &owner, idEntity &target, const trace_t &trace, const idVec3 &direction,
									 float scale = 1.0f ) {
	const char *damage = owner.spawnArgs.GetString( "def_saber_damage" );
	if ( target.IsType( idPlayer::Type ) ) {
		static_cast<idPlayer &>( target ).DamageAtContact( &owner, &owner, direction, damage, scale, INVALID_JOINT,
														   &trace.c.point );
	} else {
		target.Damage( &owner, &owner, direction, damage, scale, INVALID_JOINT );
	}
}

void jkxSaberDuelist::Spawn( ) {
	move.fl.allowDirectional = true;
	idDict args;
	args.Set( "classname", "duelist_hilt" );
	args.Set( "spawnclass", "idAnimatedEntity" );
	args.Set( "model", "saber_hilt_model" );
	idEntity *entity = NULL;
	if ( gameLocal.SpawnEntityDef( args, &entity, false ) && entity != NULL ) {
		hilt = static_cast<idAnimatedEntity *>( entity );
		entity->BindToJoint( this, spawnArgs.GetString( "saber_hand" ), true );
		entity->GetPhysics( )->SetOrigin( spawnArgs.GetVector( "saber_hand_origin" ) );
		idMat3 handAxis;
		spawnArgs.GetMatrix( "saber_hand_axis", NULL, handAxis );
		entity->GetPhysics( )->SetAxis( handAxis );
		entity->GetPhysics( )->SetContents( 0 );
	}
}

jkxSaberDuelist::~jkxSaberDuelist( ) {
	ClearThrownSaber( );
	jkx::ClearForceArc( forceArcHandle );
	presentation.Clear( );
}

void jkxSaberDuelist::Event_PostSpawn( ) {
	// Outcast NPC_Begin uses explicit map health verbatim. Tavion and Luke
	// receive the NPC-table quarter-health increment for each skill level.
	const int mapHealth = spawnArgs.GetInt( "map_health" );
	if ( mapHealth > 0 ) {
		health = mapHealth;
	} else {
		const int baseHealth = spawnArgs.GetInt( "health" );
		const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		int		  increment;
		if ( !spawnArgs.GetInt( "health_per_skill", "0", increment ) ) {
			increment = baseHealth / 4;
		}
		health = baseHealth + increment * skill;
	}
}

void jkxSaberDuelist::Save( idSaveGame *out ) const {
	hilt.Save( out );
	rangedThreat.Save( out );
	out->WriteInt( phase );
	out->WriteInt( moveIndex );
	out->WriteInt( attackStyle );
	out->WriteInt( phaseStart );
	out->WriteInt( phaseEnd );
	out->WriteInt( nextAttack );
	out->WriteBool( counter );
	out->WriteBool( hit );
}

void jkxSaberDuelist::Restore( idRestoreGame *in ) {
	hilt.Restore( in );
	rangedThreat.Restore( in );
	int savedPhase;
	in->ReadInt( savedPhase );
	in->ReadInt( moveIndex );
	in->ReadInt( attackStyle );
	in->ReadInt( phaseStart );
	in->ReadInt( phaseEnd );
	in->ReadInt( nextAttack );
	in->ReadBool( counter );
	in->ReadBool( hit );
	if ( savedPhase < READY || savedPhase > ATTACK_BOUNCE || attackStyle < 1 || attackStyle > 5 || moveIndex < 0 ||
		 moveIndex >= int( sizeof( moves ) / sizeof( moves[ 0 ] ) ) ) {
		in->Error( "Invalid JKX duelist saber sequence" );
		return;
	}
	phase		  = static_cast<phase_t>( savedPhase );
	previousBlade = false;
}

void jkxSaberDuelist::OnDeath( ) {
	EndForceChannel( false );
	ClearThrownSaber( );
	presentation.Clear( );
	idAI::OnDeath( );
}

bool jkxSaberDuelist::StartPhase( phase_t requested, const char *clip, bool loop, bool mobile ) {
	if ( GetAnim( ANIMCHANNEL_TORSO, clip ) == 0 ) {
		gameLocal.Warning( "Missing saber animation %s on %s", clip, GetName( ) );
		return false;
	}
	if ( mobile ) {
		if ( aifl.scripted ) {
			return false;
		}
		if ( !aifl.action ) {
			PerformAction( "Torso_SaberMove", 0, false );
		}
		PlayAnim( ANIMCHANNEL_TORSO, clip, 2 );
		if ( GetEnemy( ) != NULL ) {
			TurnToward( GetEnemy( )->GetPhysics( )->GetOrigin( ) );
			if ( EnemyDistance( *GetEnemy( ) ) > 0.0f ) {
				MoveToEnemy( );
			}
		}
	} else {
		ScriptedAnim( clip, 0, loop, true );
		if ( !aifl.scripted ) {
			return false;
		}
	}
	phase		  = requested;
	phaseStart	  = gameLocal.time;
	if ( requested == TRANSITION ) {
		idAnimBlend *animation = animator.CurrentAnim( ANIMCHANNEL_TORSO );
		if ( attackStyle == 1 || attackStyle == 5 ) {
			animation->SetPlaybackRate( phaseStart, animation->GetPlaybackRate( ) * 1.5f );
		} else if ( attackStyle == 3 ) {
			animation->SetPlaybackRate( phaseStart, animation->GetPlaybackRate( ) * 0.75f );
		}
	}
	phaseEnd	  = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
	previousBlade = false;
	hit			  = false;
	if ( !mobile && ( phase == WINDUP || phase == STRIKE || phase == FORCE_CAST ) ) {
		FaceEnemy( );
	}
	if ( phase == STRIKE || phase == BUTTERFLY || phase == FLIP_ATTACK ) {
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_DUELIST %s %s origin %s end=%d time=%d\n", GetName( ), clip,
						  GetPhysics( )->GetOrigin( ).ToString( 2 ), phaseEnd, gameLocal.time );
	}
	return true;
}

bool jkxSaberDuelist::StartMove( phase_t requested, const char *pattern ) {
	const idStr clip = va( pattern, attackStyle );
	return StartPhase( requested, clip.c_str( ), false, true );
}

// Jedi_SetEnemyInfo predicts the opponent's position 300 ms ahead and measures
// from saber reach. This distance is for decisions only; damage still needs a hit.
float jkxSaberDuelist::EnemyDistance( const idEntity &target ) const {
	const idPhysics *physics   = GetPhysics( );
	const idPhysics *other	   = target.GetPhysics( );
	const idVec3	 predicted = other->GetOrigin( ) + other->GetLinearVelocity( ) * 0.3f;
	return ( predicted - physics->GetOrigin( ) ).Length( ) - jkx::SABER_BLADE_LENGTH -
		   physics->GetBounds( )[ 1 ].x * 1.5f - 16.0f;
}

bool jkxSaberDuelist::CanStrike( const idEntity &target ) const {
	const idVec3 delta			 = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float	 strikeHalfAngle = 30.0f;
	return EnemyDistance( target ) < 64.0f &&
		   idMath::Fabs( idMath::AngleDelta( delta.ToYaw( ), viewAxis[ 0 ].ToYaw( ) ) ) <= strikeHalfAngle &&
		   CanSee( &target, false );
}

// Outcast's Jedi_Aggression bounds for friendly Jedi and ordinary dark Jedi.
void jkxSaberDuelist::AdjustAggression( int change ) {
	const bool friendly = team == TEAM_MARINE;
	const int  minimum	= spawnArgs.GetInt( "aggression_min", friendly ? "1" : "3" );
	const int  maximum	= spawnArgs.GetInt( "aggression_max", friendly ? "7" : "10" );
	spawnArgs.SetInt( "aggression",
					  idMath::ClampInt( minimum, maximum, spawnArgs.GetInt( "aggression", "3" ) + change ) );
}

void jkxSaberDuelist::RateEnemy( const idEntity *target ) {
	const int identity = target != NULL ? gameLocal.GetSpawnId( target ) : 0;
	if ( spawnArgs.GetInt( "rated_enemy" ) == identity ) {
		return;
	}
	spawnArgs.SetInt( "rated_enemy", identity );
	if ( target == NULL ) {
		return;
	}
	jk2::weapon_t weapon = jk2::weapon_t::WP_NONE;
	if ( target->IsType( idPlayer::Type ) ) {
		const int slot = static_cast<const idPlayer *>( target )->GetCurrentWeapon( );
		weapon		   = jkxWeaponFire::FromDefinition( target->spawnArgs.GetString( va( "def_weapon%d", slot ) ) );
	} else if ( target->spawnArgs.GetBool( "saber_equipped" ) ) {
		weapon = jk2::weapon_t::WP_SABER;
	} else if ( !target->spawnArgs.GetBool( "weapon_none" ) && target->spawnArgs.FindKey( "def_attack_e11" ) != NULL ) {
		weapon = jk2::weapon_t::WP_BLASTER;
	}
	const float fraction	 = float( health ) / 200.0f;
	float		healthRating = fraction * 8.0f;
	int			weaponRating = 6;
	if ( weapon == jk2::weapon_t::WP_SABER ) {
		healthRating = fraction * 6.0f;
		weaponRating = 7;
	} else if ( weapon == jk2::weapon_t::WP_BLASTER ) {
		const bool nearEnemy =
			( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( ) < Square( 256.0f );
		weaponRating = nearEnemy ? 8 : 2;
		if ( !nearEnemy ) {
			healthRating = 8.0f - healthRating;
		}
	}
	const int current = spawnArgs.GetInt( "aggression", "3" );
	AdjustAggression( int( idMath::Ceil( ( healthRating + weaponRating + current ) / 3.0f ) ) - current );
}

// Outcast's Jedi_CombatDistance backs off inside saber reach. Jedi_Strafe
// alternates timed lateral movement with intervals of ordinary combat.
bool jkxSaberDuelist::MoveToEnemy( ) {
	if ( GetEnemy( ) != NULL && !aifl.scripted && !spawnArgs.GetBool( "no_enemy_chase" ) &&
		 gameLocal.time < spawnArgs.GetInt( "duel_step_until" ) && move.moveCommand == MOVE_TO_POSITION &&
		 !move.fl.done && spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) ) {
		return true;
	}
	if ( !aifl.scripted && GetEnemy( ) != NULL &&
		 spawnArgs.GetInt( "duel_hold_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) &&
		 gameLocal.time < spawnArgs.GetInt( "duel_hold_until" ) ) {
		TurnToward( GetEnemy( )->GetPhysics( )->GetOrigin( ) );
		return true;
	}
	return idAI::MoveToEnemy( );
}

bool jkxSaberDuelist::TryFootwork( idEntity &target ) {
	const int now = gameLocal.time;
	if ( !GetPhysics( )->HasGroundContacts( ) ) {
		return false;
	}
	const float distance = EnemyDistance( target );
	if ( !CanSee( &target, false ) ||
		 idMath::Fabs( target.GetPhysics( )->GetOrigin( ).z - GetPhysics( )->GetOrigin( ).z ) >= 32.0f ) {
		return false;
	}
	if ( now >= spawnArgs.GetInt( "roamTime" ) ) {
		spawnArgs.SetInt( "roamTime", now + 2000 + gameLocal.random.RandomInt( 3001 ) );
		AdjustAggression(
			target.spawnArgs.GetBool( "saber_equipped" ) && !target.spawnArgs.GetBool( "saber_active" ) ? 2 : 1 );
	}
	// Jedi_CombatDistance requests a direction; Jedi_DebounceDirectionChanges
	// can keep the previous direction or pause before a reversal.
	const int aggression = spawnArgs.GetInt( "aggression", "3" );
	int		  direction	 = 0;
	if ( distance <= -16.0f || ( distance <= 50.0f && aggression < 4 ) ) {
		direction = -1;
	} else if ( distance > 256.0f ||
				( distance > 0.0f && aggression > 5 && target.GetPhysics( )->HasGroundContacts( ) ) ) {
		direction = 1;
	}
	const char *timer	 = direction == 1 ? "moveforward" : "moveback";
	const char *opposite = direction == 1 ? "moveback" : "moveforward";
	if ( direction != 0 ) {
		if ( now < spawnArgs.GetInt( opposite ) || now < spawnArgs.GetInt( "movenone" ) ) {
			spawnArgs.SetInt( opposite, 0 );
			if ( now >= spawnArgs.GetInt( "movenone" ) ) {
				spawnArgs.SetInt( "movenone", now + 1000 + gameLocal.random.RandomInt( 1001 ) );
			}
			direction = 0;
		} else if ( now >= spawnArgs.GetInt( timer ) ) {
			const int interval =
				direction > 0 ? 500 + gameLocal.random.RandomInt( 1501 ) : 250 + gameLocal.random.RandomInt( 751 );
			spawnArgs.SetInt( timer, now + interval );
		}
	} else if ( now < spawnArgs.GetInt( "moveforward" ) ) {
		direction = 1;
	} else if ( now < spawnArgs.GetInt( "moveback" ) ) {
		direction = -1;
	}
	spawnArgs.SetInt( "duel_hold_enemy", gameLocal.GetSpawnId( &target ) );
	spawnArgs.SetInt( "duel_hold_until", direction > 0 ? 0 : now + gameLocal.msec + 1 );
	if ( direction <= 0 && move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( now < spawnArgs.GetInt( "duel_step_until" ) && move.moveCommand == MOVE_TO_POSITION && !move.fl.done ) {
		if ( direction < 0 || !spawnArgs.GetBool( "duel_step_retreat" ) ) {
			return true;
		}
		StopMove( MOVE_STATUS_DONE );
	}
	if ( now < spawnArgs.GetInt( "duel_step_retry" ) ) {
		return false;
	}
	const bool retreat = direction < 0;
	if ( !retreat && now < spawnArgs.GetInt( "noStrafe" ) ) {
		return false;
	}
	if ( !retreat ) {
		spawnArgs.SetInt( "noStrafe", now + 1000 + gameLocal.random.RandomInt( 2001 ) );
		if ( gameLocal.random.RandomInt( 5 ) != 0 ) {
			return false;
		}
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 back	= origin - target.GetPhysics( )->GetOrigin( );
	back.z				= 0.0f;
	if ( back.Normalize( ) == 0.0f ) {
		return false;
	}
	idVec3 side( -back.y, back.x, 0.0f );
	if ( gameLocal.random.RandomInt( 2 ) ) {
		side = -side;
	}
	const int	  duration = retreat ? Max( gameLocal.msec, spawnArgs.GetInt( "moveback" ) - now )
									 : 1000 + gameLocal.random.RandomInt( 2001 );
	const idAnim *run	   = animator.GetAnim( GetAnim( ANIMCHANNEL_LEGS, "run" ) );
	const float	  speed =
		run != NULL && run->Length( ) > 0 ? run->TotalMovementDelta( ).Length( ) * 1000.0f / run->Length( ) : 0.0f;
	const float	 stride		  = retreat ? Max( 32.0f, speed * MS2SEC( duration ) ) : 60.0f;
	const idVec3 directions[] = { back, side, -side };
	spawnArgs.SetInt( "duel_step_retry", now + 400 );
	for ( int index = retreat ? 0 : 1; index < 3; ++index ) {
		const idVec3 goal = origin + directions[ index ] * stride;
		trace_t		 floor;
		gameLocal.TracePoint( this, floor, goal + idVec3( 0, 0, 16 ), goal - idVec3( 0, 0, 32 ), MASK_SOLID, this );
		if ( floor.fraction >= 1.0f || floor.c.normal.z < 0.7f || !MoveTo( floor.endpos, 8.0f ) ) {
			continue;
		}
		spawnArgs.SetInt( "duel_step_until", now + duration );
		spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &target ) );
		spawnArgs.SetBool( "duel_step_retreat", index == 0 );
		if ( index != 0 ) {
			spawnArgs.SetInt( "noStrafe", now + duration + gameLocal.random.RandomInt( 4001 ) );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "%d %s: saber %s from %s to %s\n", now, GetName( ), index == 0 ? "retreat" : "strafe",
							  origin.ToString( 1 ), floor.endpos.ToString( 1 ) );
		}
		return true;
	}
	return false;
}

// Ordinary PM_NPCSaberAttackFromQuad branches. A transition names the quadrant
// from which its following cut starts. An overhead cut ends at the bottom.
bool jkxSaberDuelist::ContinueCut( jkx::saberQuadrant_t from, bool parry ) {
	using namespace jkx;
	struct choice_t {
		int	 cut;
		bool transition;
	};

	static const choice_t choices[ 7 ][ 3 ] = {
		{ { 4, false }, { 6, true }, { 2, false } }, { { 2, false }, { 0, true }, { 1, false } },
		{ { 2, false }, { 6, false }, { 4, true } }, { { 0, false }, { 6, false }, { 0, false } },
		{ { 1, false }, { 3, false }, { 5, true } }, { { 1, false }, { 0, true }, { 2, false } },
		{ { 5, false }, { 3, true }, { 1, false } } };
	static const saberQuadrant_t starts[] = { SABER_T, SABER_L, SABER_R, SABER_TL, SABER_BR, SABER_BL, SABER_TR };
	if ( from < SABER_BR || from >= SABER_B ) {
		return false;
	}
	const int			  roll	 = gameLocal.random.RandomInt( from == SABER_T ? 2 : 3 );
	const choice_t		 &choice = choices[ from ][ roll ];
	const saberQuadrant_t next	 = starts[ choice.cut ];
	const int			  count	 = spawnArgs.GetInt( "saber_chain_count" );
	if ( !parry ) {
		if ( attackStyle == 2 && count > 2 + gameLocal.random.RandomInt( 4 ) ) {
			return false;
		}
		if ( attackStyle == 3 ) {
			const int angle = idMath::Abs( int( from ) - int( next ) );
			if ( angle < 3 || angle > 5 || count > ( angle == 4 ? 1 : 2 ) ) {
				return false;
			}
		}
	}
	const bool transition = choice.transition || ( !parry && from != next );
	const bool started =
		transition
			? StartPhase( TRANSITION,
						  va( "BOTH_T%d_%s_%s", attackStyle, SaberQuadrantName( from ), SaberQuadrantName( next ) ),
						  false, true )
			: StartMove( STRIKE, moves[ choice.cut ].attack );
	if ( started ) {
		moveIndex = choice.cut;
		spawnArgs.SetInt( "saber_chain_count", count + 1 );
	}
	return started;
}

void jkxSaberDuelist::TryAttack( ) {
	idEntity *target = GetEnemy( );
	if ( phase != READY || aifl.scripted || aifl.action ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) ) {
		return;
	}
	if ( gameLocal.time >= nextAttack && target != NULL && CanStrike( *target ) &&
		 !spawnArgs.GetBool( "no_ranged_fire" ) ) {
		moveIndex		   = gameLocal.random.RandomInt( int( sizeof( moves ) / sizeof( moves[ 0 ] ) ) );
		const int fixedStyle = spawnArgs.GetInt( "saber_style", "5" );
		// Luke can cycle the three normal Outcast styles. Tavion has a fixed style.
		attackStyle = fixedStyle == 0 ? 1 + gameLocal.random.RandomInt( 3 ) : idMath::ClampInt( 1, 5, fixedStyle );
		const bool riposte = counter;
		counter			   = false;
		if ( !riposte && ( attackStyle == 2 || attackStyle == 5 ) && GetPhysics( )->HasGroundContacts( ) &&
			 !spawnArgs.GetBool( "no_acrobatics" ) && spawnArgs.GetInt( "force_jump_level", "3" ) > 1 &&
			 target->GetPhysics( )->GetBounds( )[ 1 ].z > 12.0f &&
			 ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( ) < 10000.0f &&
			 gameLocal.random.RandomInt( 3 ) == 0 && gameLocal.random.RandomInt( 3 ) == 0 ) {
			idVec3		velocity;
			const char *clip = jkx::FlipOverAttack(
				*this, *target, idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToForward( ), velocity );
			if ( StartPhase( FLIP_ATTACK, clip ) ) {
				GetPhysics( )->SetLinearVelocity( velocity );
				jkx::PlayForceCue( *this, "snd_jump" );
				return;
			}
		}
		spawnArgs.SetInt( "saber_chain_count", 0 );
		if ( riposte &&
			 ContinueCut( static_cast<jkx::saberQuadrant_t>( spawnArgs.GetInt( "parry_end_quad" ) ), true ) ) {
			return;
		}
		spawnArgs.SetInt( "saber_chain_count", 1 );
		StartMove( WINDUP, moves[ moveIndex ].start );
	}
}

bool jkxSaberDuelist::HasQuickReactions( ) const {
	// WP_InitForcePowers gives both currently supported duelists rank three.
	const int defense = spawnArgs.GetInt( "saber_defense", "3" );
	const int skill	  = g_skill.GetInteger( );
	return spawnArgs.GetInt( "saber_style" ) == 5 || ( defense > 1 && skill > 1 ) || ( defense > 2 && skill > 0 );
}

void jkxSaberDuelist::ReadIncomingSwing( ) {
	idEntity *attacker = GetEnemy( );
	idVec3	  base;
	idVec3	  tip;
	bool	  observed = false;
	if ( attacker != NULL && attacker->health > 0 && !attacker->IsHidden( ) && !aifl.scripted &&
		 spawnArgs.GetBool( "saber_active" ) ) {
		if ( attacker->IsType( idPlayer::Type ) ) {
			rvWeapon *weapon = static_cast<idPlayer *>( attacker )->weapon;
			observed		 = weapon != NULL && weapon->IsType( jkxWeaponSaber::Type ) &&
							   static_cast<jkxWeaponSaber *>( weapon )->ReadAttackingBlade( base, tip );
		} else if ( attacker->IsType( jkxSaberDuelist::Type ) ) {
			jkxSaberDuelist *opponent = static_cast<jkxSaberDuelist *>( attacker );
			trace_t			 blade;
			if ( ( opponent->phase == WINDUP || opponent->phase == STRIKE || opponent->phase == TRANSITION ||
				   opponent->phase == BUTTERFLY || opponent->phase == FLIP_ATTACK ) &&
				 opponent->ReadBlade( base, blade ) ) {
				tip		 = blade.endpos;
				observed = true;
			}
		}
	}
	if ( !observed ) {
		observedAttacker = NULL;
		return;
	}
	const bool	 continuous = observedAttacker.GetEntity( ) == attacker;
	const idVec3 baseDelta	= base - observedBase;
	const idVec3 tipDelta	= tip - observedTip;
	observedBase			= base;
	observedTip				= tip;
	observedAttacker		= attacker;
	// NPC_Think evaluates Jedi defense at its behavior tick. Track the blade
	// every physics frame so its motion stays valid between decisions.
	if ( gameLocal.time < spawnArgs.GetInt( "nextDefenseThink" ) ) {
		return;
	}
	const int interval = g_skill.GetInteger( ) >= 2 ? spawnArgs.GetInt( "hard_defense_think_msec", "100" ) : 100;
	spawnArgs.SetInt( "nextDefenseThink", gameLocal.time + interval );
	// A predicted threat is not a blade interception. Leave the committed
	// attack sequence to its animation timer and the contact path below.
	if ( !continuous || ( phase != READY && phase != GUARD && phase != RECOVER ) ||
		 baseDelta.LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ||
		 tipDelta.LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) ||
		 gameLocal.time < spawnArgs.GetInt( "parryReCalcTime" ) || !IsEnemyVisible( ) ) {
		return;
	}
	const idBounds &bounds = GetPhysics( )->GetAbsBounds( );
	idVec3			bottom = GetPhysics( )->GetOrigin( );
	bottom.z			   = bounds[ 0 ].z;
	idVec3 top			   = bottom;
	top.z				   = bounds[ 1 ].z;
	idVec3		point;
	idVec3		axis;
	const float fraction = jkx::SaberClosestPoints( base, tip, bottom, top, point, axis );
	idVec3		toward	 = axis - point;
	const float distance = toward.Normalize( );
	if ( distance > GetPhysics( )->GetBounds( )[ 1 ].x * 5.0f ) {
		return;
	}
	// Jedi_SaberBlock weights base motion by the contact's distance from the hilt.
	const idVec3 motion = baseDelta * fraction + tipDelta * ( 1.0f - fraction );
	if ( motion.LengthSqr( ) == 0.0f ) {
		return;
	}
	const idVec3   end = point + motion * 200.0f;
	trace_t		   tr;
	const idBounds bladeWidth( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) );
	gameLocal.TraceBounds( this, tr, point, end, bladeWidth, CONTENTS_BODY, attacker );
	idVec3 incoming;
	if ( tr.fraction < 1.0f && gameLocal.GetTraceEntity( tr ) == this ) {
		incoming = tr.endpos;
	} else {
		if ( motion * toward < 0.2f ) {
			return;
		}
		jkx::SaberClosestPoints( point, end, bottom, top, axis, incoming );
	}
	const idVec3 diff	   = incoming - GetEyePosition( );
	const float	 height	   = diff.z;
	const float	 side	   = diff * -viewAxis[ 1 ];
	const bool	 grounded  = GetPhysics( )->HasGroundContacts( );
	const bool	 canDodge  = grounded && !move.fl.crouching && ( phase == READY || phase == GUARD || phase == RECOVER );
	const bool	 dodge	   = canDodge && distance > 16.0f && gameLocal.random.RandomInt( 3 ) != 0;
	const char	*clip	   = "BOTH_P1_S1_T_";
	const char	*dodgeClip = NULL;
	if ( height >= -5.0f ) {
		if ( side > 12.0f || ( side > 3.0f && height < 5.0f ) || idMath::Fabs( motion.z ) < 0.25f ) {
			clip = "BOTH_P1_S1_TR";
			if ( dodge ) {
				dodgeClip = gameLocal.random.RandomInt( 2 ) ? "BOTH_DODGE_FL" : "BOTH_DODGE_BL";
			}
		} else if ( side < -12.0f || ( side < -3.0f && height < 5.0f ) ) {
			clip = "BOTH_P1_S1_TL";
			if ( dodge ) {
				dodgeClip = gameLocal.random.RandomInt( 2 ) ? "BOTH_DODGE_FR" : "BOTH_DODGE_BR";
			}
		}
	} else if ( height > -22.0f ) {
		if ( side > 8.0f || ( side > 3.0f && height < -11.0f ) ) {
			clip	  = "BOTH_P1_S1_TR";
			dodgeClip = dodge ? "BOTH_DODGE_L" : NULL;
		} else if ( side < -8.0f || ( side < -3.0f && height < -11.0f ) ) {
			clip	  = "BOTH_P1_S1_TL";
			dodgeClip = dodge ? "BOTH_DODGE_R" : NULL;
		}
	} else {
		clip = side >= 0.0f ? "BOTH_P1_S1_BL" : "BOTH_P1_S1_BR";
	}
	if ( dodgeClip != NULL && StartPhase( RECOVER, dodgeClip ) ) {
		spawnArgs.SetInt( "parryReCalcTime", phaseEnd - 200 );
		return;
	}
	// Jedi_CheckFlipEvasions: clear the low obstacle hull on the side away
	// from the incoming blade before committing to a lateral aerial.
	const bool evadeLow = canDodge && height < -36.0f && ( height < -44.0f || gameLocal.random.RandomInt( 3 ) == 0 );
	if ( evadeLow && gameLocal.random.RandomInt( 2 ) != 0 ) {
		const bool	 left	 = side >= 0.0f;
		const idVec3 lateral = idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToMat3( )[ 1 ] * ( left ? 1.0f : -1.0f );
		const idVec3 origin	 = GetPhysics( )->GetOrigin( );
		idBounds	 hull	 = GetPhysics( )->GetBounds( );
		hull[ 0 ].z			 = 0.0f;
		hull[ 1 ].z			 = 24.0f;
		trace_t clearance;
		gameLocal.TraceBounds( this, clearance, origin, origin + lateral * 128.0f, hull, MASK_MONSTERSOLID, this );
		if ( clearance.fraction == 1.0f ) {
			const bool	aerial = gameLocal.random.RandomInt( 2 ) != 0;
			const char *flip   = left ? ( aerial ? "BOTH_ARIAL_LEFT" : "BOTH_CARTWHEEL_LEFT" )
									  : ( aerial ? "BOTH_ARIAL_RIGHT" : "BOTH_CARTWHEEL_RIGHT" );
			if ( StartPhase( RECOVER, flip ) ) {
				GetPhysics( )->SetLinearVelocity( lateral * 200.0f + idVec3( 0, 0, 200 ) );
				jkx::PlayForceCue( *this, "snd_jump" );
				return;
			}
		}
	}
	if ( evadeLow && spawnArgs.GetBool( "saber_butterfly" ) && gameLocal.random.RandomInt( 3 ) == 0 ) {
		const bool	 left		 = gameLocal.random.RandomInt( 2 ) == 0;
		const idVec3 origin		 = GetPhysics( )->GetOrigin( );
		const idVec3 destination = origin + viewAxis[ 1 ] * ( left ? 48.0f : -48.0f );
		trace_t		 clearance;
		trace_t		 landing;
		gameLocal.TraceBounds( this, clearance, origin, destination, GetPhysics( )->GetBounds( ), MASK_MONSTERSOLID,
							   this );
		gameLocal.TracePoint( this, landing, destination, destination - idVec3( 0, 0, 48 ), MASK_SOLID, this );
		if ( clearance.fraction == 1.0f && landing.fraction < 1.0f &&
			 StartPhase( BUTTERFLY, left ? "BOTH_BUTTERFLY_LEFT" : "BOTH_BUTTERFLY_RIGHT" ) ) {
			idVec3 velocity = GetPhysics( )->GetLinearVelocity( );
			velocity.z		= 225.0f;
			GetPhysics( )->SetLinearVelocity( velocity );
			jkx::PlayForceCue( *this, "snd_jump" );
			return;
		}
	}

	if ( phase != GUARD ||
		 animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != GetAnim( ANIMCHANNEL_TORSO, clip ) ) {
		if ( !StartPhase( GUARD, clip, false, true ) ) {
			return;
		}
	}
	const int skill	   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	int		  debounce = 0;
	if ( spawnArgs.GetInt( "saber_style" ) == 5 ) {
		debounce = skill == 0 ? 100 : 0;
	} else if ( skill == 2 ) {
		debounce = gameLocal.random.RandomInt( 151 );
	} else {
		debounce = skill == 0 ? 200 : 100;
		if ( gameLocal.random.RandomInt( 3 ) == 0 ) {
			debounce /= 2;
		}
	}
	spawnArgs.SetInt( "parryReCalcTime", gameLocal.time + gameLocal.random.RandomInt( debounce + 1 ) );
}

bool jkxSaberDuelist::TrySaberMeleeParry( idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	if ( phase == SABER_FLIGHT || gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return false;
	}
	idVec3	   guard;
	idVec3	   crossing;
	trace_t	   solid;
	const bool quickReaction =
		phase == TRANSITION || phase == RECOVER || ( HasQuickReactions( ) && ( phase == WINDUP || phase == STRIKE ) );
	if ( ( phase != READY && phase != GUARD && !quickReaction ) || !ReadBlade( guard, solid ) ||
		 !jkx::SaberIntercepts( start, contact, guard, solid.endpos, jkx::SaberContactTolerance( ), &crossing ) ) {
		return false;
	}
	const bool	broken = jkx::BreaksOrdinaryGuard( attacker, *this );
	const bool	recoil = !broken && phase == STRIKE;
	const idStr clip   = recoil ? va( moves[ moveIndex ].bounce, attackStyle )
								: jkx::MeleeParryClip( GetEyePosition( ), -viewAxis[ 1 ], crossing, broken );
	if ( !PlaySaberMeleeParry( attacker, clip, broken, quickReaction || phase == GUARD ) ) {
		return false;
	}
	jkx::BladeClashEffect( crossing, contact - start );
	if ( broken || gameLocal.random.RandomInt( 2 ) == 0 ) {
		AdjustAggression( broken ? -2 : -1 );
	}
	counter = !broken && !recoil && spawnArgs.GetInt( "saber_style" ) == 5;
	if ( counter ) {
		// The animation names and authored end quadrants differ for parries.
		jkx::saberQuadrant_t end = jkx::SABER_T;
		if ( idStr::Icmp( clip, "BOTH_P1_S1_TR" ) == 0 ) {
			end = jkx::SABER_TL;
		} else if ( idStr::Icmp( clip, "BOTH_P1_S1_TL" ) == 0 ) {
			end = jkx::SABER_TR;
		} else if ( idStr::Icmp( clip, "BOTH_P1_S1_BL" ) == 0 ) {
			end = jkx::SABER_BR;
		} else if ( idStr::Icmp( clip, "BOTH_P1_S1_BR" ) == 0 ) {
			end = jkx::SABER_BL;
		}
		spawnArgs.SetInt( "parry_end_quad", int( end ) );
	}
	if ( recoil ) {
		phase	   = ATTACK_BOUNCE;
		phaseStart = gameLocal.time;
		phaseEnd   = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
	} else {
		phase = READY;
	}
	nextAttack = gameLocal.time;
	return !broken;
}

bool jkxSaberDuelist::TrySaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
										 idVec3 &outgoing ) {
	if ( health <= 0 || IsHidden( ) ) {
		return false;
	}
	if ( GetEnemy( ) == NULL && attacker != NULL && attacker->IsType( idActor::Type ) &&
		 static_cast<idActor *>( attacker )->team != team && SetEnemy( attacker ) ) {
		ForceTacticalUpdate( );
	}
	if ( attacker != NULL && GetEnemy( ) == attacker && rangedThreat.GetEntity( ) != attacker ) {
		rangedThreat = attacker;
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_DUELIST_BOLT_ALERT %s %s\n", GetName( ), attacker->GetName( ) );
		}
	}
	const float reflectCone = 0.2f; // Outcast's SABER_REFLECT_MISSILE_CONE.
	if ( phase != READY || aifl.scripted || GetEnemy( ) == NULL || viewAxis[ 0 ] * -incoming <= reflectCone ||
		 gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return false;
	}
	const idVec3 offset = contact.endpos - GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const float	 side	= offset * viewAxis[ 1 ];
	const char	*clip	= "BOTH_P1_S1_T_";
	if ( offset.z < 0.0f ) {
		clip = side >= 0.0f ? "BOTH_P1_S1_BL" : "BOTH_P1_S1_BR";
	} else if ( idMath::Fabs( side ) > 4.0f ) {
		clip = side >= 0.0f ? "BOTH_P1_S1_TL" : "BOTH_P1_S1_TR";
	}
	if ( !StartPhase( RECOVER, clip ) ) {
		return false;
	}
	idEntity	*target = GetEnemy( );
	const idVec3 aim	= target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
														  : target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
	outgoing			= aim - contact.endpos;
	if ( outgoing.Normalize( ) == 0.0f ) {
		outgoing = -incoming;
	}
	StartSound( "snd_saber_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayCombatVoice( "deflect" );
	jkx::PlaySaberEntitySparks( contact, *this, incoming, false );
	return true;
}

void jkxSaberDuelist::UpdatePhase( ) {
	if ( phase == JUMP_CHASE ) {
		if ( gameLocal.time - phaseStart >= 150 && GetPhysics( )->HasGroundContacts( ) ) {
			phase	   = READY;
			nextAttack = gameLocal.time + 200;
		}
		return;
	}
	if ( phase == READY || phase == FORCE_CAST || phase == SABER_FLIGHT || gameLocal.time < phaseEnd ) {
		return;
	}
	const phase_t completed = phase;
	phase					= READY;
	if ( const idEntity *target = GetEnemy( ) ) {
		if ( ( completed == WINDUP || completed == TRANSITION ) && target->health > 0 &&
			 StartMove( STRIKE, moves[ moveIndex ].attack ) ) {
			return;
		}
		if ( completed == STRIKE && target->health > 0 && CanStrike( *target ) && !aifl.scripted &&
			 !spawnArgs.GetBool( "no_ranged_fire" ) && gameLocal.time >= spawnArgs.GetInt( "saber_stagger_until" ) ) {
			static const jkx::saberQuadrant_t ends[] = { jkx::SABER_B,	jkx::SABER_R,  jkx::SABER_L, jkx::SABER_BR,
														 jkx::SABER_TL, jkx::SABER_TR, jkx::SABER_BL };
			if ( ContinueCut( ends[ moveIndex ], false ) ) {
				return;
			}
		}
		if ( completed == STRIKE && StartMove( RECOVER, moves[ moveIndex ].recover ) ) {
			return;
		}
	}
	nextAttack = gameLocal.time + 150;
}

bool jkxSaberDuelist::ForceTrace( const idActor &target, float range ) const {
	const idVec3 start = GetEyePosition( );
	const idVec3 end   = target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	if ( ( end - start ).LengthSqr( ) > Square( range ) ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, start, end, MASK_SHOT_BOUNDINGBOX, this );
	return trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) == &target;
}

void jkxSaberDuelist::TryForcePower( ) {
	idEntity *enemy = GetEnemy( );
	if ( phase != READY || aifl.scripted || enemy == NULL || enemy->health <= 0 || enemy->IsHidden( ) ||
		 !enemy->IsType( idActor::Type ) || !IsEnemyVisible( ) ||
		 gameLocal.time < spawnArgs.GetInt( "npc_force_decision" ) ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) || !GetPhysics( )->HasGroundContacts( ) ||
		 enemy->spawnArgs.GetBool( "force_immune" ) ||
		 enemy->spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ) {
		return;
	}
	idActor		&target		= *static_cast<idActor *>( enemy );
	const idVec3 separation = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float	 distance	= separation.Length( );
	if ( idMath::Fabs( separation.z ) > 96.0f ||
		 idMath::Fabs( idMath::AngleDelta( separation.ToYaw( ), viewAxis[ 0 ].ToYaw( ) ) ) > 55.0f ) {
		return;
	}
	const int									  energy = spawnArgs.GetInt( "force_energy", "100" );
	const float									  enemyDistance = EnemyDistance( target );
	const bool									  matchSpeed =
		target.IsType( idPlayer::Type ) && target.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
	const bool tavionStyle = spawnArgs.GetInt( "saber_style" ) == 5;
	const bool speedActive = spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
	spawnArgs.SetInt( "npc_force_decision", gameLocal.time + ( tavionStyle ? 200 : 400 ) );
	if ( matchSpeed && !speedActive && tavionStyle && spawnArgs.GetInt( "force_speed_level" ) > 0 &&
		 energy >= forceMoves[ FORCE_SPEED ].cost ) {
		const int chance[] = { 10, 4, 2 };
		if ( gameLocal.random.RandomInt( chance[ idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ] ) == 0 ) {
			StartForcePower( FORCE_SPEED, target, idMath::ClampInt( 1, 3, spawnArgs.GetInt( "force_speed_level" ) ) );
			return;
		}
	}
	// Jedi_CombatDistance gives Desann and each rank tier a different attack interval.
	const int chanceScale = spawnArgs.GetInt( "force_attack_chance_scale", "5" );
	if ( chanceScale <= 0 || enemyDistance <= 100 + gameLocal.random.RandomInt( 101 ) || enemyDistance >= 500 ) {
		return;
	}
	bool opponentHasSaber = target.spawnArgs.GetBool( "saber_equipped" );
	if ( target.IsType( idPlayer::Type ) ) {
		const int slot	 = static_cast<const idPlayer &>( target ).GetCurrentWeapon( );
		opponentHasSaber = idStr::Icmp( target.spawnArgs.GetString( va( "def_weapon%d", slot ) ), "weapon_saber" ) == 0;
	}
	if ( gameLocal.random.RandomInt( chanceScale * 10 + 1 ) >= 5 &&
		 ( opponentHasSaber || gameLocal.random.RandomInt( chanceScale + 1 ) != 0 ) ) {
		return;
	}
	bool available[ FORCE_POWER_COUNT ];
	for ( int i = 0; i < FORCE_POWER_COUNT; ++i ) {
		const forceMove_t &power = forceMoves[ i ];
		available[ i ] = spawnArgs.GetInt( power.rankKey ) > 0 && energy >= power.cost && distance >= power.minRange &&
						 distance <= power.maxRange;
	}
	forcePower_t power = FORCE_SABER_THROW;
	if ( gameLocal.random.RandomInt( 2 ) == 0 ) {
		if ( available[ FORCE_PULL ] && gameLocal.random.RandomInt( 3 ) == 0 ) {
			power = FORCE_PULL;
		} else if ( available[ FORCE_LIGHTNING ] && gameLocal.random.RandomInt( 2 ) != 0 ) {
			power = FORCE_LIGHTNING;
		} else if ( available[ FORCE_GRIP ] ) {
			power = FORCE_GRIP;
		}
	}
	if ( !available[ power ] || ( power == FORCE_SABER_THROW && speedActive ) || !ForceTrace( target, 550.0f ) ) {
		return;
	}
	if ( StartForcePower( power, target, idMath::ClampInt( 1, 3, spawnArgs.GetInt( forceMoves[ power ].rankKey ) ) ) ) {
		spawnArgs.SetInt( "npc_force_decision", gameLocal.time + 2100 + gameLocal.random.RandomInt( 1000 ) );
	}
}

bool jkxSaberDuelist::StartForcePower( forcePower_t power, idActor &target, int rank ) {
	const forceMove_t &powerDef = forceMoves[ power ];
	const int		   now		= gameLocal.time;
	const bool		   channel	= power == FORCE_GRIP || power == FORCE_LIGHTNING;
	const phase_t	   next		= channel ? FORCE_CAST : ( power == FORCE_SABER_THROW ? SABER_FLIGHT : RECOVER );
	idVec3			   saberStart;
	if ( power == FORCE_SABER_THROW ) {
		trace_t blade;
		if ( hilt.GetEntity( ) == NULL || !ReadBlade( saberStart, blade ) ) {
			return false;
		}
	}
	if ( powerDef.clip != NULL && !StartPhase( next, powerDef.clip, channel ) ) {
		return false;
	}
	spawnArgs.SetInt( "force_energy", spawnArgs.GetInt( "force_energy", "100" ) - powerDef.cost );
	spawnArgs.SetInt( "npc_force_regen", now + 750 );
	if ( channel ) {
		move.fl.allowAnimMove	  = false;
		move.fl.allowPrevAnimMove = false;
		if ( power == FORCE_GRIP ) {
			phaseEnd = now + 3000;
		} else if ( rank > 1 ) {
			const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
			phaseEnd		= now + 1000 + gameLocal.random.RandomInt( 2001 + skill * 500 );
		}
		spawnArgs.SetInt( "npc_force_channel", power );
		spawnArgs.SetInt( "npc_force_target", gameLocal.GetSpawnId( &target ) );
		spawnArgs.SetInt( "npc_force_tick", now );
		spawnArgs.SetInt( "npc_force_health", health );
		if ( power == FORCE_GRIP ) {
			const idVec3 anchor = target.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 48 );
			target.spawnArgs.SetVector( "force_grip_goal", anchor );
			target.spawnArgs.SetInt( "force_grip_owner", gameLocal.GetSpawnId( this ) );
			target.spawnArgs.SetInt( "force_grip_until", now + 100 );
		}
	} else if ( power == FORCE_PUSH || power == FORCE_PULL ) {
		const bool	 pull	   = power == FORCE_PULL;
		const idVec3 origin	   = GetPhysics( )->GetOrigin( );
		idPhysics	*physics   = target.GetPhysics( );
		idVec3		 direction = physics->GetOrigin( ) - origin;
		direction.z			   = 0.0f;
		const float	 distance  = direction.Normalize( );
		const float	 speed	   = pull ? Min( distance * 2.0f, 160.0f + 60.0f * rank ) : 210.0f + 65.0f * rank;
		const idVec3 velocity  = direction * ( pull ? -speed : speed ) + idVec3( 0, 0, pull ? 96.0f : 125.0f );
		// Native damage impulses from one actor to another are filtered out.
		// Force knockback supplies launch velocity to the ordinary collision solver.
		physics->SetLinearVelocity( velocity );
	} else if ( power == FORCE_SPEED ) {
		spawnArgs.SetInt( "force_speed_until", now + 10000 );
		spawnArgs.SetFloat( "npc_force_speed_scale", 1.0f + 0.25f * rank );
	} else if ( power == FORCE_SABER_THROW ) {
		spawnArgs.SetVector( "npc_saber_position", saberStart );
		spawnArgs.SetVector( "npc_saber_aim", target.GetPhysics( )->GetAbsBounds( ).GetCenter( ) );
		spawnArgs.SetBool( "npc_saber_return", false );
		phaseEnd = now + 2800;
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	if ( powerDef.cue != NULL ) {
		jkx::PlayForceCue( *this, powerDef.cue );
	}
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_DUELIST_FORCE %s %s rank=%d target=%s\n", GetName( ), powerDef.rankKey, rank,
						  target.GetName( ) );
	}
	return true;
}

void jkxSaberDuelist::EndForceChannel( bool playRelease ) {
	jkx::ClearForceArc( forceArcHandle );
	if ( phase != FORCE_CAST ) {
		return;
	}
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "npc_force_target" ) );
	idEntity  *target = reference.GetEntity( );
	const bool grip	  = spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP;
	if ( grip && target != NULL && target->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( this ) ) {
		target->spawnArgs.Delete( "force_grip_owner" );
		target->spawnArgs.Delete( "force_grip_until" );
	}
	spawnArgs.Delete( "npc_force_target" );
	phase = READY;
	if ( playRelease && !StartPhase( RECOVER, grip ? "BOTH_FORCEGRIP_RELEASE" : "BOTH_FORCELIGHTNING_RELEASE" ) ) {
		ProcessEvent( &AI_ScriptedStop );
	}
}

void jkxSaberDuelist::UpdateForcePower( ) {
	const int now	 = gameLocal.time;
	const int energy = spawnArgs.GetInt( "force_energy", "100" );
	if ( phase != FORCE_CAST ) {
		if ( energy < 100 && now >= spawnArgs.GetInt( "npc_force_regen" ) ) {
			spawnArgs.SetInt( "force_energy", energy + 1 );
			spawnArgs.SetInt( "npc_force_regen", now + 100 );
		}
		return;
	}

	idEntityPtr<idActor> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "npc_force_target" ) );
	idActor	  *target = reference.GetEntity( );
	const bool grip	  = spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP;
	const int  cost	  = grip ? 3 : 2;
	if ( target == NULL || target->health <= 0 || target->IsHidden( ) || now >= phaseEnd || energy < cost ||
		 health < spawnArgs.GetInt( "npc_force_health" ) || now < spawnArgs.GetInt( "force_grip_until" ) ||
		 !ForceTrace( *target, 512.0f ) ) {
		EndForceChannel( true );
		return;
	}
	if ( grip ) {
		target->spawnArgs.SetInt( "force_grip_until", now + 100 );
	} else {
		idVec3				wrist = GetEyePosition( );
		idMat3				axis;
		const jointHandle_t hand = animator.GetJointHandle( "lhand" );
		if ( hand != INVALID_JOINT ) {
			GetJointWorldTransform( hand, now, wrist, axis );
		}
		trace_t arc;
		gameLocal.TracePoint( this, arc, wrist, target->GetPhysics( )->GetAbsBounds( ).GetCenter( ),
							  MASK_SHOT_BOUNDINGBOX, this );
		jkx::PresentForceArc( forceArcHandle, entityNumber, wrist, arc.endpos );
	}
	if ( now >= spawnArgs.GetInt( "npc_force_tick" ) ) {
		const idVec3 direction = ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).ToNormal( );
		target->Damage( this, this, direction, grip ? "damage_force_grip" : "damage_force_lightning",
						grip ? 1.0f : 2.0f, INVALID_JOINT );
		spawnArgs.SetInt( "force_energy", energy - cost );
		spawnArgs.SetInt( "npc_force_tick", now + ( grip ? 500 : 100 ) );
		spawnArgs.SetInt( "npc_force_regen", now + 750 );
	}
}

void jkxSaberDuelist::ClearThrownSaber( ) {
	if ( thrownHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( thrownHiltHandle );
		thrownHiltHandle = -1;
	}
}

void jkxSaberDuelist::UpdateThrownSaber( ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	idVec3			  hand;
	trace_t			  mountedBlade;
	if ( weapon == NULL || !ReadBlade( hand, mountedBlade ) ) {
		ClearThrownSaber( );
		presentation.Clear( );
		phase = READY;
		return;
	}
	idVec3		 position	 = spawnArgs.GetVector( "npc_saber_position" );
	const bool	 returning	 = spawnArgs.GetBool( "npc_saber_return" );
	const idVec3 destination = returning ? hand : spawnArgs.GetVector( "npc_saber_aim" );
	idVec3		 travel		 = destination - position;
	const float	 distance	 = travel.Normalize( );
	const float	 stride		 = ( returning ? 950.0f : 730.0f ) * MS2SEC( gameLocal.msec );
	if ( ( returning && distance <= stride + 4.0f ) || gameLocal.time >= phaseEnd ) {
		ClearThrownSaber( );
		weapon->Show( );
		if ( !StartPhase( RECOVER, "BOTH_SABERTHROW1STOP" ) ) {
			phase = READY;
		}
		return;
	}
	trace_t trace;
	gameLocal.TraceBounds( this, trace, position, position + travel * Min( stride, distance ),
						   idBounds( vec3_origin ).Expand( 9.0f ), returning ? MASK_SOLID : MASK_SHOT_BOUNDINGBOX,
						   this );
	const idVec3 sweepStart = position;
	position = trace.endpos;
	spawnArgs.SetVector( "npc_saber_position", position );
	if ( !returning && ( trace.fraction < 1.0f || distance <= stride + 4.0f ) ) {
		spawnArgs.SetBool( "npc_saber_return", true );
		idEntity *enemy = GetEnemy( );
		if ( trace.fraction < 1.0f && enemy != NULL && gameLocal.GetTraceEntity( trace ) == enemy &&
			 enemy->fl.takedamage ) {
			const bool blocked = jkx::TryBladeParry( *enemy, *this, sweepStart, trace.endpos );
			if ( !blocked ) {
				ApplyBladeContactDamage( *this, *enemy, trace, travel );
			}
			jkx::PlaySaberEntitySparks( trace, *enemy, travel, !blocked );
		}
	}
	const idDict  *definition = gameLocal.FindEntityDefDict( "weapon_saber", false );
	renderEntity_t model;
	idVec3		   bladeBase;
	idMat3		   bladeAxis;
	const float	   rotation = MS2SEC( gameLocal.time - phaseStart ) * 1200.0f;
	if ( definition == NULL ||
		 !jkx::SaberFlightModel( *weapon, *definition, position, rotation, model, bladeBase, bladeAxis ) ) {
		ClearThrownSaber( );
		weapon->Show( );
		phase = READY;
		return;
	}
	weapon->Hide( );
	model.entityNum = entityNumber;
	if ( thrownHiltHandle == -1 ) {
		thrownHiltHandle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( thrownHiltHandle, &model );
	}
	const idVec3 endpoint = bladeBase - bladeAxis[ 0 ] * jkx::SABER_BLADE_LENGTH;
	trace_t		 blade;
	gameLocal.TracePoint( this, blade, bladeBase, endpoint, MASK_SOLID, this );
	PresentBlade( bladeBase, blade );
}

// Jedi_ClearPathToSpot checks both clearance and floor support along the segment.
static bool ClearWalkToEnemy( jkxSaberDuelist &actor, const idEntity &target, const idVec3 &dest ) {
	const idVec3 start = actor.GetPhysics( )->GetOrigin( );
	idBounds	 hull  = actor.GetPhysics( )->GetBounds( );
	const float	 step  = 18.0f;
	hull[ 0 ].z += step;
	trace_t trace;
	gameLocal.TraceBounds( &actor, trace, start, dest, hull, MASK_MONSTERSOLID, &actor );
	if ( trace.fraction < 1.0f ) {
		return trace.fraction > 0.0f && gameLocal.GetTraceEntity( trace ) == &target;
	}
	idVec3		direction = dest - start;
	const float distance  = direction.Normalize( );
	const float stride	  = Max( 1.0f, hull[ 1 ].x - hull[ 0 ].x );
	const float drop	  = dest.z > start.z ? step : 64.0f;
	for ( float offset = stride; offset < distance; offset += stride ) {
		const idVec3 sample = start + direction * offset;
		gameLocal.TraceBounds( &actor, trace, sample, sample - idVec3( 0, 0, drop ), hull, MASK_MONSTERSOLID, &actor );
		if ( trace.fraction >= 1.0f ) {
			return false;
		}
	}
	return true;
}

void jkxSaberDuelist::TryJumpChase( ) {
	idEntity *target = GetEnemy( );
	if ( phase != READY || aifl.scripted || target == NULL || target->health <= 0 || target->fl.notarget ||
		 spawnArgs.GetBool( "no_enemy_chase" ) || spawnArgs.GetBool( "no_acrobatics" ) ||
		 gameLocal.time < spawnArgs.GetInt( "jumpChaseDebounce" ) || !GetPhysics( )->HasGroundContacts( ) ||
		 !target->GetPhysics( )->HasGroundContacts( ) ) {
		return;
	}
	idPhysics	*physics = GetPhysics( );
	const idVec3 origin	 = physics->GetOrigin( );
	const idVec3 goal	 = target->GetPhysics( )->GetOrigin( );
	idVec3		 toward	 = goal - origin;
	const float	 rise	 = toward.z;
	toward.z			 = 0.0f;
	const float distance = toward.Normalize( );
	// Outcast only jump-chases targets within 550 horizontal units. The
	// ordinary native movement path still owns approaches on level ground.
	if ( idMath::Fabs( rise ) < 32.0f || rise <= -400.0f || distance <= 0.0f || distance >= 550.0f ||
		 ( health < 150 && ( rise < -128.0f || ( health < 30 && rise < 0.0f ) ) ) ) {
		return;
	}
	const float gravity = -physics->GetGravity( ).z;
	if ( gravity <= 0.0f ) {
		return;
	}
	spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + 450 );
	const idVec3 predicted = goal + target->GetPhysics( )->GetLinearVelocity( ) * 0.3f;
	if ( ClearWalkToEnemy( *this, *target, predicted ) ) {
		MoveToEnemy( );
		return;
	}
	const bool hunt = !CanSee( target, false ) &&
					  !CanSeeFrom( GetEyePosition( ), target->GetPhysics( )->GetAbsBounds( ).GetCenter( ), false ) &&
					  ( !enemy.lastVisibleTime || gameLocal.time - enemy.lastVisibleTime >= 500 );
	if ( hunt && MoveToEnemy( ) && !move.fl.done ) {
		return;
	}
	TurnToward( goal );
	const idVec3 side( -toward.y, toward.x, 0.0f );
	const float	 clearance = physics->GetBounds( )[ 1 ].x + target->GetPhysics( )->GetBounds( )[ 1 ].x + 4.0f;
	const idVec3 offsets[] = { -toward,		  toward,		  side,			 -side,
							   side - toward, -side - toward, side + toward, toward - side };
	for ( const idVec3 &offset : offsets ) {
		const idVec3 spot = goal + offset * clearance;
		trace_t		 floor;
		gameLocal.TraceBounds( this, floor, spot + idVec3( 0, 0, 16 ), spot - idVec3( 0, 0, 32 ), physics->GetBounds( ),
							   MASK_MONSTERSOLID, this );
		if ( floor.fraction <= 0.0f || floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ||
			 gameLocal.GetTraceEntity( floor ) == target ) {
			continue;
		}
		const idVec3 landing  = floor.endpos + idVec3( 0, 0, 6.0f );
		const float	 apex	  = Max( origin.z, landing.z ) + 112.0f;
		const float	 ascent	  = idMath::Sqrt( 2.0f * ( apex - origin.z ) / gravity );
		const float	 duration = ascent + idMath::Sqrt( 2.0f * ( apex - landing.z ) / gravity );
		idVec3		 launch	  = ( landing - origin ) / duration;
		launch.z			  = ascent * gravity;
		const int steps		  = 24;
		bool	  clear		  = true;
		idVec3	  previous	  = origin;
		for ( int step = 1; step <= steps; ++step ) {
			const float	 time  = duration * step / steps;
			const idVec3 point = origin + launch * time - idVec3( 0, 0, 0.5f * gravity * time * time );
			trace_t		 segment;
			gameLocal.TraceBounds( this, segment, previous, point, physics->GetBounds( ), MASK_MONSTERSOLID, this );
			if ( segment.fraction < 1.0f ) {
				clear = false;
				break;
			}
			previous = point;
		}
		if ( clear && StartPhase( JUMP_CHASE, "BOTH_FLIP_F" ) ) {
			TurnToward( landing );
			physics->SetLinearVelocity( launch );
			jkx::PlayForceCue( *this, "snd_jump" );
			PlayCombatVoice( "jump" );
			return;
		}
	}
	MoveToEnemy( );
}

bool jkxSaberDuelist::ReadBlade( idVec3 &base, trace_t &trace ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	const idDict	 *def	 = gameLocal.FindEntityDefDict( "weapon_saber", false );
	if ( weapon == NULL || def == NULL ) {
		return false;
	}
	const jointHandle_t socket = weapon->GetAnimator( )->GetJointHandle( def->GetString( "saber_flash_joint" ) );
	idMat3				axis;
	if ( socket == INVALID_JOINT || !weapon->GetJointWorldTransform( socket, gameLocal.time, base, axis ) ) {
		return false;
	}
	idMat3 flash;
	def->GetMatrix( "saber_flash_axis", NULL, flash );
	base += def->GetVector( "saber_flash_origin" ) * axis;
	const idVec3 tip = base - ( flash * axis )[ 0 ] * jkx::SABER_BLADE_LENGTH;
	gameLocal.TracePoint( this, trace, base, tip, MASK_SOLID, this );
	return true;
}

bool jkxSaberDuelist::sweep_t::operator( )( const idVec3 &base, const idVec3 &tip ) const {
	trace_t trace;
	gameLocal.TracePoint( &owner, trace, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, &owner );
	idEntity *enemy = owner.GetEnemy( );
	if ( enemy == NULL || !enemy->fl.takedamage ) {
		return true;
	}
	if ( jkx::TryBladeParry( *enemy, owner, base, trace.endpos ) ) {
		owner.hit = true;
		if ( gameLocal.random.RandomInt( 3 ) == 0 ) {
			owner.AdjustAggression( -1 );
		}
		return false;
	}
	if ( trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) != enemy ) {
		return true;
	}
	const int power =
		owner.phase == BUTTERFLY || owner.phase == FLIP_ATTACK ? 3 : ( owner.attackStyle == 5 ? 2 : owner.attackStyle );
	float scale = 1.0f;
	if ( !jkx::ResolveDuelistContact( *enemy, base, tip, owner.spawnArgs.GetString( "def_saber_damage" ), power, trace,
									  scale ) ) {
		return true;
	}
	owner.hit				 = true;
	const int previousHealth = enemy->health;
	jkx::PlaySaberEntitySparks( trace, *enemy, tip - base );
	ApplyBladeContactDamage( owner, *enemy, trace, ( tip - base ).ToNormal( ), scale );
	if ( enemy->health < previousHealth && gameLocal.random.RandomInt( 2 ) == 0 ) {
		owner.AdjustAggression( -1 );
	}
	if ( developer.GetBool( ) && enemy->health < previousHealth ) {
		gameLocal.Printf( "JKX_DUELIST_HIT %s %s %d t=%d damage=%d power=%d point=%s\n", owner.GetName( ),
						  enemy->GetName( ), enemy->health, gameLocal.time, previousHealth - enemy->health, power,
						  trace.c.point.ToString( 1 ) );
	}
	return false;
}

void jkxSaberDuelist::PresentBlade( const idVec3 &base, const trace_t &solid ) {
	const idVec3 &tip = solid.endpos;
	presentation.PresentScorch( *this, solid, ( tip - base ).LengthSqr( ) > 0.0001f );
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer != NULL ? viewer->GetRenderView( ) : NULL;
	const idVec3		tint   = spawnArgs.GetVector( "saber_tint", "1 0.25 0.20" );
	presentation.Present( *this, base, tip, tint, 1.0f, 0, view, solid.fraction >= 1.0f,
						  phase == STRIKE || phase == BUTTERFLY || phase == FLIP_ATTACK || phase == SABER_FLIGHT,
						  true );
}

void jkxSaberDuelist::UpdateBlade( ) {
	idVec3	base;
	trace_t trace;
	if ( !spawnArgs.GetBool( "saber_active" ) || !ReadBlade( base, trace ) ) {
		presentation.Clear( );
		previousBlade = false;
		return;
	}
	const idVec3	 &tip	   = trace.endpos;
	PresentBlade( base, trace );
	const bool damaging = phase == FLIP_ATTACK
							  ? jkx::FlipDamageWindow( gameLocal.time, phaseStart, phaseEnd )
							  : ( phase == STRIKE || phase == BUTTERFLY ) &&
									jkx::SaberDamageWindow( gameLocal.time - phaseStart, phaseEnd - phaseStart );
	if ( damaging && !hit ) {
		sweep_t sweep = { *this };
		jkx::TraceSaberSweep( base, tip, oldBase, oldTip, previousBlade, sweep );
	}
	oldBase		  = base;
	oldTip		  = tip;
	previousBlade = true;
}

void jkxSaberDuelist::Think( ) {
	// READY returns movement ownership to native tactics. A completed combat
	// reaction must not leave this controller parked like a cinematic actor.
	if ( health > 0 && phase == READY && !aifl.scripted && stateThread.IsIdle( ) && GetEnemy( ) != NULL &&
		 !aifl.scriptedEndWithIdle ) {
		aifl.scriptedEndWithIdle = true;
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_DUELIST_RESUME %s completed=%s\n", GetName( ),
							  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ) );
		}
	}
	idAI::Think( );
	if ( !gameLocal.isNewFrame || health <= 0 ) {
		return;
	}
	idEntity *enemy = GetEnemy( );
	if ( DebugActions( ) && gameLocal.time / 1000 != gameLocal.previousTime / 1000 ) {
		gameLocal.Printf(
			"DUEL_STATE t=%d actor=%s target=%s phase=%d visible=%d los=%d scripted=%d grounded=%d goal=%s\n",
			gameLocal.time, GetName( ), enemy ? enemy->GetName( ) : "none", int( phase ), int( IsEnemyVisible( ) ),
			int( enemy && CanSee( enemy, false ) ), int( aifl.scripted ), int( GetPhysics( )->HasGroundContacts( ) ),
			move.moveDest.ToString( 1 ) );
	}
	RateEnemy( enemy );
	const bool active = enemy != NULL && enemy->health > 0 && !IsHidden( );
	if ( active && !spawnArgs.GetBool( "saber_active" ) ) {
		StartSound( "snd_saber_on", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	spawnArgs.SetBool( "saber_active", active );
	UpdateForcePower( );
	if ( gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return;
	}
	UpdatePhase( );
	ReadIncomingSwing( );
	// Jedi_CombatDistance keeps the legs working during ordinary torso cuts.
	// Scripted full-body moves retain control of the movement goal.
	if ( enemy != NULL && enemy->health > 0 && !counter && !aifl.scripted &&
		 gameLocal.time >= spawnArgs.GetInt( "saber_stagger_until" ) &&
		 ( phase == READY || phase == WINDUP || phase == STRIKE || phase == TRANSITION || phase == GUARD ||
		   phase == RECOVER ) ) {
		TryFootwork( *enemy );
	}
	TryJumpChase( );
	TryForcePower( );
	TryAttack( );
	if ( phase == SABER_FLIGHT ) {
		UpdateThrownSaber( );
	} else {
		UpdateBlade( );
	}
	if ( phase == STRIKE && gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) ) {
		StartMove( ATTACK_BOUNCE, moves[ moveIndex ].bounce );
	}
}
