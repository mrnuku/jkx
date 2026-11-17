// Source behavior reference: Raven Software's Outcast AI_Jedi.cpp and bg_pmove.cpp.
// Native SDK choreography for Outcast saber duelists.
#include "../Game_local.h"
#include "../weapon/JKXSaberBlade.h"
#include "../weapon/JKXForcePresentation.h"
#include "../weapon/JKXSaberOffense.h"
#include "../weapon/JKXSaberSweep.h"

class idJKXSaberDuelist : public idAI {
public:
	CLASS_PROTOTYPE( idJKXSaberDuelist );

	~idJKXSaberDuelist( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	bool TryJKXSaberMeleeParry( idActor &attacker ) override;
	bool TryJKXSaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
							   idVec3 &outgoing ) override;

protected:
	void OnDeath( ) override;

private:
	enum phase_t {
		READY,
		WINDUP,
		STRIKE,
		RECOVER,
		BUTTERFLY,
		JUMP_CHASE,
		FORCE_CAST,
		SABER_FLIGHT
	};

	struct move_t {
		const char *start;
		const char *attack;
		const char *recover;
		const char *bounce;
	};

	static const move_t moves[];

	enum forcePower_t {
		FORCE_PUSH,
		FORCE_PULL,
		FORCE_SPEED,
		FORCE_GRIP,
		FORCE_LIGHTNING,
		FORCE_SABER_THROW,
		FORCE_POWER_COUNT
	};

	struct forceMove_t {
		const char *rankKey;
		const char *cue;
		const char *clip;
		float		minRange;
		float		maxRange;
		int			cost;
	};

	static const forceMove_t forceMoves[ FORCE_POWER_COUNT ];
	bool StartPhase( phase_t phase, const char *clip, bool loop = false );
	void TryForcePower( );
	bool StartForcePower( forcePower_t power, idActor &target, int rank );
	void UpdateForcePower( );
	void EndForceChannel( bool playRelease );
	bool ForceTrace( const idActor &target, float range ) const;
	void UpdateThrownSaber( );
	void ClearThrownSaber( );
	void PresentBlade( const idVec3 &base, const idVec3 &tip, bool showTip );
	bool StartMove( phase_t phase, const char *pattern );
	bool CanStrike( const idEntity &target ) const;
	void TryAttack( );
	void TryJumpChase( );
	void UpdatePhase( );
	void UpdateBlade( );
	bool ReadBlade( idVec3 &base, trace_t &trace );

	struct sweep_t {
		idJKXSaberDuelist &owner;
		bool operator( )( const idVec3 &base, const idVec3 &tip ) const;
	};

	idEntityPtr<idAnimatedEntity> hilt;
	idEntityPtr<idEntity>		  rangedThreat;
	qhandle_t					  forceArcHandle						 = -1;
	qhandle_t					  thrownHiltHandle						 = -1;
	qhandle_t					  bladeHandles[ jkx::SABER_BLADE_PARTS ] = { -1, -1, -1, -1 };
	phase_t						  phase									 = READY;
	int							  moveIndex								 = 0;
	int							  attackStyle							 = 5;
	int							  phaseStart							 = 0;
	int							  phaseEnd								 = 0;
	int							  nextAttack							 = 0;
	bool						  counter								 = false;
	bool						  hit									 = false;
	bool						  previousBlade							 = false;
	idVec3						  oldBase								 = vec3_origin;
	idVec3						  oldTip								 = vec3_origin;
};

CLASS_DECLARATION( idAI, idJKXSaberDuelist )
END_CLASS

const idJKXSaberDuelist::move_t idJKXSaberDuelist::moves[] = {
	{ "BOTH_S%d_S1_T_", "BOTH_A%d_T__B_", "BOTH_R%d_B__S1", "BOTH_B%d_T____" },
	{ "BOTH_S%d_S1__L", "BOTH_A%d__L__R", "BOTH_R%d__R_S1", "BOTH_B%d__L___" },
	{ "BOTH_S%d_S1__R", "BOTH_A%d__R__L", "BOTH_R%d__L_S1", "BOTH_B%d__R___" },
	{ "BOTH_S%d_S1_TL", "BOTH_A%d_TL_BR", "BOTH_R%d_BR_S1", "BOTH_B%d_TL___" },
	{ "BOTH_S%d_S1_BR", "BOTH_A%d_BR_TL", "BOTH_R%d_TL_S1", "BOTH_B%d_BR___" },
	{ "BOTH_S%d_S1_BL", "BOTH_A%d_BL_TR", "BOTH_R%d_TR_S1", "BOTH_B%d_BL___" },
	{ "BOTH_S%d_S1_TR", "BOTH_A%d_TR_BL", "BOTH_R%d_BL_S1", "BOTH_B%d_TR___" } };

// Powers and ranks are supplied by the retail actor definitions. The combat
// scheduler adapts Outcast's distance and availability checks to SDK AI.
const idJKXSaberDuelist::forceMove_t idJKXSaberDuelist::forceMoves[ FORCE_POWER_COUNT ] = {
	{ "jkx_force_push_level", "snd_push", "BOTH_FORCEPUSH", 36.0f, 512.0f, 15 },
	{ "jkx_force_pull_level", "snd_pull", "BOTH_FORCEPULL", 75.0f, 448.0f, 15 },
	{ "jkx_force_speed_level", "snd_speed", NULL, 48.0f, 550.0f, 50 },
	{ "jkx_force_grip_level", "snd_grip", "BOTH_FORCEGRIP_HOLD", 52.0f, 512.0f, 20 },
	{ "jkx_force_lightning_level", "snd_lightning", "BOTH_FORCELIGHTNING_HOLD", 56.0f, 512.0f, 12 },
	{ "jkx_force_saber_throw_level", NULL, "BOTH_SABERTHROW1START", 68.0f, 512.0f, 20 } };

void idJKXSaberDuelist::Spawn( ) {
	idDict args;
	args.Set( "classname", "jkx_duelist_hilt" );
	args.Set( "spawnclass", "idAnimatedEntity" );
	args.Set( "model", "jkx_saber_hilt_model" );
	idEntity *entity = NULL;
	if ( gameLocal.SpawnEntityDef( args, &entity, false ) && entity != NULL ) {
		hilt = static_cast<idAnimatedEntity *>( entity );
		entity->BindToJoint( this, spawnArgs.GetString( "jkx_saber_hand" ), true );
		entity->GetPhysics( )->SetOrigin( spawnArgs.GetVector( "jkx_saber_hand_origin" ) );
		idMat3 handAxis;
		spawnArgs.GetMatrix( "jkx_saber_hand_axis", NULL, handAxis );
		entity->GetPhysics( )->SetAxis( handAxis );
		entity->GetPhysics( )->SetContents( 0 );
	}
}

idJKXSaberDuelist::~idJKXSaberDuelist( ) {
	ClearThrownSaber( );
	jkx::ClearForceArc( forceArcHandle );
	jkx::ClearSaberBlade( bladeHandles );
}

void idJKXSaberDuelist::Save( idSaveGame *out ) const {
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

void idJKXSaberDuelist::Restore( idRestoreGame *in ) {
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
	if ( savedPhase < READY || savedPhase > SABER_FLIGHT || attackStyle < 1 || attackStyle > 5 || moveIndex < 0 ||
		 moveIndex >= int( sizeof( moves ) / sizeof( moves[ 0 ] ) ) ) {
		in->Error( "Invalid JKX duelist saber sequence" );
		return;
	}
	phase		  = static_cast<phase_t>( savedPhase );
	previousBlade = false;
}

void idJKXSaberDuelist::OnDeath( ) {
	EndForceChannel( false );
	ClearThrownSaber( );
	jkx::ClearSaberBlade( bladeHandles );
	idAI::OnDeath( );
}

bool idJKXSaberDuelist::StartPhase( phase_t requested, const char *clip, bool loop ) {
	if ( GetAnim( ANIMCHANNEL_TORSO, clip ) == 0 ) {
		gameLocal.Warning( "Missing saber animation %s on %s", clip, GetName( ) );
		return false;
	}
	ScriptedAnim( clip, 0, loop, true );
	if ( !aifl.scripted ) {
		return false;
	}
	phase		  = requested;
	phaseStart	  = gameLocal.time;
	phaseEnd	  = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
	previousBlade = false;
	hit			  = false;
	if ( phase == WINDUP || phase == STRIKE || phase == FORCE_CAST ) {
		FaceEnemy( );
	}
	if ( phase == STRIKE || phase == BUTTERFLY ) {
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_DUELIST %s %s origin %s\n", GetName( ), clip,
						  GetPhysics( )->GetOrigin( ).ToString( 2 ) );
	}
	return true;
}

bool idJKXSaberDuelist::StartMove( phase_t requested, const char *pattern ) {
	const idStr clip = va( pattern, attackStyle );
	return StartPhase( requested, clip.c_str( ) );
}

bool idJKXSaberDuelist::CanStrike( const idEntity &target ) const {
	const idVec3 delta			 = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float	 strikeHalfAngle = 30.0f;
	return delta.LengthSqr( ) < Square( combat.meleeRange ) &&
		   idMath::Fabs( idMath::AngleDelta( delta.ToYaw( ), viewAxis[ 0 ].ToYaw( ) ) ) <= strikeHalfAngle &&
		   CanSee( &target, false );
}

void idJKXSaberDuelist::TryAttack( ) {
	idEntity *target = GetEnemy( );
	if ( phase != READY || aifl.scripted || gameLocal.time < spawnArgs.GetInt( "jkx_saber_stagger_until" ) ) {
		return;
	}
	if ( gameLocal.time >= nextAttack && target != NULL && CanStrike( *target ) ) {
		moveIndex		   = gameLocal.random.RandomInt( int( sizeof( moves ) / sizeof( moves[ 0 ] ) ) );
		const int fixedStyle = spawnArgs.GetInt( "jkx_saber_style", "5" );
		// Luke can cycle the three normal Outcast styles. Tavion has a fixed style.
		attackStyle = fixedStyle == 0 ? 1 + gameLocal.random.RandomInt( 3 ) : idMath::ClampInt( 1, 5, fixedStyle );
		const bool riposte = counter;
		counter			   = false;
		if ( riposte ) {
			StartMove( STRIKE, moves[ moveIndex ].attack );
		} else {
			StartMove( WINDUP, moves[ moveIndex ].start );
		}
	}
}

bool idJKXSaberDuelist::TryJKXSaberMeleeParry( idActor &attacker ) {
	if ( phase == SABER_FLIGHT || gameLocal.time < spawnArgs.GetInt( "jkx_force_grip_until" ) ) {
		return false;
	}
	if ( phase == READY && !aifl.scripted && health > 0 && spawnArgs.GetBool( "jkx_saber_active" ) &&
		 spawnArgs.GetBool( "jkx_saber_butterfly", "1" ) && gameLocal.random.RandomInt( 3 ) == 0 &&
		 GetPhysics( )->HasGroundContacts( ) ) {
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
			GetPhysics( )->SetLinearVelocity( idVec3( 0, 0, 225 ) );
			return true;
		}
	}
	if ( !idAI::TryJKXSaberMeleeParry( attacker ) ) {
		return false;
	}
	counter	   = true;
	nextAttack = gameLocal.time;
	return true;
}

bool idJKXSaberDuelist::TryJKXSaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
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
		 gameLocal.time < spawnArgs.GetInt( "jkx_force_grip_until" ) ) {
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
	jkx::PlaySaberEntitySparks( contact, *this, incoming );
	return true;
}

void idJKXSaberDuelist::UpdatePhase( ) {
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
		if ( completed == WINDUP && CanStrike( *target ) && StartMove( STRIKE, moves[ moveIndex ].attack ) ) {
			return;
		}
		if ( completed == STRIKE && StartMove( RECOVER, moves[ moveIndex ].recover ) ) {
			return;
		}
	}
	nextAttack = gameLocal.time + 150;
}

bool idJKXSaberDuelist::ForceTrace( const idActor &target, float range ) const {
	const idVec3 start = GetEyePosition( );
	const idVec3 end   = target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	if ( ( end - start ).LengthSqr( ) > Square( range ) ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, start, end, MASK_SHOT_BOUNDINGBOX, this );
	return trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) == &target;
}

void idJKXSaberDuelist::TryForcePower( ) {
	idEntity *enemy = GetEnemy( );
	if ( phase != READY || aifl.scripted || enemy == NULL || enemy->health <= 0 || enemy->IsHidden( ) ||
		 !enemy->IsType( idActor::Type ) || !IsEnemyVisible( ) ||
		 gameLocal.time < spawnArgs.GetInt( "jkx_npc_force_decision" ) ||
		 gameLocal.time < spawnArgs.GetInt( "jkx_saber_stagger_until" ) || !GetPhysics( )->HasGroundContacts( ) ||
		 enemy->spawnArgs.GetBool( "jkx_force_immune" ) ||
		 enemy->spawnArgs.GetInt( "jkx_force_grip_until" ) > gameLocal.time ) {
		return;
	}
	idActor		&target		= *static_cast<idActor *>( enemy );
	const idVec3 separation = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float	 distance	= separation.Length( );
	if ( idMath::Fabs( separation.z ) > 96.0f ||
		 idMath::Fabs( idMath::AngleDelta( separation.ToYaw( ), viewAxis[ 0 ].ToYaw( ) ) ) > 55.0f ) {
		return;
	}
	const int									  energy = spawnArgs.GetInt( "jkx_force_energy", "100" );
	idStaticList<forcePower_t, FORCE_POWER_COUNT> candidates;
	for ( int i = 0; i < FORCE_POWER_COUNT; ++i ) {
		const forceMove_t &power = forceMoves[ i ];
		if ( spawnArgs.GetInt( power.rankKey ) <= 0 || energy < power.cost || distance < power.minRange ||
			 distance > power.maxRange ) {
			continue;
		}
		if ( i == FORCE_SPEED && gameLocal.time < spawnArgs.GetInt( "jkx_force_speed_until" ) ) {
			continue;
		}
		candidates.Append( static_cast<forcePower_t>( i ) );
	}
	spawnArgs.SetInt( "jkx_npc_force_decision", gameLocal.time + 400 );
	if ( candidates.Num( ) == 0 || !ForceTrace( target, 550.0f ) ) {
		return;
	}
	const forcePower_t power = candidates[ gameLocal.random.RandomInt( candidates.Num( ) ) ];
	if ( StartForcePower( power, target, idMath::ClampInt( 1, 3, spawnArgs.GetInt( forceMoves[ power ].rankKey ) ) ) ) {
		spawnArgs.SetInt( "jkx_npc_force_decision", gameLocal.time + 2100 + gameLocal.random.RandomInt( 1000 ) );
	}
}

bool idJKXSaberDuelist::StartForcePower( forcePower_t power, idActor &target, int rank ) {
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
	spawnArgs.SetInt( "jkx_force_energy", spawnArgs.GetInt( "jkx_force_energy", "100" ) - powerDef.cost );
	spawnArgs.SetInt( "jkx_npc_force_regen", now + 750 );
	if ( channel ) {
		move.fl.allowAnimMove	  = false;
		move.fl.allowPrevAnimMove = false;
		phaseEnd				  = now + ( power == FORCE_GRIP ? 1800 : 850 );
		spawnArgs.SetInt( "jkx_npc_force_channel", power );
		spawnArgs.SetInt( "jkx_npc_force_target", gameLocal.GetSpawnId( &target ) );
		spawnArgs.SetInt( "jkx_npc_force_tick", now );
		spawnArgs.SetInt( "jkx_npc_force_health", health );
		if ( power == FORCE_GRIP ) {
			const idVec3 anchor = target.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 48 );
			target.spawnArgs.SetVector( "jkx_force_grip_goal", anchor );
			target.spawnArgs.SetInt( "jkx_force_grip_owner", gameLocal.GetSpawnId( this ) );
			target.spawnArgs.SetInt( "jkx_force_grip_until", now + 100 );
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
		spawnArgs.SetInt( "jkx_force_speed_until", now + 10000 );
		spawnArgs.SetFloat( "jkx_npc_force_speed_scale", 1.0f + 0.25f * rank );
	} else if ( power == FORCE_SABER_THROW ) {
		spawnArgs.SetVector( "jkx_npc_saber_position", saberStart );
		spawnArgs.SetVector( "jkx_npc_saber_aim", target.GetPhysics( )->GetAbsBounds( ).GetCenter( ) );
		spawnArgs.SetBool( "jkx_npc_saber_return", false );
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

void idJKXSaberDuelist::EndForceChannel( bool playRelease ) {
	jkx::ClearForceArc( forceArcHandle );
	if ( phase != FORCE_CAST ) {
		return;
	}
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "jkx_npc_force_target" ) );
	idEntity  *target = reference.GetEntity( );
	const bool grip	  = spawnArgs.GetInt( "jkx_npc_force_channel" ) == FORCE_GRIP;
	if ( grip && target != NULL &&
		 target->spawnArgs.GetInt( "jkx_force_grip_owner" ) == gameLocal.GetSpawnId( this ) ) {
		target->spawnArgs.Delete( "jkx_force_grip_owner" );
		target->spawnArgs.Delete( "jkx_force_grip_until" );
	}
	spawnArgs.Delete( "jkx_npc_force_target" );
	phase = READY;
	if ( playRelease && !StartPhase( RECOVER, grip ? "BOTH_FORCEGRIP_RELEASE" : "BOTH_FORCELIGHTNING_RELEASE" ) ) {
		ProcessEvent( &AI_ScriptedStop );
	}
}

void idJKXSaberDuelist::UpdateForcePower( ) {
	const int now	 = gameLocal.time;
	const int energy = spawnArgs.GetInt( "jkx_force_energy", "100" );
	if ( phase != FORCE_CAST ) {
		if ( energy < 100 && now >= spawnArgs.GetInt( "jkx_npc_force_regen" ) ) {
			spawnArgs.SetInt( "jkx_force_energy", energy + 1 );
			spawnArgs.SetInt( "jkx_npc_force_regen", now + 100 );
		}
		return;
	}

	idEntityPtr<idActor> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "jkx_npc_force_target" ) );
	idActor	  *target = reference.GetEntity( );
	const bool grip	  = spawnArgs.GetInt( "jkx_npc_force_channel" ) == FORCE_GRIP;
	const int  cost	  = grip ? 3 : 2;
	if ( target == NULL || target->health <= 0 || target->IsHidden( ) || now >= phaseEnd || energy < cost ||
		 health < spawnArgs.GetInt( "jkx_npc_force_health" ) || now < spawnArgs.GetInt( "jkx_force_grip_until" ) ||
		 !ForceTrace( *target, 512.0f ) ) {
		EndForceChannel( true );
		return;
	}
	if ( grip ) {
		target->spawnArgs.SetInt( "jkx_force_grip_until", now + 100 );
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
	if ( now >= spawnArgs.GetInt( "jkx_npc_force_tick" ) ) {
		const idVec3 direction = ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).ToNormal( );
		target->Damage( this, this, direction, grip ? "jkx_damage_force_grip" : "jkx_damage_force_lightning",
						grip ? 1.0f : 2.0f, INVALID_JOINT );
		spawnArgs.SetInt( "jkx_force_energy", energy - cost );
		spawnArgs.SetInt( "jkx_npc_force_tick", now + ( grip ? 500 : 100 ) );
		spawnArgs.SetInt( "jkx_npc_force_regen", now + 750 );
	}
}

void idJKXSaberDuelist::ClearThrownSaber( ) {
	if ( thrownHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( thrownHiltHandle );
		thrownHiltHandle = -1;
	}
}

void idJKXSaberDuelist::UpdateThrownSaber( ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	idVec3			  hand;
	trace_t			  mountedBlade;
	if ( weapon == NULL || !ReadBlade( hand, mountedBlade ) ) {
		ClearThrownSaber( );
		jkx::ClearSaberBlade( bladeHandles );
		phase = READY;
		return;
	}
	idVec3		 position	 = spawnArgs.GetVector( "jkx_npc_saber_position" );
	const bool	 returning	 = spawnArgs.GetBool( "jkx_npc_saber_return" );
	const idVec3 destination = returning ? hand : spawnArgs.GetVector( "jkx_npc_saber_aim" );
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
	position = trace.endpos;
	spawnArgs.SetVector( "jkx_npc_saber_position", position );
	if ( !returning && ( trace.fraction < 1.0f || distance <= stride + 4.0f ) ) {
		spawnArgs.SetBool( "jkx_npc_saber_return", true );
		idEntity *enemy = GetEnemy( );
		if ( trace.fraction < 1.0f && enemy != NULL && gameLocal.GetTraceEntity( trace ) == enemy &&
			 enemy->fl.takedamage ) {
			const bool blocked =
				enemy->IsType( idAI::Type ) && static_cast<idAI *>( enemy )->TryJKXSaberMeleeParry( *this );
			if ( !blocked ) {
				enemy->Damage( this, this, travel, spawnArgs.GetString( "def_saber_damage" ), 1.0f, INVALID_JOINT );
			}
			jkx::PlaySaberEntitySparks( trace, *enemy, travel );
		}
	}
	const idDict  *definition = gameLocal.FindEntityDefDict( "weapon_jkx_saber", false );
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
	PresentBlade( bladeBase, blade.endpos, blade.fraction >= 1.0f );
}

void idJKXSaberDuelist::TryJumpChase( ) {
	idEntity *target = GetEnemy( );
	if ( phase != READY || aifl.scripted || target == NULL || target != rangedThreat.GetEntity( ) ||
		 !IsEnemyVisible( ) || gameLocal.time < nextAttack || !GetPhysics( )->HasGroundContacts( ) ||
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
	if ( rise < 32.0f || rise > 384.0f || distance <= 0.0f || distance >= 550.0f ) {
		return;
	}
	const float gravity = -physics->GetGravity( ).z;
	if ( gravity <= 0.0f ) {
		return;
	}
	nextAttack = gameLocal.time + 450;
	const idVec3 side( -toward.y, toward.x, 0.0f );
	const idVec3 spots[] = { toward * 42.0f, side * 42.0f, side * -42.0f };
	for ( const idVec3 &offset : spots ) {
		const idVec3 spot = goal + offset;
		trace_t		 floor;
		gameLocal.TraceBounds( this, floor, spot + idVec3( 0, 0, 16 ), spot - idVec3( 0, 0, 32 ), physics->GetBounds( ),
							   MASK_MONSTERSOLID, this );
		if ( floor.fraction <= 0.0f || floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ||
			 gameLocal.GetTraceEntity( floor ) == target ) {
			continue;
		}
		const idVec3 landing  = floor.endpos + idVec3( 0, 0, 6.0f );
		const float	 ascent	  = idMath::Sqrt( 2.0f * ( landing.z - origin.z + 112.0f ) / gravity );
		const float	 duration = ascent + idMath::Sqrt( 224.0f / gravity );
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
			return;
		}
	}
}

bool idJKXSaberDuelist::ReadBlade( idVec3 &base, trace_t &trace ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	const idDict	 *def	 = gameLocal.FindEntityDefDict( "weapon_jkx_saber", false );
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

bool idJKXSaberDuelist::sweep_t::operator( )( const idVec3 &base, const idVec3 &tip ) const {
	trace_t trace;
	gameLocal.TracePoint( &owner, trace, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, &owner );
	if ( trace.fraction >= 1.0f ) {
		return true;
	}
	idEntity *enemy = owner.GetEnemy( );
	if ( enemy == NULL || gameLocal.GetTraceEntity( trace ) != enemy || !enemy->fl.takedamage ) {
		return true;
	}
	owner.hit = true;
	if ( enemy->IsType( idAI::Type ) && static_cast<idAI *>( enemy )->TryJKXSaberMeleeParry( owner ) ) {
		jkx::PlaySaberEntitySparks( trace, *enemy, tip - base );
		return false;
	}
	const int previousHealth = enemy->health;
	enemy->Damage( &owner, &owner, ( tip - base ).ToNormal( ), owner.spawnArgs.GetString( "def_saber_damage" ), 1.0f,
				   INVALID_JOINT );
	if ( developer.GetBool( ) && enemy->health < previousHealth ) {
		gameLocal.Printf( "JKX_DUELIST_HIT %s %s %d\n", owner.GetName( ), enemy->GetName( ), enemy->health );
	}
	return false;
}

void idJKXSaberDuelist::PresentBlade( const idVec3 &base, const idVec3 &tip, bool showTip ) {
	const idMaterial *gradient = declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	if ( gradient == NULL || gradient->TestMaterialFlag( MF_DEFAULTED ) || ( tip - base ).LengthSqr( ) < 0.0001f ) {
		jkx::ClearSaberBlade( bladeHandles );
		return;
	}
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer != NULL && showTip ? viewer->GetRenderView( ) : NULL;
	const idVec3		tint   = spawnArgs.GetVector( "jkx_saber_tint", "1 0.25 0.20" );
	jkx::PresentSaberBlade( bladeHandles, entityNumber, 0, base, tip, tint, gradient, view );
}

void idJKXSaberDuelist::UpdateBlade( ) {
	idVec3	base;
	trace_t trace;
	if ( !spawnArgs.GetBool( "jkx_saber_active" ) || !ReadBlade( base, trace ) ) {
		jkx::ClearSaberBlade( bladeHandles );
		previousBlade = false;
		return;
	}
	const idVec3	 &tip	   = trace.endpos;
	PresentBlade( base, tip, trace.fraction >= 1.0f );
	if ( ( phase == STRIKE || phase == BUTTERFLY ) && !hit &&
		 jkx::SaberDamageWindow( gameLocal.time - phaseStart, phaseEnd - phaseStart ) ) {
		sweep_t sweep = { *this };
		jkx::TraceSaberSweep( base, tip, oldBase, oldTip, previousBlade, sweep );
	}
	oldBase		  = base;
	oldTip		  = tip;
	previousBlade = true;
}

void idJKXSaberDuelist::Think( ) {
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
	const idEntity *enemy  = GetEnemy( );
	const bool		active = enemy != NULL && !IsHidden( ) &&
							 ( enemy == rangedThreat.GetEntity( ) ||
							   enemy->GetPhysics( )->GetOrigin( ).z - GetPhysics( )->GetOrigin( ).z < 32.0f );
	if ( active && !spawnArgs.GetBool( "jkx_saber_active" ) ) {
		StartSound( "snd_saber_on", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	spawnArgs.SetBool( "jkx_saber_active", active );
	UpdateForcePower( );
	if ( gameLocal.time < spawnArgs.GetInt( "jkx_force_grip_until" ) ) {
		return;
	}
	UpdatePhase( );
	TryJumpChase( );
	TryForcePower( );
	TryAttack( );
	if ( phase == SABER_FLIGHT ) {
		UpdateThrownSaber( );
	} else {
		UpdateBlade( );
	}
	if ( phase == STRIKE && gameLocal.time < spawnArgs.GetInt( "jkx_saber_stagger_until" ) ) {
		StartMove( RECOVER, moves[ moveIndex ].bounce );
	}
}
