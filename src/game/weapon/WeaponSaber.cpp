#include "../Game_local.h"
#include "../Weapon.h"
#include "SaberOffense.h"
#include "SaberBlade.h"
#include "WeaponSaber.h"

static idCVar saberStyle( "saberStyle", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
						  "JK2 saber stance: 1 fast, 2 medium, 3 strong", 1, 3 );

static idCVar saberColor( "saberColor", "default", CVAR_GAME | CVAR_ARCHIVE,
						  "JK2 blade color: default, blue, green, red, orange, yellow, purple" );

static idVec3 SaberTint( const idPlayer &player ) {
	struct saberColor_t {
		const char *name;
		idVec3		tint;
	};

	static const saberColor_t palette[] = { { "blue", idVec3( 0.20f, 0.50f, 1.0f ) },
											{ "green", idVec3( 0.25f, 1.0f, 0.25f ) },
											{ "red", jkx::SABER_RED_TINT },
											{ "orange", idVec3( 1.0f, 0.40f, 0.09f ) },
											{ "yellow", idVec3( 1.0f, 0.84f, 0.16f ) },
											{ "purple", idVec3( 0.70f, 0.30f, 1.0f ) } };
	const char				 *name		= saberColor.GetString( );
	if ( idStr::Icmp( name, "default" ) == 0 ) {
		name = player.spawnArgs.GetString( "saber_color", "blue" );
	}
	const saberColor_t *color = &palette[ 0 ];
	for ( const saberColor_t &candidate : palette ) {
		if ( idStr::Icmp( name, candidate.name ) == 0 ) {
			color = &candidate;
			break;
		}
	}
	return color->tint;
}

CLASS_DECLARATION( rvWeapon, jkxWeaponSaber )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponSaber )
STATE( "Raise", jkxWeaponSaber::State_Raise )
STATE( "Lower", jkxWeaponSaber::State_Lower )
STATE( "Idle", jkxWeaponSaber::State_Idle )
STATE( "Fire", jkxWeaponSaber::State_Fire )
END_CLASS_STATES

jkxWeaponSaber::~jkxWeaponSaber( ) {
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( false );
	StopSwing( );
}

void jkxWeaponSaber::Spawn( ) {
	SetState( "Raise", 0 );
}

void jkxWeaponSaber::CleanupWeapon( ) {
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( true );
	StopSwing( );
}

void jkxWeaponSaber::Think( ) {
	handMountReady = UpdateHandMount( );
	if ( owner != NULL && owner->GetPhysics( )->HasGroundContacts( ) ) {
		lastGroundTime = gameLocal.time;
		if ( owner->GetPhysics( )->GetLinearVelocity( ).ToVec2( ).LengthSqr( ) <= Square( 16.0f ) ) {
			lastStationaryTime = gameLocal.time;
		}
	}
	if ( ignitionPose != 0 && owner != NULL ) {
		const idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose == NULL || pose->AnimNum( ) != ignitionPose || gameLocal.time >= pose->GetEndTime( ) ) {
			owner->StopSaberAttackPose( ignitionPose );
			ignitionPose = 0;
		}
	}
	if ( owner != NULL && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_GUARD ) {
		const idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose->AnimNum( ) != actorAttack || gameLocal.time >= pose->GetEndTime( ) ) {
			StopSwing( );
		}
	}
	rvWeapon::Think( );
	if ( flight != FLIGHT_HELD ) {
		UpdateThrow( );
	} else {
		PresentBlade( );
	}
	if ( owner != NULL && gameLocal.isNewFrame ) {
		altHeld = ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0;
	}
}

bool jkxWeaponSaber::ToggleSaber( ) {
	if ( flight != FLIGHT_HELD ) {
		ReturnThrow( );
		return true;
	}
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		return false;
	}
	const bool active = !owner->spawnArgs.GetBool( "saber_active", "1" );
	owner->spawnArgs.SetBool( "saber_active", active );
	StopSwing( );
	SetBladeTravel( active );
	if ( !active ) {
		presentation.ClearTrail( );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_TOGGLE active=%d\n", int( active ) );
	}
	return true;
}

bool jkxWeaponSaber::InterceptsMelee( const idVec3 &start, const idVec3 &contact, idVec3 &crossing ) {
	idVec3	base;
	idVec3	tip;
	trace_t solid;
	return flight == FLIGHT_HELD && TraceBlade( base, tip, solid ) &&
		   jkx::SaberIntercepts( start, contact, base, tip, jkx::SaberContactTolerance( ), &crossing );
}

bool jkxWeaponSaber::GuardBolt( ) {
	if ( flight != FLIGHT_HELD || owner == NULL || !owner->spawnArgs.GetBool( "saber_active", "1" ) ||
		 !handMountReady || !IsReady( ) || IsHidden( ) || wfl.disabled || wsfl.lowerWeapon ||
		 CurrentBladeLength( ) < 0.5f || saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE ||
		 swing.IsActive( ) ) {
		return false;
	}
	StartSound( "snd_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

bool jkxWeaponSaber::DeflectBolt( idPlayer &player, const trace_t &impact, const idVec3 &incoming, idVec3 &outgoing ) {
	if ( player.weapon == NULL || !player.weapon->IsType( jkxWeaponSaber::Type ) ||
		 !player.TrySaberGuard( incoming, outgoing ) ) {
		return false;
	}
	jkxWeaponSaber			  *saber  = static_cast<jkxWeaponSaber *>( player.weapon );
	const idVec3			   offset = impact.endpos - player.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const jkx::saberMoveName_t move	  = saber->saberMoves.Reflect( offset, player.viewAngles.ToMat3( )[ 1 ] );
	if ( !saber->StartMove( saber->saberMoves.Clip( move, saber->moveStyle ), jkx::saberMoveData[ move ].blendTime,
							false ) ) {
		return false;
	}
	saber->saberMoves.SetMove( move );
	return true;
}

bool jkxWeaponSaber::PlayGuard( const char *clip, bool broken ) {
	const jkx::saberMoveName_t move = saberMoves.Defense( clip, broken, false );
	if ( move == jkx::LS_NONE || !StartMove( clip, jkx::saberMoveData[ move ].blendTime, false ) ) {
		return false;
	}
	saberMoves.SetMove( move );
	return true;
}

bool jkxWeaponSaber::StartThrow( ) {
	if ( owner == NULL || OffenseRank( ) <= 0 || !handMountReady || !IsReady( ) ||
		 saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE || wfl.disabled || IsHidden( ) ||
		 owner->IsZoomed( ) || gameLocal.inCinematic || owner->spawnArgs.GetBool( "script_unarmed" ) ||
		 owner->spawnArgs.GetBool( "script_player_locked" ) ) {
		return false;
	}
	const int rank			= idMath::ClampInt( 0, 3, owner->spawnArgs.GetInt( "saber_throw" ) );
	const int energy		= owner->spawnArgs.GetInt( "force_energy", "100" );
	const int minimumEnergy = rank == 3 ? 20 : 10;
	idVec3	  base;
	idMat3	  socket;
	if ( rank == 0 || energy < minimumEnergy || !ReadBladeSocket( base, socket ) ) {
		return false;
	}
	trace_t clearance;
	gameLocal.TraceBounds( owner, clearance, base, base, idBounds( vec3_origin ).Expand( 3.0f ), MASK_SOLID, owner );
	if ( clearance.fraction < 1.0f ) {
		return false;
	}
	gameLocal.TracePoint( owner, clearance, owner->GetEyePosition( ), base, MASK_SOLID, owner );
	if ( clearance.fraction < 1.0f ) {
		return false;
	}
	StopSwing( );
	ClearFirstPersonHilt( );
	presentation.ClearTrail( );
	presentation.ClearBladeHalo( );
	presentation.ClearBladeStreak( );
	presentation.ClearBladeLight( );
	if ( ignitionPose != 0 ) {
		owner->StopSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	owner->spawnArgs.SetBool( "saber_active", true );
	SetBladeTravel( true, false );
	owner->spawnArgs.SetInt( "force_energy", energy - 10 );
	owner->spawnArgs.SetInt( "force_regen_at", gameLocal.time + 1000 );
	spawnArgs.SetVector( "throw_position", base );
	spawnArgs.SetVector( "throw_forward", owner->viewAngles.ToForward( ) );
	spawnArgs.SetInt( "throw_rank", rank );
	spawnArgs.SetInt( "throw_started", gameLocal.time );
	spawnArgs.SetInt( "throw_drain", gameLocal.time + 100 );
	spawnArgs.SetInt( "throw_blocked_since", 0 );
	spawnArgs.SetBool( "throw_inflight", true );
	owner->spawnArgs.SetBool( "saber_inflight", true );
	flight		   = FLIGHT_OUTBOUND;
	flightPrevious = false;
	const int pose = owner->GetAnimator( )->GetAnim( "BOTH_SABERPULL" );
	if ( owner->StartSaberAttackPose( pose, 80 ) ) {
		actorAttack = pose;
	}
	StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_THROW rank=%d origin=%s\n", rank, base.ToString( 2 ) );
	}
	return true;
}

void jkxWeaponSaber::ReturnThrow( ) {
	if ( flight == FLIGHT_OUTBOUND ) {
		flight = FLIGHT_RETURNING;
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_PLAYER_SABER_RETURN\n" );
		}
	}
}

void jkxWeaponSaber::ClearThrow( ) {
	if ( flight != FLIGHT_HELD && developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_CLEAR flight=%d status=%d lower=%d disabled=%d\n", int( flight ),
						  int( status ), int( wsfl.lowerWeapon ), int( wfl.disabled ) );
	}
	if ( thrownHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( thrownHiltHandle );
		thrownHiltHandle = -1;
	}
	if ( flight != FLIGHT_HELD ) {
		idAnimatedEntity *hilt = GetWorldModel( );
		if ( hilt != NULL ) {
			hilt->Show( );
		}
		if ( owner != NULL ) {
			owner->spawnArgs.SetBool( "saber_inflight", false );
			if ( actorAttack != 0 ) {
				owner->StopSaberAttackPose( actorAttack );
				actorAttack = 0;
			}
		}
	}
	flight		   = FLIGHT_HELD;
	flightPrevious = false;
	presentation.ClearTrail( );
	spawnArgs.Delete( "throw_inflight" );
}

idVec3 jkxWeaponSaber::ThrowTarget( int rank ) const {
	static const float ranges[] = { 0, 256, 400, 400 };
	const idVec3	   eye		= owner->GetEyePosition( );
	const idVec3	   forward	= rank == 1 ? spawnArgs.GetVector( "throw_forward" ) : owner->viewAngles.ToForward( );
	idVec3		 goal	 = eye + forward * ranges[ rank ];
	if ( rank != 3 ) {
		return goal;
	}
	const idVec3 position  = spawnArgs.GetVector( "throw_position" );
	float		 bestScore = 0.0f;
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( !entity->IsType( idActor::Type ) || entity == owner || entity->health <= 0 || entity->IsHidden( ) ||
			 entity->fl.notarget || static_cast<idActor *>( entity )->team == owner->team ) {
			continue;
		}
		const idVec3 center	   = entity->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		idVec3		 direction = center - eye;
		const float	 distance  = direction.Normalize( );
		const float	 score	   = direction * forward - distance / 1600.0f;
		if ( distance > ranges[ rank ] || ( center - position ).LengthSqr( ) > Square( 400.0f ) ||
			 direction * forward < 0.3f || score <= bestScore ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( owner, trace, eye, center, MASK_SHOT_BOUNDINGBOX, owner );
		if ( trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != entity ) {
			continue;
		}
		bestScore = score;
		goal	  = center;
	}
	return goal;
}

bool jkxWeaponSaber::ThrowContact( const trace_t &trace, const idVec3 &start, const idVec3 &direction ) {
	idEntity *target = gameLocal.GetTraceEntity( trace );
	if ( target == NULL || target == owner || !target->fl.takedamage ) {
		return false;
	}
	const idStr key = va( "throw_hit_%d", owner->entityNumber );
	if ( gameLocal.time < target->spawnArgs.GetInt( key ) ) {
		return false;
	}
	target->spawnArgs.SetInt( key, gameLocal.time + 300 );
	const bool blocked = jkx::TryBladeParry( *target, *owner, start, trace.endpos );
	if ( !blocked ) {
		target->Damage( owner, owner, direction, "damage_saber_2", 1.0f, INVALID_JOINT );
	}
	if ( !blocked ) {
		jkx::PlaySaberEntitySparks( trace, *target, direction );
	}
	StartSound( blocked ? "snd_block" : "snd_hit", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_THROW_HIT %s blocked=%d health=%d\n", target->GetName( ), int( blocked ),
						  target->health );
	}
	return blocked;
}

bool jkxWeaponSaber::flightSweep_t::operator( )( const idVec3 &base, const idVec3 &tip ) const {
	trace_t contact;
	gameLocal.TracePoint( weapon.owner, contact, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, weapon.owner );
	if ( contact.fraction < 1.0f && weapon.ThrowContact( contact, base, ( tip - base ).ToNormal( ) ) ) {
		weapon.ReturnThrow( );
	}
	return true;
}

void jkxWeaponSaber::UpdateThrow( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	if ( owner == NULL || owner->health <= 0 || wsfl.lowerWeapon || wfl.disabled || status == WP_HOLSTERED ||
		 gameLocal.inCinematic || owner->GetPrivateCameraView( ) != NULL ) {
		ClearThrow( );
		presentation.Clear( );
		return;
	}
	idVec3			  hand;
	idMat3			  socket;
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( hilt == NULL || !ReadBladeSocket( hand, socket ) ) {
		ClearThrow( );
		return;
	}
	const int  rank = spawnArgs.GetInt( "throw_rank", "1" );
	const int  age	= gameLocal.time - spawnArgs.GetInt( "throw_started" );
	const bool held = ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0;
	if ( ( !held && age >= 1000 ) || ( rank < 3 && age >= 3000 ) ) {
		ReturnThrow( );
	}
	if ( rank == 3 && flight == FLIGHT_OUTBOUND && gameLocal.time >= spawnArgs.GetInt( "throw_drain" ) ) {
		const int energy = owner->spawnArgs.GetInt( "force_energy", "100" );
		if ( energy <= 0 ) {
			ReturnThrow( );
		} else {
			owner->spawnArgs.SetInt( "force_energy", energy - 1 );
			owner->spawnArgs.SetInt( "force_regen_at", gameLocal.time + 1000 );
			spawnArgs.SetInt( "throw_drain", gameLocal.time + 100 );
		}
	}
	idVec3		 position  = spawnArgs.GetVector( "throw_position" );
	const bool	 returning = flight == FLIGHT_RETURNING;
	const idVec3 goal	   = returning ? hand : ThrowTarget( rank );
	idVec3		 direction = goal - position;
	const float	 distance  = direction.Normalize( );
	const float	 step	   = 500.0f * MS2SEC( gameLocal.msec );
	if ( returning && distance <= 16.0f ) {
		trace_t catchTrace;
		gameLocal.TracePoint( owner, catchTrace, position, hand, MASK_SOLID, owner );
		if ( catchTrace.fraction >= 1.0f ) {
			ClearThrow( );
			nextAttackTime = gameLocal.time + 200;
			if ( developer.GetBool( ) ) {
				gameLocal.Printf( "JKX_PLAYER_SABER_CATCH\n" );
			}
			return;
		}
	}
	trace_t trace;
	gameLocal.TraceBounds( owner, trace, position, position + direction * Min( distance, step ),
						   idBounds( vec3_origin ).Expand( 3.0f ), returning ? MASK_SOLID : MASK_SHOT_BOUNDINGBOX,
						   owner );
	const idVec3 sweepStart = position;
	position = trace.endpos;
	if ( trace.fraction < 1.0f ) {
		ThrowContact( trace, sweepStart, direction );
		ReturnThrow( );
		if ( trace.c.normal.LengthSqr( ) > 0.5f ) {
			position += trace.c.normal * CM_CLIP_EPSILON;
		}
	}
	if ( rank == 1 && !returning && ( position - hand ).LengthSqr( ) >= Square( 256.0f ) ) {
		ReturnThrow( );
	}
	spawnArgs.SetVector( "throw_position", position );
	const idDict  *definition = gameLocal.FindEntityDefDict( "weapon_saber", false );
	renderEntity_t model;
	idVec3		   base;
	idMat3		   axis;
	const float	   spin[] = { 0.0f, 600.0f, 800.0f, 1200.0f };
	if ( definition == NULL ||
		 !jkx::SaberFlightModel( *hilt, *definition, position, MS2SEC( age ) * spin[ rank ], model, base, axis ) ) {
		ClearThrow( );
		return;
	}
	hilt->Hide( );
	ClearFirstPersonHilt( );
	model.entityNum = owner->entityNumber;
	if ( thrownHiltHandle == -1 ) {
		thrownHiltHandle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( thrownHiltHandle, &model );
	}
	const idVec3 end = base - axis[ 0 ] * jkx::SABER_BLADE_LENGTH;
	trace_t		 blade;
	gameLocal.TracePoint( owner, blade, base, end, MASK_SOLID, owner );
	const idVec3	  tint	   = SaberTint( *owner );
	presentation.PresentScorch( *owner, blade, ( blade.endpos - base ).LengthSqr( ) > 0.0001f );
	presentation.Present( *owner, base, blade.endpos, tint, 1.0f, 0, owner->GetRenderView( ), blade.fraction >= 1.0f,
						  true, true );
	flightSweep_t sweep = { *this };
	jkx::TraceSaberSweep( base, blade.endpos, flightOldBase, flightOldTip, flightPrevious, sweep );
	flightOldBase  = base;
	flightOldTip   = blade.endpos;
	flightPrevious = true;
}

void jkxWeaponSaber::StopSwing( ) {
	swing.Cancel( );
	if ( actorAttack != 0 && owner != NULL ) {
		owner->StopSaberAttackPose( actorAttack );
	}
	actorAttack = 0;
	saberMoves.SetMove( jkx::LS_READY );
	attackFullBody = false;
}

void jkxWeaponSaber::SaveEquipped( const idPlayer &player, idSaveGame *savefile ) {
	const bool equipped = player.weapon != NULL && player.weapon->IsType( jkxWeaponSaber::Type );
	savefile->WriteBool( equipped );
	if ( equipped ) {
		static_cast<const jkxWeaponSaber *>( player.weapon )->Save( savefile );
	}
}

void jkxWeaponSaber::RestoreEquipped( idPlayer &player, idRestoreGame *savefile ) {
	bool equipped;
	savefile->ReadBool( equipped );
	if ( !equipped ) {
		return;
	}
	const int slot = player.GetCurrentWeapon( );
	if ( slot < 0 || slot >= MAX_WEAPONS ) {
		savefile->Error( "Invalid saved saber slot %d", slot );
		return;
	}
	player.weaponDef = player.GetWeaponDef( slot );
	if ( player.weaponDef == NULL ||
		 idStr::Icmp( player.weaponDef->dict.GetString( "weaponclass" ), jkxWeaponSaber::Type->classname ) != 0 ) {
		savefile->Error( "Missing equipped saber definition for slot %d", slot );
		return;
	}
	jkxWeaponSaber *saber = static_cast<jkxWeaponSaber *>( jkxWeaponSaber::Type->CreateInstance( ) );
	player.weapon		  = saber;
	saber->Restore( savefile );
}

void jkxWeaponSaber::BindRestoredModels( idPlayer &player ) {
	// Both model entities and the actor animator have now decoded their saved state.
	const weaponStatus_t	 savedStatus = status;
	const weaponStateFlags_s savedInput	 = wsfl;
	const idDict			 flightArgs	 = spawnArgs;
	Init( &player, player.weaponDef, player.GetCurrentWeapon( ), isStrogg );
	spawnArgs.Copy( flightArgs );
	rvWeapon::Spawn( );
	status = savedStatus;
	wsfl   = savedInput;
}

void jkxWeaponSaber::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( int( flight ) );
	savefile->WriteBool( altHeld );
	savefile->WriteInt( ignitionPose );
	savefile->WriteBool( bladeAudible );
	swing.Save( *savefile );
	savefile->WriteInt( nextAttackTime );
	savefile->WriteInt( travelStart );
	savefile->WriteInt( travelDuration );
	savefile->WriteFloat( travelLength );
	savefile->WriteBool( bladeExtending );
	saberMoves.Save( savefile );
	savefile->WriteInt( moveStyle );
	savefile->WriteInt( lastGroundTime );
	savefile->WriteInt( lastStationaryTime );
	savefile->WriteBool( attackFullBody );
	savefile->WriteInt( actorAttack );
	savefile->WriteInt( status );
	savefile->WriteBool( isStrogg );
	savefile->WriteBool( wsfl.attack );
	savefile->WriteBool( wsfl.raiseWeapon );
	savefile->WriteBool( wsfl.lowerWeapon );
	stateThread.Save( savefile );
	savefile->WriteBool( flightPrevious );
	savefile->WriteVec3( flightOldBase );
	savefile->WriteVec3( flightOldTip );
	savefile->WriteInt( nextContactTime );
	if ( flight != FLIGHT_HELD ) {
		idDict			  flightArgs;
		const idKeyValue *key = NULL;
		while ( ( key = spawnArgs.MatchPrefix( "throw_", key ) ) != NULL ) {
			flightArgs.Set( key->GetKey( ), key->GetValue( ) );
		}
		savefile->WriteDict( &flightArgs );
	}
}

void jkxWeaponSaber::Restore( idRestoreGame *savefile ) {
	int savedFlight;
	savefile->ReadInt( savedFlight );
	savefile->ReadBool( altHeld );
	if ( savedFlight < FLIGHT_HELD || savedFlight > FLIGHT_RETURNING ) {
		savefile->Error( "Invalid saved JKX saber flight state" );
		return;
	}
	flight = static_cast<flight_t>( savedFlight );
	savefile->ReadInt( ignitionPose );
	savefile->ReadBool( bladeAudible );
	swing.Restore( *savefile );
	savefile->ReadInt( nextAttackTime );
	savefile->ReadInt( travelStart );
	savefile->ReadInt( travelDuration );
	savefile->ReadFloat( travelLength );
	savefile->ReadBool( bladeExtending );
	saberMoves.Restore( savefile );
	savefile->ReadInt( moveStyle );
	savefile->ReadInt( lastGroundTime );
	savefile->ReadInt( lastStationaryTime );
	savefile->ReadBool( attackFullBody );
	if ( moveStyle < 1 || moveStyle > 3 || travelDuration < 1 || travelDuration > 1000 ||
		 !( travelLength >= 0 && travelLength <= jkx::SABER_BLADE_LENGTH ) ) {
		savefile->Error( "Invalid saved JKX saber state" );
		return;
	}
	savefile->ReadInt( actorAttack );
	int savedStatus;
	savefile->ReadInt( savedStatus );
	savefile->ReadBool( isStrogg );
	if ( savedStatus < WP_READY || savedStatus > WP_FLASHLIGHT ) {
		savefile->Error( "Invalid saved saber status %d", savedStatus );
		return;
	}
	status = static_cast<weaponStatus_t>( savedStatus );
	bool held;
	savefile->ReadBool( held );
	wsfl.attack = held;
	savefile->ReadBool( held );
	wsfl.raiseWeapon = held;
	savefile->ReadBool( held );
	wsfl.lowerWeapon = held;
	stateThread.Restore( savefile, this );
	savefile->ReadBool( flightPrevious );
	savefile->ReadVec3( flightOldBase );
	savefile->ReadVec3( flightOldTip );
	savefile->ReadInt( nextContactTime );
	if ( flight != FLIGHT_HELD ) {
		savefile->ReadDict( &spawnArgs );
	}
}

float jkxWeaponSaber::CurrentBladeLength( ) const {
	return jkx::SaberBladeLengthAt( travelLength, bladeExtending, gameLocal.time - travelStart, travelDuration );
}

void jkxWeaponSaber::SetBladeTravel( bool extend, bool playPose ) {
	if ( extend == bladeExtending ) {
		return;
	}
	travelLength   = CurrentBladeLength( );
	travelStart	   = gameLocal.time;
	travelDuration = pm_thirdPerson.GetBool( ) ? 1000 : ( extend ? 600 : 300 );
	bladeExtending = extend;
	if ( owner != NULL && spawnArgs.GetBool( "saber_player_directional" ) ) {
		if ( ignitionPose != 0 ) {
			owner->StopSaberAttackPose( ignitionPose );
			ignitionPose = 0;
		}
		if ( playPose ) {
			const int pose = owner->GetAnimator( )->GetAnim( extend ? "BOTH_STAND1TO2" : "BOTH_STAND2TO1" );
			if ( owner->StartSaberAttackPose( pose, 80 ) ) {
				ignitionPose = pose;
			}
		}
	}
	if ( extend ) {
		StartSound( "snd_on", SND_CHANNEL_WEAPON, 0, false, NULL );
		StartSound( "snd_hum", SND_CHANNEL_BODY3, 0, false, NULL );
		bladeAudible = true;
	} else {
		StopSound( SND_CHANNEL_BODY3, false );
		StartSound( "snd_off", SND_CHANNEL_WEAPON, 0, false, NULL );
		bladeAudible = false;
	}
}

void jkxWeaponSaber::ClearBlade( bool playOff ) {
	bladeExtending = false;
	travelLength   = 0.0f;
	presentation.Clear( );
	if ( bladeAudible ) {
		StopSound( SND_CHANNEL_BODY3, false );
		if ( playOff ) {
			StartSound( "snd_off", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
	}
	bladeAudible = false;
	if ( ignitionPose != 0 && owner != NULL ) {
		owner->StopSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	if ( owner != NULL ) {
		owner->spawnArgs.SetBool( "saber_rendered", false );
	}
}

void jkxWeaponSaber::ClearFirstPersonHilt( ) {
	if ( firstPersonHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( firstPersonHiltHandle );
		firstPersonHiltHandle = -1;
		presentation.ClearTrail( );
	}
}

bool jkxWeaponSaber::PresentFirstPersonHilt( idVec3 &base, idMat3 &socket ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( owner != gameLocal.GetLocalPlayer( ) || pm_thirdPerson.GetBool( ) || owner->spectating ||
		 gameLocal.inCinematic || owner->GetPrivateCameraView( ) != NULL || hilt == NULL ) {
		ClearFirstPersonHilt( );
		return false;
	}
	const renderEntity_t &source = *hilt->GetRenderEntity( );
	if ( source.hModel == NULL ) {
		ClearFirstPersonHilt( );
		return false;
	}

	// Outcast's first-person saber follows the animated character hand.
	// Keep that world pose while allowing its hilt in the local camera view.
	renderEntity_t overlay			= source;
	overlay.allowSurfaceInViewID	= owner->entityNumber + 1;
	overlay.suppressSurfaceInViewID = 0;
	overlay.weaponDepthHackInViewID = overlay.allowSurfaceInViewID;
	overlay.noShadow				= true;
	overlay.callback				= NULL;
	overlay.callbackData			= NULL;
	if ( firstPersonHiltHandle == -1 ) {
		presentation.ClearTrail( );
		firstPersonHiltHandle = gameRenderWorld->AddEntityDef( &overlay );
	} else {
		gameRenderWorld->UpdateEntityDef( firstPersonHiltHandle, &overlay );
	}
	return true;
}

void jkxWeaponSaber::PresentBlade( ) {
	idVec3 base;
	idMat3 socket;
	if ( !spawnArgs.GetBool( "saber_native_presentation" ) || owner == NULL || owner->health <= 0 ||
		 gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 || status == WP_HOLSTERED ||
		 wsfl.lowerWeapon || IsHidden( ) || !ReadBladeSocket( base, socket ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}

	const idVec3	  tint			= SaberTint( *owner );
	const idMaterial *gradient		= declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	if ( gradient == NULL || gradient->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}
	const bool firstSubmission = !presentation.IsVisible( );
	SetBladeTravel( owner->spawnArgs.GetBool( "saber_active", "1" ) );
	const float length		= CurrentBladeLength( );
	idVec3		displayBase = base;
	const bool	firstPerson = PresentFirstPersonHilt( displayBase, socket );
	if ( length <= 0.0f && !bladeExtending ) {
		ClearBlade( false );
		return;
	}
	trace_t solid;
	idVec3	tip;
	if ( !TraceBlade( base, tip, solid ) ) {
		presentation.ClearTrail( );
		presentation.ClearBladeHalo( );
		presentation.ClearBladeStreak( );
		return;
	}
	if ( gameLocal.isNewFrame ) {
		presentation.PresentScorch( *owner, solid, bladeExtending && ( tip - base ).LengthSqr( ) > 0.0001f );
	}
	if ( bladeExtending && length > 0.0f && gameLocal.isNewFrame ) {
		PresentContact( base, tip, solid,
						saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
							saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL );
	}
	saberMoves.TracePose( *owner, base, tip );
	owner->spawnArgs.SetVector( "saber_base", base );
	owner->spawnArgs.SetVector( "saber_tip", tip );
	owner->spawnArgs.SetFloat( "saber_length", ( tip - base ).Length( ) );
	if ( firstPerson ) {
		const float exposed = ( tip - base ).Length( );
		base				= displayBase;
		trace_t clearance;
		gameLocal.TracePoint( owner, clearance, owner->firstPersonViewOrigin, base, MASK_SOLID, owner );
		if ( clearance.fraction < 1.0f ) {
			tip = base;
		} else {
			gameLocal.TracePoint( owner, solid, base, base - socket[ 0 ] * exposed, MASK_SOLID, owner );
			tip = solid.endpos;
		}
	}
	const int viewID = firstPerson ? owner->entityNumber + 1 : 0;
	if ( ( tip - base ).LengthSqr( ) < 0.0001f ) {
		// The ignition's first frame is zero length. Keep its sound/timing,
		// and submit only after a nondegenerate segment exists.
		owner->spawnArgs.SetBool( "saber_rendered", false );
		presentation.Clear( );
		return;
	}
	const bool extras = !owner->spectating && !gameLocal.inCinematic && owner->GetPrivateCameraView( ) == NULL;
	presentation.Present( *owner, base, tip, tint, length / jkx::SABER_BLADE_LENGTH, viewID, owner->GetRenderView( ),
						  solid.fraction >= 1.0f,
						  bladeExtending && saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE &&
							  saberMoves.Phase( ) != jkxSaberMoveController::PHASE_START,
						  extras );
	owner->spawnArgs.SetBool( "saber_rendered", true );
	if ( cvarSystem->GetCVarBool( "developer" ) && firstSubmission ) {
		gameLocal.Printf( "JKX_SABER_PRESENTATION active=1 glow=%d core=%d length=%.4f\n",
						  presentation.BladeHandle( 0 ), presentation.BladeHandle( 2 ),
						  double( ( tip - base ).Length( ) ) );
	}
}

bool jkxWeaponSaber::ReadAttackingBlade( idVec3 &base, idVec3 &tip ) {
	trace_t trace;
	return flight == FLIGHT_HELD &&
		   ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_START ||
			 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
			 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL ||
			 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_TRANSITION ) &&
		   TraceBlade( base, tip, trace );
}

bool jkxWeaponSaber::TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace ) {
	idMat3 axis;
	if ( !ReadBladeSocket( base, axis ) ) {
		return false;
	}
	trace_t hilt;
	gameLocal.TracePoint( owner, hilt, owner->GetPhysics( )->GetAbsBounds( ).GetCenter( ), base, MASK_SOLID, owner );
	if ( hilt.fraction < 1.0f ) {
		// Still report the contact, while collapsing the exposed blade to the hilt.
		trace = hilt;
		tip	  = base;
		return true;
	}
	const idVec3 extended = base - axis[ 0 ] * CurrentBladeLength( );
	gameLocal.TracePoint( owner, trace, base, extended, MASK_SOLID, owner );
	tip = trace.endpos;
	return true;
}


void jkxWeaponSaber::PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &solid, bool striking ) {
	if ( gameLocal.time < nextContactTime ) {
		return;
	}
	trace_t contact;
	gameLocal.TracePoint( owner, contact, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, owner );
	if ( contact.fraction >= 1.0f && solid.fraction >= 1.0f ) {
		return;
	}
	nextContactTime	   = gameLocal.time + ( striking ? 95 : 150 );
	const trace_t &hit = contact.fraction < 1.0f ? contact : solid;
	idEntity	  *hitEntity =
		hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD ? gameLocal.entities[ hit.c.entityNum ] : NULL;
	const bool	  actor		  = hitEntity != NULL && hitEntity->IsType( idActor::Type );
	const bool	  worldImpact = !actor && ( hitEntity == NULL || !hitEntity->fl.takedamage );
	if ( hitEntity != NULL ) {
		// Damageable targets in a swing emit from the swept hit, including hits between poses.
		if ( !swing.IsActive( ) || !hitEntity->fl.takedamage || contact.fraction >= 1.0f ) {
			jkx::PlaySaberEntitySparks( hit, *hitEntity, tip - base );
		}
	} else {
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/saber_contact", false );
		gameLocal.PlayEffect( effect, hit.c.point, hit.c.normal.ToMat3( ) );
	}
	const idSoundShader *sound = declManager->FindSound( worldImpact ? "saberhitwall" : "saberhit", false );
	idAnimatedEntity	*hilt  = GetWorldModel( );
	if ( hilt == NULL || sound == NULL || sound->GetState( ) == DS_DEFAULTED ) {
		StartSound( "snd_block", SND_CHANNEL_BODY2, 0, false, NULL );
	} else {
		hilt->StartSoundShader( sound, SND_CHANNEL_BODY2, 0, false, NULL );
	}
}

int jkxWeaponSaber::OffenseRank( ) const {
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		return 0;
	}
	return owner->spawnArgs.GetInt( "saber_offense" );
}

bool jkxWeaponSaber::UpdateHandMount( ) {
	if ( !spawnArgs.FindKey( "saber_player_attack" ) ) {
		return true; // The isolated hilt animation fixture uses its SDK mount.
	}
	idAnimatedEntity *hilt = GetWorldModel( );
	idVec3			  handOrigin;
	idMat3			  handAxis;
	if ( hilt == NULL || hilt->GetBindMaster( ) != owner || hilt->GetBindJoint( ) == INVALID_JOINT ||
		 !spawnArgs.GetVector( "saber_hand_origin", NULL, handOrigin ) ||
		 !spawnArgs.GetMatrix( "saber_hand_axis", NULL, handAxis ) ) {
		return false;
	}
	// The retail JK2 hilt's *parent is identity. These are the converted
	// *r_hand coordinates relative to the native joint_attach bone.
	hilt->GetPhysics( )->SetOrigin( handOrigin );
	hilt->GetPhysics( )->SetAxis( handAxis );
	hilt->UpdateVisuals( );
	return true;
}

bool jkxWeaponSaber::ReadBladeSocket( idVec3 &origin, idMat3 &axis ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( !handMountReady || hilt == NULL || hilt->GetBindMaster( ) != owner ||
		 ( hilt->IsHidden( ) && flight == FLIGHT_HELD ) || worldAnimator == NULL ) {
		return false;
	}
	const char		   *socket = spawnArgs.GetString( "saber_flash_joint" );
	const jointHandle_t joint  = worldAnimator->GetJointHandle( socket );
	if ( joint == INVALID_JOINT || !GetGlobalJointTransform( false, joint, origin, axis ) ) {
		return false;
	}
	idVec3 tagOrigin;
	idMat3 tagAxis;
	if ( !spawnArgs.GetVector( "saber_flash_origin", NULL, tagOrigin ) ||
		 !spawnArgs.GetMatrix( "saber_flash_axis", NULL, tagAxis ) ) {
		return false;
	}
	origin += tagOrigin * axis;
	axis = tagAxis * axis;
	return true;
}

stateResult_t jkxWeaponSaber::State_Raise( const stateParms_t &parms ) {
	SetStatus( WP_RISING );
	SetState( "Idle", parms.blendFrames );
	return SRESULT_DONE;
}

stateResult_t jkxWeaponSaber::State_Lower( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		StopSwing( );
		SetStatus( WP_LOWERING );
		SetStatus( WP_HOLSTERED );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponSaber::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		if ( viewAnimator != NULL && viewAnimator->GetAnim( "idle" ) != 0 ) {
			viewAnimator->CycleAnim( ANIMCHANNEL_ALL, viewAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		if ( worldAnimator != NULL && worldAnimator->GetAnim( "idle" ) != 0 ) {
			worldAnimator->CycleAnim( ANIMCHANNEL_ALL, worldAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( flight != FLIGHT_HELD ) {
		return SRESULT_WAIT;
	}
	if ( owner != NULL && ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0 && !altHeld && StartThrow( ) ) {
		return SRESULT_WAIT;
	}
	if ( !wsfl.attack || !jkx::SaberOffenseSupported( OffenseRank( ) ) || !handMountReady || IsHidden( ) ||
		 wfl.disabled || gameLocal.time < nextAttackTime ||
		 gameLocal.time < owner->spawnArgs.GetInt( "saber_stagger_until" ) ||
		 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_GUARD ) {
		return SRESULT_WAIT;
	}
	if ( !owner->spawnArgs.GetBool( "saber_active", "1" ) ) {
		// Outcast ignites during the attack, so its windup owns the torso.
		owner->spawnArgs.SetBool( "saber_active", true );
		SetBladeTravel( true, false );
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_SABER_ATTACK_IGNITION\n" );
		}
	} else if ( ignitionPose != 0 ) {
		return SRESULT_WAIT;
	}
	SetState( "Fire", 0 );
	return SRESULT_DONE;
}

stateResult_t jkxWeaponSaber::State_Fire( const stateParms_t &parms ) {
	if ( wsfl.lowerWeapon ) {
		StopSwing( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( spawnArgs.GetBool( "saber_player_directional" ) ) {
		return AdvancePlayerAttack( );
	}
	const int rank = OffenseRank( );
	idVec3	  origin;
	idMat3	  axis;
	if ( !jkx::SaberOffenseSupported( rank ) || !owner->spawnArgs.GetBool( "saber_active", "1" ) ||
		 !ReadBladeSocket( origin, axis ) ) {
		StopSwing( );
		// Wait for release after a missing asset so held attack cannot churn states.
		if ( wsfl.attack ) {
			return SRESULT_WAIT;
		}
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const bool	authored	   = spawnArgs.FindKey( "saber_player_attack" ) != NULL;
	const char *damage		   = spawnArgs.GetString( "def_damage" );
	idAnimator *attackAnimator = authored ? owner->GetAnimator( ) : worldAnimator;
	const int	attackChannel  = authored ? ANIMCHANNEL_TORSO : ANIMCHANNEL_ALL;
	if ( parms.stage == 0 ) {
		const char *clip	 = authored ? spawnArgs.GetString( "saber_player_attack" ) : "attack";
		const int	attack	 = attackAnimator != NULL ? attackAnimator->GetAnim( clip ) : 0;
		const int	duration = attack != 0 ? attackAnimator->AnimLength( attack ) : 0;
		if ( !wsfl.attack || damage[ 0 ] == '\0' || !swing.Begin( rank, gameLocal.time, duration ) ||
			 ( authored && !owner->StartSaberAttackPose( attack ) ) ) {
			StopSwing( );
			if ( wsfl.attack ) {
				return SRESULT_WAIT;
			}
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		if ( authored ) {
			actorAttack = attack;
		} else {
			worldAnimator->PlayAnim( attackChannel, attack, gameLocal.time, 0 );
			const int viewAttack = viewAnimator != NULL ? viewAnimator->GetAnim( "attack" ) : 0;
			if ( viewAttack != 0 ) {
				viewAnimator->PlayAnim( ANIMCHANNEL_ALL, viewAttack, gameLocal.time, 0 );
			}
		}
		nextAttackTime = gameLocal.time + duration + jkx::SABER_RECOVERY_MSEC;
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
		return SRESULT_STAGE( 1 );
	}
	const idAnimBlend *animation = attackAnimator != NULL ? attackAnimator->CurrentAnim( attackChannel ) : NULL;
	if ( animation == NULL || gameLocal.time >= animation->GetEndTime( ) ||
		 ( authored && animation->AnimNum( ) != actorAttack ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const idVec3 tip = origin - axis[ 0 ] * jkx::SABER_BLADE_LENGTH;
	swing.Sample( *owner, rank, origin, tip, damage, 1.0f, true, 1 );
	if ( !swing.IsActive( ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

const char *jkxWeaponSaber::SelectSpecial( int style, idVec3 &velocity ) const {
	velocity.Zero( );
	if ( !pm_thirdPerson.GetBool( ) || owner->usercmd.rightmove != 0 ) {
		return NULL;
	}
	idVec3 eye;
	idMat3 view;
	owner->GetViewPos( eye, view );
	idVec3 forward = view[ 0 ];
	forward.z	   = 0.0f;
	forward.Normalize( );
	const int  move	  = owner->usercmd.forwardmove;
	const bool crouch = owner->IsCrouching( ) || owner->usercmd.upmove < 0;
	trace_t	   trace;
	if ( move < 0 ) {
		gameLocal.TracePoint( owner, trace, eye - idVec3( 0, 0, 24 ), eye - idVec3( 0, 0, 24 ) - forward * 128.0f,
							  MASK_SHOT_RENDERMODEL | CONTENTS_BODY, owner );
		if ( trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD ) {
			idEntity *target = gameLocal.entities[ trace.c.entityNum ];
			if ( target != NULL && target->IsType( idAI::Type ) && target->health > 0 &&
				 static_cast<idAI *>( target )->ReactionTo( owner ) != ATTACK_IGNORE ) {
				return style == 1 ? ( crouch ? NULL : "BOTH_A2_STABBACK1" )
								  : ( crouch ? "BOTH_CROUCHATTACKBACK1" : "BOTH_ATTACK_BACK" );
			}
		}
		return NULL;
	}
	if ( move <= 0 ) {
		return NULL;
	}
	const idPhysics *physics = owner->GetPhysics( );
	const idVec3	 current = physics->GetLinearVelocity( );
	if ( style == 1 && crouch && physics->HasGroundContacts( ) && gameLocal.time - lastStationaryTime <= 500 ) {
		velocity   = forward * 150.0f;
		velocity.z = 50.0f;
		return "BOTH_LUNGE2_B__T_";
	}
	if ( owner->spawnArgs.GetInt( "force_jump_level" ) < 2 || crouch ||
		 ( owner->usercmd.upmove <= 0 && current.z <= 0 ) || gameLocal.time - lastGroundTime > 500 ) {
		return NULL;
	}
	if ( style == 3 && saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE && owner->usercmd.upmove > 0 &&
		 gameLocal.time - lastGroundTime <= USERCMD_MSEC && gameLocal.time - lastStationaryTime <= 500 ) {
		velocity   = forward * 200.0f;
		velocity.z = 180.0f;
		return "BOTH_FORCELEAP2_T__B_";
	}
	if ( style != 2 ) {
		return NULL;
	}
	const idVec3 start = physics->GetAbsBounds( ).GetCenter( );
	gameLocal.TracePoint( owner, trace, start, start + forward * 100.0f, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, owner );
	if ( trace.fraction >= 1.0f || trace.c.entityNum < 0 || trace.c.entityNum >= ENTITYNUM_WORLD ) {
		return NULL;
	}
	idEntity *target = gameLocal.entities[ trace.c.entityNum ];
	if ( target == NULL || !target->IsType( idAI::Type ) || target->health <= 0 ||
		 static_cast<idAI *>( target )->ReactionTo( owner ) == ATTACK_IGNORE ) {
		return NULL;
	}
	const idBounds targetBounds = target->GetPhysics( )->GetAbsBounds( );
	if ( ( targetBounds[ 1 ].z - targetBounds[ 0 ].z ) < 24 ) {
		return NULL;
	}
	trace_t overhead;
	gameLocal.TracePoint( owner, overhead, eye, eye + idVec3( 0, 0, 48 ), MASK_SOLID, owner );
	if ( overhead.fraction < 1.0f ) {
		return NULL;
	}
	return jkx::FlipOverAttack( *owner, *target, forward, velocity );
}

bool jkxWeaponSaber::StartSpecial( const char *clip, const idVec3 &velocity, int rank ) {
	const jkx::saberMoveName_t move = saberMoves.Special( clip );
	if ( move == jkx::LS_NONE || !StartMove( clip, jkx::saberMoveData[ move ].blendTime, true ) ) {
		return false;
	}
	saberMoves.SetMove( move );
	swing.Cancel( );
	if ( velocity.LengthSqr( ) > 0.0f ) {
		owner->GetPhysics( )->SetLinearVelocity( velocity );
	}
	swing.Begin( rank, gameLocal.time, owner->GetAnimator( )->AnimLength( actorAttack ) );
	StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

bool jkxWeaponSaber::StartMove( const char *clip, int blendMsec, bool fullBody ) {
	idAnimator *animator = owner->GetAnimator( );
	const int	anim	 = animator->GetAnim( clip );
	if ( anim == 0 || animator->AnimLength( anim ) <= 0 ||
		 !owner->StartSaberAttackPose( anim, blendMsec, fullBody, actorAttack ) ) {
		gameLocal.Warning( "JKX saber cannot play %s", clip );
		return false;
	}
	actorAttack = anim;
	attackFullBody = fullBody;

	return true;
}

stateResult_t jkxWeaponSaber::AdvancePlayerAttack( ) {
	const int rank = OffenseRank( );
	if ( !jkx::SaberOffenseSupported( rank ) || !owner->spawnArgs.GetBool( "saber_active", "1" ) || !handMountReady ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE &&
		 gameLocal.time < owner->spawnArgs.GetInt( "saber_stagger_until" ) ) {
		const jkx::saberMoveName_t recoil = saberMoves.Bounce( );
		swing.Cancel( );
		if ( StartMove( saberMoves.Clip( recoil, moveStyle ), jkx::saberMoveData[ recoil ].blendTime,
						attackFullBody ) ) {
			saberMoves.SetMove( recoil );
			return SRESULT_WAIT;
		}
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const usercmd_t &cmd			  = owner->usercmd;
	const bool		 directionalInput = cmd.forwardmove != 0 || cmd.rightmove != 0;
	idAnimator *animator = owner->GetAnimator( );
	if ( actorAttack != 0 ) {
		const idAnimBlend *pose = animator->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose == NULL || pose->AnimNum( ) != actorAttack ) {
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		if ( gameLocal.time < pose->GetEndTime( ) ) {
			if ( ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
				   saberMoves.Phase( ) == jkxSaberMoveController::PHASE_TRANSITION ) &&
				 moveStyle >= 2 && owner->usercmd.upmove > 0 && owner->usercmd.forwardmove > 0 &&
				 gameLocal.time - pose->GetStartTime( ) <= 500 ) {
				idVec3		velocity;
				const char *special = SelectSpecial( moveStyle, velocity );
				if ( special != NULL && StartSpecial( special, velocity, rank ) ) {
					return SRESULT_WAIT;
				}
			}
			if ( swing.IsActive( ) ) {
				const bool flip = saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL &&
								  ( idStr::Icmp( pose->AnimName( ), "BOTH_JUMPFLIPSTABDOWN" ) == 0 ||
									idStr::Icmp( pose->AnimName( ), "BOTH_JUMPFLIPSLASHDOWN1" ) == 0 );
				if ( flip && !jkx::FlipDamageWindow( gameLocal.time, pose->GetStartTime( ), pose->GetEndTime( ) ) ) {
					return SRESULT_WAIT;
				}
				idVec3	base;
				idVec3	tip;
				trace_t solid;
				if ( TraceBlade( base, tip, solid ) && ( tip - base ).LengthSqr( ) > 0.01f ) {
					const float scale = saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
												saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL
											? 1.0f
											: 0.05f;
					swing.Sample( *owner, rank, base, tip, jkx::SaberStyleDamageDef( moveStyle ), scale, false,
								  saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL ? 3 : moveStyle );
				}
			}
			return SRESULT_WAIT;
		}
		if ( attackFullBody && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL ) {
			owner->StopSaberAttackPose( actorAttack );
			actorAttack = 0;
		}
	}
	swing.Cancel( );
	jkx::saberMoveName_t nextMove = jkx::LS_NONE;
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_NONE ) {
		moveStyle  = saberStyle.GetInteger( );
		saberMoves.SetMove( jkx::LS_READY );
		idVec3 velocity;
		const char *clip = SelectSpecial( moveStyle, velocity );
		if ( clip != NULL ) {
			if ( StartSpecial( clip, velocity, rank ) ) {
				return SRESULT_WAIT;
			}
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		} else {
			jkx::saberQuadrant_t strikeStart =
				jkx::SaberStrikeDirection( owner->usercmd.forwardmove, owner->usercmd.rightmove, jkx::SABER_R );
			if ( !directionalInput ) {
				idVec3 eye;
				idMat3 view;
				owner->GetViewPos( eye, view );
				// The neutral attack switches to an overhead cut when the view is steep.
				if ( idMath::Fabs( idMath::AngleNormalize180( view.ToAngles( ).pitch ) ) > 30.0f ) {
					strikeStart = jkx::SABER_T;
				}
			}
			nextMove = saberMoves.Start( strikeStart );
		}
	} else {
		const jkx::saberQuadrant_t end = jkx::saberMoveData[ saberMoves.current ].endQuad;
		const jkx::saberQuadrant_t next =
			directionalInput ? jkx::SaberStrikeDirection( cmd.forwardmove, cmd.rightmove, end ) : end;
		nextMove = saberMoves.Successor( wsfl.attack && ( directionalInput || moveStyle == 1 ), next, moveStyle );
		if ( nextMove == jkx::LS_READY ) {
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
	}
	// Outcast keeps locomotion on the legs if the player is moving, ducking
	// or jumping. With neutral grounded input the attack drives both channels.
	const bool fullBody = cmd.forwardmove == 0 && cmd.rightmove == 0 && cmd.upmove == 0 &&
						  owner->GetPhysics( )->HasGroundContacts( ) && !owner->IsCrouching( ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "roll_until" ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "takeoff_until" ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "landing_until" );
	if ( !StartMove( saberMoves.Clip( nextMove, moveStyle ), jkx::saberMoveData[ nextMove ].blendTime,
					 fullBody || saberMoves.FullBody( nextMove, moveStyle ) ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const int duration = saberMoves.BindPose( nextMove, moveStyle, *animator ) - gameLocal.time;
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_MOVE %d %s %d fullBody=%d\n", int( saberMoves.Phase( ) ),
						  animator->CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ), duration, int( attackFullBody ) );
	}
	swing.Begin( rank, gameLocal.time, duration );
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ) {
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	return SRESULT_WAIT;
}
