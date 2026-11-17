#include "../Game_local.h"
#include "../Weapon.h"
#include "JKXSaberOffense.h"

#include "JKXSaberBlade.h"

static idCVar jkx_saberStyle( "jkx_saberStyle", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							  "JK2 saber stance: 1 fast, 2 medium, 3 strong", 1, 3 );

static idCVar jkx_saberColor( "jkx_saberColor", "default", CVAR_GAME | CVAR_ARCHIVE,
							  "JK2 blade color: default, blue, green, red, orange, yellow, purple" );

static idCVar jkx_saberHaloSize( "jkx_saberHaloSize", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
								 "scale the saber's optical halo: 0 off, 1 default", 0.0f, 2.5f );

static idCVar jkx_saberStreakSize( "jkx_saberStreakSize", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
								   "scale the saber's horizontal flare: 0 off, 1 default", 0.0f, 2.5f );

static idVec3 JKXSaberTint( const idPlayer &player ) {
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
	const char				 *name		= jkx_saberColor.GetString( );
	if ( idStr::Icmp( name, "default" ) == 0 ) {
		name = player.spawnArgs.GetString( "jkx_saber_color", "blue" );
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

class rvWeaponJKXSaber : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXSaber );

	~rvWeaponJKXSaber( ) override;
	void Spawn( );
	void Think( ) override;
	void CleanupWeapon( ) override;
	bool GuardJKXBolt( ) override;
	bool ToggleJKXSaber( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int OffenseRank( ) const;
	bool ReadBladeSocket( idVec3 &origin, idMat3 &axis );
	bool UpdateHandMount( );
	void StopSwing( );
	void PresentBlade( );
	bool StartThrow( );
	void UpdateThrow( );
	void ClearThrow( );
	void ReturnThrow( );
	bool ThrowContact( const trace_t &trace, const idVec3 &direction );
	idVec3 ThrowTarget( int rank ) const;
	bool PresentFirstPersonHilt( idVec3 &base, idMat3 &socket );
	void ClearFirstPersonHilt( );
	void PresentBladeLight( const idVec3 &origin, float extension, const idVec3 &tint, bool blue );
	void ClearBladeLight( );
	void PresentBladeHalo( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
						   bool firstPerson );
	void ClearBladeHalo( );
	void PresentBladeStreak( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
							 bool firstPerson );
	void ClearBladeStreak( );
	void ClearBlade( bool playOff );
	float CurrentBladeLength( ) const;
	void SetBladeTravel( bool extend, bool playPose = true );
	bool TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace );
	void PresentScorch( const trace_t &solid, bool bladeExposed );
	void PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &trace, bool striking );
	void ClearTrail( );
	void PresentTrail( const idVec3 &base, const idVec3 &tip, const idMaterial *material, const idVec3 &tint );
	const char *SelectSpecial( int style, idVec3 &velocity ) const;
	bool StartSpecial( const char *clip, const idVec3 &velocity, int rank );
	bool StartMove( const char *clip, int blendMsec, bool fullBody );
	stateResult_t AdvancePlayerAttack( );

	enum phase_t {
		PHASE_NONE,
		PHASE_START,
		PHASE_STRIKE,
		PHASE_TRANSITION,
		PHASE_RETURN,
		PHASE_SPECIAL
	};
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	stateResult_t State_Fire( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXSaber );

	enum flight_t {
		FLIGHT_HELD,
		FLIGHT_OUTBOUND,
		FLIGHT_RETURNING
	};

	flight_t  flight		   = FLIGHT_HELD;
	qhandle_t thrownHiltHandle = -1;
	bool	  altHeld		   = false;
	bool	  flightPrevious   = false;
	idVec3	  flightOldBase	   = vec3_origin;
	idVec3	  flightOldTip	   = vec3_origin;

	struct flightSweep_t {
		rvWeaponJKXSaber &weapon;
		bool operator( )( const idVec3 &base, const idVec3 &tip ) const;
	};

	jkx::saberOffense_t swing;
	int					actorAttack	   = 0;
	int					nextAttackTime = 0;
	bool				handMountReady = false;
	int					 ignitionPose		   = 0;
	bool				bladeAudible	  = false;
	qhandle_t			 bladeHandles[ jkx::SABER_BLADE_PARTS ] = { -1, -1, -1, -1 };
	qhandle_t			 firstPersonHiltHandle = -1;
	qhandle_t			 bladeLightHandle	   = -1;
	idRenderModel		*haloModel			   = NULL;
	float				 haloModelScale		   = 0.0f;
	qhandle_t			 haloHandle			   = -1;
	qhandle_t			 streakHandle		   = -1;
	static constexpr int TRAIL_SAMPLES		   = 6;

	struct trailPose_t {
		idVec3 base;
		idVec3 tip;
		int	   time = 0;
	};

	trailPose_t			 trail[ TRAIL_SAMPLES ];
	idRenderModel		*trailModel			= NULL;
	qhandle_t			 trailHandle		= -1;
	int					 trailCount			= 0;
	int					 lastGroundTime		= -1000;
	int					 lastStationaryTime = -1000;
	int					 chainCount			= 0;
	int					 nextContactTime	= 0;
	idVec3				 scorchPoint		= vec3_origin;
	idVec3				 scorchNormal		= vec3_origin;
	int					 scorchFrame		= -1;
	int					 scorchEntity		= ENTITYNUM_NONE;
	int					 travelStart		= 0;
	int					 travelDuration		= 1;
	float				 travelLength		= 0.0f;
	bool				 bladeExtending		= false;
	phase_t				 phase				= PHASE_NONE;
	jkx::saberQuadrant_t strikeStart		= jkx::SABER_R;
	jkx::saberQuadrant_t strikeEnd			= jkx::SABER_R;
	int					 moveStyle			= 2;
	bool				 attackFullBody		= false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXSaber )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXSaber )
STATE( "Raise", rvWeaponJKXSaber::State_Raise )
STATE( "Lower", rvWeaponJKXSaber::State_Lower )
STATE( "Idle", rvWeaponJKXSaber::State_Idle )
STATE( "Fire", rvWeaponJKXSaber::State_Fire )
END_CLASS_STATES

rvWeaponJKXSaber::~rvWeaponJKXSaber( ) {
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( false );
	if ( trailModel != NULL ) {
		renderModelManager->FreeModel( trailModel );
	}
	if ( haloModel != NULL ) {
		renderModelManager->FreeModel( haloModel );
	}
	StopSwing( );
}

void rvWeaponJKXSaber::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXSaber::CleanupWeapon( ) {
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( true );
	StopSwing( );
}

void rvWeaponJKXSaber::Think( ) {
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
			owner->StopJKXSaberAttackPose( ignitionPose );
			ignitionPose = 0;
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

bool rvWeaponJKXSaber::ToggleJKXSaber( ) {
	if ( flight != FLIGHT_HELD ) {
		ReturnThrow( );
		return true;
	}
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return false;
	}
	const bool active = !owner->spawnArgs.GetBool( "jkx_saber_active", "1" );
	owner->spawnArgs.SetBool( "jkx_saber_active", active );
	StopSwing( );
	SetBladeTravel( active );
	if ( !active ) {
		ClearTrail( );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_TOGGLE active=%d\n", int( active ) );
	}
	return true;
}

bool rvWeaponJKXSaber::GuardJKXBolt( ) {
	if ( flight != FLIGHT_HELD || owner == NULL || !owner->spawnArgs.GetBool( "jkx_saber_active", "1" ) ||
		 !handMountReady || !IsReady( ) || IsHidden( ) || wfl.disabled || wsfl.lowerWeapon ||
		 CurrentBladeLength( ) < 0.5f || phase != PHASE_NONE || swing.IsActive( ) ) {
		return false;
	}
	StartSound( "snd_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

bool rvWeaponJKXSaber::StartThrow( ) {
	if ( owner == NULL || OffenseRank( ) <= 0 || !handMountReady || !IsReady( ) || phase != PHASE_NONE ||
		 wfl.disabled || IsHidden( ) || owner->IsZoomed( ) || gameLocal.inCinematic ||
		 owner->spawnArgs.GetBool( "jkx_script_unarmed" ) || owner->spawnArgs.GetBool( "jkx_script_player_locked" ) ) {
		return false;
	}
	const int rank			= idMath::ClampInt( 0, 3, owner->spawnArgs.GetInt( "jkx_saber_throw" ) );
	const int energy		= owner->spawnArgs.GetInt( "jkx_force_energy", "100" );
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
	ClearTrail( );
	ClearBladeHalo( );
	ClearBladeStreak( );
	ClearBladeLight( );
	if ( ignitionPose != 0 ) {
		owner->StopJKXSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	owner->spawnArgs.SetBool( "jkx_saber_active", true );
	SetBladeTravel( true, false );
	owner->spawnArgs.SetInt( "jkx_force_energy", energy - 10 );
	owner->spawnArgs.SetInt( "jkx_force_regen_at", gameLocal.time + 1000 );
	spawnArgs.SetVector( "jkx_throw_position", base );
	spawnArgs.SetVector( "jkx_throw_forward", owner->viewAngles.ToForward( ) );
	spawnArgs.SetInt( "jkx_throw_rank", rank );
	spawnArgs.SetInt( "jkx_throw_started", gameLocal.time );
	spawnArgs.SetInt( "jkx_throw_drain", gameLocal.time + 100 );
	spawnArgs.SetInt( "jkx_throw_blocked_since", 0 );
	spawnArgs.SetBool( "jkx_throw_inflight", true );
	owner->spawnArgs.SetBool( "jkx_saber_inflight", true );
	flight		   = FLIGHT_OUTBOUND;
	flightPrevious = false;
	const int pose = owner->GetAnimator( )->GetAnim( "BOTH_SABERPULL" );
	if ( owner->StartJKXSaberAttackPose( pose, 80 ) ) {
		actorAttack = pose;
	}
	StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_THROW rank=%d origin=%s\n", rank, base.ToString( 2 ) );
	}
	return true;
}

void rvWeaponJKXSaber::ReturnThrow( ) {
	if ( flight == FLIGHT_OUTBOUND ) {
		flight = FLIGHT_RETURNING;
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_PLAYER_SABER_RETURN\n" );
		}
	}
}

void rvWeaponJKXSaber::ClearThrow( ) {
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
			owner->spawnArgs.SetBool( "jkx_saber_inflight", false );
			if ( actorAttack != 0 ) {
				owner->StopJKXSaberAttackPose( actorAttack );
				actorAttack = 0;
			}
		}
	}
	flight		   = FLIGHT_HELD;
	flightPrevious = false;
	ClearTrail( );
	spawnArgs.Delete( "jkx_throw_inflight" );
}

idVec3 rvWeaponJKXSaber::ThrowTarget( int rank ) const {
	static const float ranges[] = { 0, 256, 400, 400 };
	const idVec3	   eye		= owner->GetEyePosition( );
	const idVec3 forward = rank == 1 ? spawnArgs.GetVector( "jkx_throw_forward" ) : owner->viewAngles.ToForward( );
	idVec3		 goal	 = eye + forward * ranges[ rank ];
	if ( rank != 3 ) {
		return goal;
	}
	const idVec3 position  = spawnArgs.GetVector( "jkx_throw_position" );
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

bool rvWeaponJKXSaber::ThrowContact( const trace_t &trace, const idVec3 &direction ) {
	idEntity *target = gameLocal.GetTraceEntity( trace );
	if ( target == NULL || target == owner || !target->fl.takedamage ) {
		return false;
	}
	const idStr key = va( "jkx_throw_hit_%d", owner->entityNumber );
	if ( gameLocal.time < target->spawnArgs.GetInt( key ) ) {
		return false;
	}
	target->spawnArgs.SetInt( key, gameLocal.time + 300 );
	const bool blocked = target->IsType( idAI::Type ) && static_cast<idAI *>( target )->TryJKXSaberMeleeParry( *owner );
	if ( !blocked ) {
		target->Damage( owner, owner, direction, "jkx_damage_saber_2", 1.0f, INVALID_JOINT );
	}
	jkx::PlaySaberEntitySparks( trace, *target, direction );
	StartSound( blocked ? "snd_block" : "snd_hit", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_THROW_HIT %s blocked=%d health=%d\n", target->GetName( ), int( blocked ),
						  target->health );
	}
	return blocked;
}

bool rvWeaponJKXSaber::flightSweep_t::operator( )( const idVec3 &base, const idVec3 &tip ) const {
	trace_t contact;
	gameLocal.TracePoint( weapon.owner, contact, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, weapon.owner );
	if ( contact.fraction < 1.0f && weapon.ThrowContact( contact, ( tip - base ).ToNormal( ) ) ) {
		weapon.ReturnThrow( );
	}
	return true;
}

void rvWeaponJKXSaber::UpdateThrow( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	if ( owner == NULL || owner->health <= 0 || wsfl.lowerWeapon || wfl.disabled || status == WP_HOLSTERED ||
		 gameLocal.inCinematic || owner->GetPrivateCameraView( ) != NULL ) {
		ClearThrow( );
		jkx::ClearSaberBlade( bladeHandles );
		return;
	}
	idVec3			  hand;
	idMat3			  socket;
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( hilt == NULL || !ReadBladeSocket( hand, socket ) ) {
		ClearThrow( );
		return;
	}
	const int  rank = spawnArgs.GetInt( "jkx_throw_rank", "1" );
	const int  age	= gameLocal.time - spawnArgs.GetInt( "jkx_throw_started" );
	const bool held = ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0;
	if ( ( !held && age >= 1000 ) || ( rank < 3 && age >= 3000 ) ) {
		ReturnThrow( );
	}
	if ( rank == 3 && flight == FLIGHT_OUTBOUND && gameLocal.time >= spawnArgs.GetInt( "jkx_throw_drain" ) ) {
		const int energy = owner->spawnArgs.GetInt( "jkx_force_energy", "100" );
		if ( energy <= 0 ) {
			ReturnThrow( );
		} else {
			owner->spawnArgs.SetInt( "jkx_force_energy", energy - 1 );
			owner->spawnArgs.SetInt( "jkx_force_regen_at", gameLocal.time + 1000 );
			spawnArgs.SetInt( "jkx_throw_drain", gameLocal.time + 100 );
		}
	}
	idVec3		 position  = spawnArgs.GetVector( "jkx_throw_position" );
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
	position = trace.endpos;
	if ( trace.fraction < 1.0f ) {
		ThrowContact( trace, direction );
		ReturnThrow( );
		if ( trace.c.normal.LengthSqr( ) > 0.5f ) {
			position += trace.c.normal * CM_CLIP_EPSILON;
		}
	}
	if ( rank == 1 && !returning && ( position - hand ).LengthSqr( ) >= Square( 256.0f ) ) {
		ReturnThrow( );
	}
	spawnArgs.SetVector( "jkx_throw_position", position );
	const idDict  *definition = gameLocal.FindEntityDefDict( "weapon_jkx_saber", false );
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
	ClearBladeHalo( );
	ClearBladeStreak( );
	model.entityNum = owner->entityNumber;
	if ( thrownHiltHandle == -1 ) {
		thrownHiltHandle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( thrownHiltHandle, &model );
	}
	const idVec3 end = base - axis[ 0 ] * jkx::SABER_BLADE_LENGTH;
	trace_t		 blade;
	gameLocal.TracePoint( owner, blade, base, end, MASK_SOLID, owner );
	const idVec3	  tint	   = JKXSaberTint( *owner );
	const idMaterial *gradient = declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	if ( gradient != NULL ) {
		jkx::PresentSaberBlade( bladeHandles, owner->entityNumber, 0, base, blade.endpos, tint, gradient,
								owner->GetRenderView( ) );
	}
	PresentTrail( base, blade.endpos, declManager->FindMaterial( "jkx/saber/hot_trail", false ), tint );
	PresentBladeLight( ( base + blade.endpos ) * 0.5f, 1.0f, tint, tint == idVec3( 0.20f, 0.50f, 1.0f ) );
	flightSweep_t sweep = { *this };
	jkx::TraceSaberSweep( base, blade.endpos, flightOldBase, flightOldTip, flightPrevious, sweep );
	flightOldBase  = base;
	flightOldTip   = blade.endpos;
	flightPrevious = true;
}

void rvWeaponJKXSaber::StopSwing( ) {
	swing.Cancel( );
	if ( actorAttack != 0 && owner != NULL ) {
		owner->StopJKXSaberAttackPose( actorAttack );
	}
	actorAttack = 0;
	phase		= PHASE_NONE;
	attackFullBody = false;
}

void rvWeaponJKXSaber::Save( idSaveGame *savefile ) const {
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
	savefile->WriteInt( int( phase ) );
	savefile->WriteInt( int( strikeStart ) );
	savefile->WriteInt( int( strikeEnd ) );
	savefile->WriteInt( moveStyle );
	savefile->WriteInt( chainCount );
	savefile->WriteInt( lastGroundTime );
	savefile->WriteInt( lastStationaryTime );
	savefile->WriteBool( attackFullBody );
	if ( spawnArgs.FindKey( "saber_player_attack" ) != NULL ) {
		savefile->WriteInt( actorAttack );
	}
}

void rvWeaponJKXSaber::Restore( idRestoreGame *savefile ) {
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
	int savedPhase;
	int start;
	int end;
	savefile->ReadInt( savedPhase );
	savefile->ReadInt( start );
	savefile->ReadInt( end );
	savefile->ReadInt( moveStyle );
	savefile->ReadInt( chainCount );
	savefile->ReadInt( lastGroundTime );
	savefile->ReadInt( lastStationaryTime );
	savefile->ReadBool( attackFullBody );
	if ( savedPhase < PHASE_NONE || savedPhase > PHASE_SPECIAL || start < jkx::SABER_BR || start > jkx::SABER_B ||
		 end < jkx::SABER_BR || end > jkx::SABER_B || moveStyle < 1 || moveStyle > 3 || travelDuration < 1 ||
		 travelDuration > 1000 || !( travelLength >= 0 && travelLength <= jkx::SABER_BLADE_LENGTH ) ) {
		savefile->Error( "Invalid saved JKX saber state" );
		return;
	}
	phase		= static_cast<phase_t>( savedPhase );
	strikeStart = static_cast<jkx::saberQuadrant_t>( start );
	strikeEnd	= static_cast<jkx::saberQuadrant_t>( end );
	if ( spawnArgs.FindKey( "saber_player_attack" ) != NULL ) {
		savefile->ReadInt( actorAttack );
	}
}

float rvWeaponJKXSaber::CurrentBladeLength( ) const {
	return jkx::SaberBladeLengthAt( travelLength, bladeExtending, gameLocal.time - travelStart, travelDuration );
}

void rvWeaponJKXSaber::SetBladeTravel( bool extend, bool playPose ) {
	if ( extend == bladeExtending ) {
		return;
	}
	travelLength   = CurrentBladeLength( );
	travelStart	   = gameLocal.time;
	travelDuration = pm_thirdPerson.GetBool( ) ? 1000 : ( extend ? 600 : 300 );
	bladeExtending = extend;
	if ( owner != NULL && spawnArgs.GetBool( "saber_player_directional" ) ) {
		if ( ignitionPose != 0 ) {
			owner->StopJKXSaberAttackPose( ignitionPose );
			ignitionPose = 0;
		}
		if ( playPose ) {
			const int pose = owner->GetAnimator( )->GetAnim( extend ? "BOTH_STAND1TO2" : "BOTH_STAND2TO1" );
			if ( owner->StartJKXSaberAttackPose( pose, 80 ) ) {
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

void rvWeaponJKXSaber::ClearTrail( ) {
	trailCount = 0;
	if ( trailHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( trailHandle );
		trailHandle = -1;
	}
}

void rvWeaponJKXSaber::ClearBladeLight( ) {
	if ( bladeLightHandle != -1 ) {
		gameRenderWorld->FreeLightDef( bladeLightHandle );
		bladeLightHandle = -1;
	}
}

void rvWeaponJKXSaber::ClearBlade( bool playOff ) {
	ClearTrail( );
	scorchFrame = -1;
	ClearBladeHalo( );
	ClearBladeStreak( );
	ClearBladeLight( );
	bladeExtending = false;
	travelLength   = 0.0f;
	jkx::ClearSaberBlade( bladeHandles );
	if ( bladeAudible ) {
		StopSound( SND_CHANNEL_BODY3, false );
		if ( playOff ) {
			StartSound( "snd_off", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
	}
	bladeAudible = false;
	if ( ignitionPose != 0 && owner != NULL ) {
		owner->StopJKXSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	if ( owner != NULL ) {
		owner->spawnArgs.SetBool( "jkx_saber_rendered", false );
	}
}

void rvWeaponJKXSaber::ClearFirstPersonHilt( ) {
	if ( firstPersonHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( firstPersonHiltHandle );
		firstPersonHiltHandle = -1;
		ClearTrail( );
	}
}

bool rvWeaponJKXSaber::PresentFirstPersonHilt( idVec3 &base, idMat3 &socket ) {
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
		ClearTrail( );
		firstPersonHiltHandle = gameRenderWorld->AddEntityDef( &overlay );
	} else {
		gameRenderWorld->UpdateEntityDef( firstPersonHiltHandle, &overlay );
	}
	return true;
}

void rvWeaponJKXSaber::PresentBlade( ) {
	idVec3 base;
	idMat3 socket;
	if ( !spawnArgs.GetBool( "saber_native_presentation" ) || owner == NULL || owner->health <= 0 ||
		 gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 || status == WP_HOLSTERED ||
		 wsfl.lowerWeapon || IsHidden( ) || !ReadBladeSocket( base, socket ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}

	const idVec3	  tint			= JKXSaberTint( *owner );
	const idMaterial *gradient		= declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	const idMaterial *trailMaterial = declManager->FindMaterial( "jkx/saber/hot_trail", false );
	if ( gradient == NULL || gradient->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}
	const bool firstSubmission = bladeHandles[ 0 ] == -1;
	SetBladeTravel( owner->spawnArgs.GetBool( "jkx_saber_active", "1" ) );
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
		scorchFrame = -1;
		ClearTrail( );
		ClearBladeHalo( );
		ClearBladeStreak( );
		return;
	}
	if ( gameLocal.isNewFrame ) {
		PresentScorch( solid, bladeExtending && ( tip - base ).LengthSqr( ) > 0.0001f );
	}
	if ( bladeExtending && length > 0.0f && gameLocal.isNewFrame ) {
		PresentContact( base, tip, solid, phase == PHASE_STRIKE || phase == PHASE_SPECIAL );
	}
	const idVec3 lightOrigin = ( base + tip ) * 0.5f;
	owner->spawnArgs.SetVector( "jkx_saber_base", base );
	owner->spawnArgs.SetVector( "jkx_saber_tip", tip );
	owner->spawnArgs.SetFloat( "jkx_saber_length", ( tip - base ).Length( ) );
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
		owner->spawnArgs.SetBool( "jkx_saber_rendered", false );
		ClearBladeLight( );
		ClearBladeHalo( );
		ClearBladeStreak( );
		ClearTrail( );
		jkx::ClearSaberBlade( bladeHandles );
		return;
	}
	const renderView_t *view = owner->GetRenderView( );
	jkx::PresentSaberBlade( bladeHandles, owner->entityNumber, viewID, base, tip, tint, gradient,
							solid.fraction >= 1.0f ? view : NULL );
	if ( bladeExtending && gameLocal.isNewFrame ) {
		PresentTrail( base, tip, trailMaterial, tint );
	}
	if ( view != NULL && !g_perfTest_weaponNoFX.GetBool( ) && !owner->spectating && !gameLocal.inCinematic &&
		 owner->GetPrivateCameraView( ) == NULL ) {
		PresentBladeHalo( base, tip, tint, *view, firstPerson );
		PresentBladeStreak( base, tip, tint, *view, firstPerson );
	} else {
		ClearBladeHalo( );
		ClearBladeStreak( );
	}
	PresentBladeLight( lightOrigin, length / jkx::SABER_BLADE_LENGTH, tint, tint == idVec3( 0.20f, 0.50f, 1.0f ) );
	owner->spawnArgs.SetBool( "jkx_saber_rendered", true );
	if ( cvarSystem->GetCVarBool( "developer" ) && firstSubmission ) {
		gameLocal.Printf( "JKX_SABER_PRESENTATION active=1 glow=%d core=%d length=%.4f\n", bladeHandles[ 0 ],
						  bladeHandles[ 2 ], double( ( tip - base ).Length( ) ) );
	}
}

void rvWeaponJKXSaber::ClearBladeHalo( ) {
	if ( haloHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( haloHandle );
		haloHandle = -1;
	}
}

void rvWeaponJKXSaber::PresentBladeHalo( const idVec3 &base, const idVec3 &tip, const idVec3 &tint,
										 const renderView_t &view, bool firstPerson ) {
	const float scale = jkx_saberHaloSize.GetFloat( );
	if ( scale <= 0.0f ) {
		ClearBladeHalo( );
		return;
	}
	const idMaterial *material = declManager->FindMaterial( "jkx/saber/blade_halo", false );
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearBladeHalo( );
		return;
	}
	const idVec3 origin	   = ( base + tip ) * 0.5f;
	const float	 viewDepth = ( origin - view.vieworg ) * view.viewaxis[ 0 ];
	if ( viewDepth <= 8.0f ) {
		ClearBladeHalo( );
		return;
	}
	if ( haloModel == NULL ) {
		haloModel = renderModelManager->AllocModel( );
	}
	if ( scale != haloModelScale ) {
		ClearBladeHalo( );
		haloModelScale = scale;
		haloModel->InitEmpty( "_jkx_saber_halo" );
		srfTriangles_t *quad = haloModel->AllocSurfaceTriangles( 4, 6 );
		quad->numVerts		 = 4;
		quad->numIndexes	 = 6;
		quad->bounds.Clear( );
		quad->tangentsCalculated  = true;
		const idVec3	points[]  = { idVec3( 0, -1.5f, -9 ), idVec3( 0, 1.5f, -9 ), idVec3( 0, 1.5f, 9 ),
									  idVec3( 0, -1.5f, 9 ) };
		const glIndex_t indices[] = { 0, 1, 2, 0, 2, 3 };
		for ( int i = 0; i < 4; ++i ) {
			quad->verts[ i ].Clear( );
			quad->verts[ i ].xyz = points[ i ] * scale;
			quad->bounds.AddPoint( quad->verts[ i ].xyz );
		}
		memcpy( quad->indexes, indices, sizeof( indices ) );
		modelSurface_t surface = { };
		surface.shader		   = material;
		surface.geometry	   = quad;
		haloModel->AddSurface( surface );
	}

	// Aim the flare quad at the view with its long edge along the blade.
	const idVec3 normal = view.viewaxis[ 0 ];
	const idVec3 blade	= tip - base;
	idVec3		 along	= blade - normal * ( blade * normal );
	if ( along.Normalize( ) < 0.01f ) {
		along = view.viewaxis[ 2 ];
	}
	idVec3 across;
	across.Cross( along, normal );
	float motion = 0.0f;
	if ( trailCount >= 2 ) {
		const float step = float( Max( 1, trail[ 0 ].time - trail[ 1 ].time ) );
		motion = idMath::ClampFloat( 0.0f, 1.0f, ( trail[ 0 ].tip - trail[ 1 ].tip ).Length( ) / ( 0.65f * step ) );
	}
	const float extension = idMath::ClampFloat( 0.0f, 1.0f, blade.Length( ) / jkx::SABER_BLADE_LENGTH );
	const float intensity =
		extension * ( 0.09f + 0.20f * motion ) *
		( firstPerson ? 0.60f * idMath::ClampFloat( 0.0f, 1.0f, ( viewDepth - 8.0f ) / 28.0f ) : 1.0f );
	const float	   spread				 = ( 10.0f + 22.0f * extension ) * scale;
	const idVec3   color				 = tint * intensity;
	renderEntity_t halo					 = { };
	halo.entityNum						 = owner->entityNumber;
	halo.origin							 = origin;
	halo.axis							 = idMat3( normal, across, along );
	halo.hModel							 = haloModel;
	halo.bounds							 = haloModel->Bounds( &halo ).Expand( spread );
	halo.noShadow						 = true;
	halo.allowSurfaceInViewID			 = firstPerson ? owner->entityNumber + 1 : 0;
	halo.shaderParms[ SHADERPARM_RED ]	 = color.x;
	halo.shaderParms[ SHADERPARM_GREEN ] = color.y;
	halo.shaderParms[ SHADERPARM_BLUE ]	 = color.z;
	halo.shaderParms[ SHADERPARM_ALPHA ] = spread;
	if ( haloHandle == -1 ) {
		haloHandle = gameRenderWorld->AddEntityDef( &halo );
	} else {
		gameRenderWorld->UpdateEntityDef( haloHandle, &halo );
	}
}

void rvWeaponJKXSaber::ClearBladeStreak( ) {
	if ( streakHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( streakHandle );
		streakHandle = -1;
	}
}

void rvWeaponJKXSaber::PresentBladeStreak( const idVec3 &base, const idVec3 &tip, const idVec3 &tint,
										   const renderView_t &view, bool firstPerson ) {
	const float scale = jkx_saberStreakSize.GetFloat( );
	if ( scale <= 0.0f ) {
		ClearBladeStreak( );
		return;
	}
	idVec3 toEye = view.vieworg - tip;
	toEye.Normalize( );
	idVec3		direction = tip - base;
	const float extension = direction.Normalize( ) / jkx::SABER_BLADE_LENGTH;
	const float alignment = direction * toEye;
	const float depth	  = ( tip - view.vieworg ) * view.viewaxis[ 0 ];
	if ( alignment <= 0.87f || depth <= 12.0f || extension < 0.15f ) {
		ClearBladeStreak( );
		return;
	}
	trace_t sight;
	gameLocal.TracePoint( owner, sight, view.vieworg, tip, MASK_SOLID, owner );
	const idMaterial *material = declManager->FindMaterial( "jkx/saber/blade_streak", false );
	if ( sight.fraction < 1.0f || material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearBladeStreak( );
		return;
	}

	const float	   cone		 = idMath::ClampFloat( 0.0f, 1.0f, ( alignment - 0.87f ) / 0.12f );
	const float	   strength	 = cone * ( 0.55f + 0.45f * cone ) * extension;
	const float	   baseWidth = Min( 52.0f + 72.0f * cone, depth * 1.25f );
	const float	   width	 = Min( baseWidth * scale, depth * 2.5f );
	const float	   height	 = width * 0.10f;
	const idVec3   white( 1.0f, 1.0f, 1.0f );
	const idVec3   color						   = ( tint + ( white - tint ) * 0.45f ) * strength;
	renderEntity_t streak						   = { };
	streak.entityNum							   = owner->entityNumber;
	streak.origin								   = tip;
	streak.axis									   = view.viewaxis;
	streak.hModel								   = renderModelManager->FindModel( "_sprite" );
	streak.customShader							   = material;
	streak.bounds								   = idBounds( vec3_origin ).Expand( width * 0.5f );
	streak.noShadow								   = true;
	streak.allowSurfaceInViewID					   = firstPerson ? owner->entityNumber + 1 : 0;
	streak.shaderParms[ SHADERPARM_RED ]		   = color.x;
	streak.shaderParms[ SHADERPARM_GREEN ]		   = color.y;
	streak.shaderParms[ SHADERPARM_BLUE ]		   = color.z;
	streak.shaderParms[ SHADERPARM_ALPHA ]		   = 1.0f;
	streak.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = width;
	streak.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = height;
	if ( streakHandle == -1 ) {
		streakHandle = gameRenderWorld->AddEntityDef( &streak );
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_SABER_STREAK camera=%s alignment=%.3f size=%.2f width=%.1f\n",
							  firstPerson ? "first" : "third", double( alignment ), double( scale ), double( width ) );
		}
	} else {
		gameRenderWorld->UpdateEntityDef( streakHandle, &streak );
	}
}

void rvWeaponJKXSaber::PresentBladeLight( const idVec3 &origin, float extension, const idVec3 &tint, bool blue ) {
	if ( g_perfTest_weaponNoFX.GetBool( ) || owner->spectating || gameLocal.inCinematic ||
		 owner->GetPrivateCameraView( ) != NULL ) {
		ClearBladeLight( );
		return;
	}
	const idMaterial *shader = declManager->FindMaterial( "lights/jkx_saber", false );
	if ( shader == NULL || shader->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearBladeLight( );
		return;
	}

	const float	  radius = 32.0f + ( 400.0f - 32.0f ) * extension;
	const idVec3  rgb	 = tint * ( 0.65f * extension );
	renderLight_t light	 = { };
	light.origin		 = origin;
	light.axis			 = mat3_identity;
	light.noShadows		 = true;
	light.pointLight	 = true;
	light.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
	light.shader		 = shader;
	light.lightRadius.Set( radius, radius, radius );
	light.allowLightInViewID				  = pm_thirdPerson.GetBool( ) ? 0 : owner->entityNumber + 1;
	light.shaderParms[ SHADERPARM_RED ]		  = rgb.x;
	light.shaderParms[ SHADERPARM_GREEN ]	  = rgb.y;
	light.shaderParms[ SHADERPARM_BLUE ]	  = rgb.z;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	// Only the blue blade has a pale crest in the hum cycle.
	light.shaderParms[ SHADERPARM_DIVERSITY ] = blue ? 0.25f : 0.0f;
	if ( bladeLightHandle == -1 ) {
		bladeLightHandle = gameRenderWorld->AddLightDef( &light );
	} else {
		gameRenderWorld->UpdateLightDef( bladeLightHandle, &light );
	}
}

bool rvWeaponJKXSaber::TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace ) {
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

void rvWeaponJKXSaber::PresentScorch( const trace_t &solid, bool bladeExposed ) {
	if ( !g_decals.GetBool( ) || !bladeExposed || solid.fraction >= 1.0f ) {
		scorchFrame = -1;
		return;
	}
	const idMaterial *collision = solid.c.material;
	if ( collision != NULL && collision->IsDrawn( ) && ( collision->GetSurfaceFlags( ) & SURF_NOIMPACT ) != 0 ) {
		scorchFrame = -1;
		return;
	}
	const int  entityNumber = solid.c.entityNum;
	const bool world		= entityNumber == ENTITYNUM_WORLD;
	qhandle_t  handle		= -1;
	idVec3	   origin		= vec3_origin;
	idMat3	   axis			= mat3_identity;
	if ( !world ) {
		idEntity *entity =
			entityNumber >= 0 && entityNumber < ENTITYNUM_WORLD ? gameLocal.entities[ entityNumber ] : NULL;
		// Project onto architectural brush entities as well as the world.
		if ( entity == NULL || !( entity->IsType( idStaticEntity::Type ) || entity->IsType( idMover::Type ) ||
								  entity->IsType( idMover_Binary::Type ) ) ) {
			scorchFrame = -1;
			return;
		}
		const renderEntity_t *render = entity->GetRenderEntity( );
		handle						 = entity->GetModelDefHandle( );
		if ( handle < 0 || render == NULL || render->hModel == NULL ||
			 render->hModel->IsDynamicModel( ) != DM_STATIC ) {
			scorchFrame = -1;
			return;
		}
		origin = render->origin;
		axis   = render->axis;
	}

	const idMat3 local		 = axis.Transpose( );
	const idVec3 point		 = ( solid.endpos - origin ) * local;
	const idVec3 normal		 = solid.c.normal * local;
	idVec3		 along		 = point - scorchPoint;
	const float	 planeOffset = along * normal;
	along -= normal * planeOffset;
	const float distance   = along.Normalize( );
	const bool	continuous = scorchFrame == gameLocal.framenum - 1 && scorchEntity == entityNumber &&
							 normal * scorchNormal >= 0.97f && idMath::Fabs( planeOffset ) <= 0.9f && distance <= 48.0f;
	scorchFrame			   = gameLocal.framenum;
	scorchEntity		   = entityNumber;
	if ( continuous && distance < 0.45f ) {
		return;
	}
	scorchPoint	 = point;
	scorchNormal = normal;
	if ( !continuous ) {
		return;
	}

	const idVec3 outward   = normal * axis;
	const idVec3 direction = along * axis;
	const idVec3 across	   = direction.Cross( outward );
	const idVec3 current   = solid.endpos;
	// Include a shallow margin for imported visual surfaces behind clip brushes.
	constexpr float depth			 = 4.0f;
	const idVec3	end				 = current + direction * 0.18f - outward * depth;
	const idVec3	start			 = current - direction * ( distance + 0.18f ) - outward * depth;
	const idVec3	projectionOrigin = current + outward * depth;

	struct scorchLayer_t {
		const char *name;
		float		halfWidth;
	};

	static const scorchLayer_t layers[] = { { "jkx/saber/scorch", 1.30f }, { "jkx/saber/scorch_heat", 4.55f } };
	for ( const scorchLayer_t &layer : layers ) {
		const idVec3   side = across * layer.halfWidth;
		idFixedWinding winding;
		winding += idVec5( start - side, idVec2( 0, 0 ) );
		winding += idVec5( end - side, idVec2( 0, 1 ) );
		winding += idVec5( end + side, idVec2( 1, 1 ) );
		winding += idVec5( start + side, idVec2( 1, 0 ) );
		const idMaterial *mark = declManager->FindMaterial( layer.name );
		if ( world ) {
			gameRenderWorld->ProjectDecalOntoWorld( winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
		} else {
			gameRenderWorld->ProjectDecal( handle, winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
		}
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_SCORCH entity=%d distance=%.2f point=%s material=%s\n", entityNumber,
						  double( distance ), current.ToString( 2 ),
						  collision != NULL ? collision->GetName( ) : "<none>" );
	}
}

void rvWeaponJKXSaber::PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &solid, bool striking ) {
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
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jkx_saber_contact", false );
		gameLocal.PlayEffect( effect, hit.c.point, hit.c.normal.ToMat3( ) );
	}
	const idSoundShader *sound = declManager->FindSound( worldImpact ? "jkx_saberhitwall" : "jkx_saberhit", false );
	idAnimatedEntity	*hilt  = GetWorldModel( );
	if ( hilt == NULL || sound == NULL || sound->GetState( ) == DS_DEFAULTED ) {
		StartSound( "snd_block", SND_CHANNEL_BODY2, 0, false, NULL );
	} else {
		hilt->StartSoundShader( sound, SND_CHANNEL_BODY2, 0, false, NULL );
	}
}

void rvWeaponJKXSaber::PresentTrail( const idVec3 &base, const idVec3 &tip, const idMaterial *material,
									 const idVec3 &tint ) {
	if ( material == NULL || ( flight == FLIGHT_HELD && ( phase == PHASE_NONE || phase == PHASE_START ) ) ) {
		ClearTrail( );
		return;
	}
	if ( trailCount > 0 &&
		 ( ( base - trail[ 0 ].base ).LengthSqr( ) > ( jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP ) ||
		   ( tip - trail[ 0 ].tip ).LengthSqr( ) > ( jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP ) ) ) {
		ClearTrail( );
	}
	if ( trailCount == 0 || gameLocal.time - trail[ 0 ].time >= 16 ) {
		trailCount = Min( trailCount + 1, TRAIL_SAMPLES );
		for ( int i = trailCount - 1; i > 0; --i ) {
			trail[ i ] = trail[ i - 1 ];
		}
		trail[ 0 ] = { base, tip, gameLocal.time };
	}
	constexpr int life	 = 20;
	const int	  cutoff = gameLocal.time - life;
	// Keep the first older sample so the tail can end between simulation ticks.
	int numPoses = 1;
	while ( numPoses < trailCount && trail[ numPoses - 1 ].time > cutoff ) {
		++numPoses;
	}
	if ( numPoses < 2 ) {
		return;
	}
	if ( trailModel == NULL ) {
		trailModel = renderModelManager->AllocModel( );
	}
	trailModel->InitEmpty( "_jkx_saber_trail" );
	// Each pair of samples makes a tapered section of the swept blade. The
	// hilt end pulls inward faster, so quick turns read as a flat slash.
	static const float	 across[]	= { 0.0f, 0.07f, 0.94f, 1.0f };
	static const float	 feather[]	= { 0.0f, 0.94f, 1.0f, 0.18f };
	static constexpr int columns	= sizeof( across ) / sizeof( across[ 0 ] );
	const int			 numVerts	= numPoses * columns;
	const int			 numIndexes = ( numPoses - 1 ) * ( columns - 1 ) * 6;
	srfTriangles_t		*geometry	= trailModel->AllocSurfaceTriangles( numVerts, numIndexes );
	geometry->numVerts				= numVerts;
	geometry->numIndexes			= numIndexes;
	geometry->bounds.Clear( );
	geometry->tangentsCalculated = true;
	for ( int i = 0; i < numPoses; ++i ) {
		trailPose_t pose = trail[ i ];
		if ( pose.time < cutoff ) {
			const trailPose_t &newer	= trail[ i - 1 ];
			const float		   fraction = float( cutoff - pose.time ) / ( newer.time - pose.time );
			pose.base += ( newer.base - pose.base ) * fraction;
			pose.tip += ( newer.tip - pose.tip ) * fraction;
			pose.time = cutoff;
		}
		const float		   age	 = idMath::ClampFloat( 0.0f, 1.0f, float( gameLocal.time - pose.time ) / life );
		const float		   inner = 0.08f + 0.34f * age;
		const float		   outer = 1.0f - 0.06f * age;
		// Hold a bright sheet over the most recent part of the swing, then
		// quickly return it to its blade color as the older portion fades.
		const float	 decay		= idMath::ClampFloat( 0.0f, 1.0f, ( age - 0.32f ) / 0.68f );
		const float	 brightness = 1.0f - Square( decay ) * ( 3.0f - 2.0f * decay );
		const idVec3 center =
			tint + ( idVec3( 1.0f, 1.0f, 1.0f ) - tint ) * ( ( 1.0f - jkx::SABER_CORE_TINT ) * brightness );
		for ( int j = 0; j < columns; ++j ) {
			const float	 along	= inner + ( outer - inner ) * across[ j ];
			const idVec3 color	= ( j == 0 || j == columns - 1 ) ? tint : center;
			const idVec3 energy = color * ( brightness * feather[ j ] );
			idDrawVert	&vertex = geometry->verts[ i * columns + j ];
			vertex.Clear( );
			vertex.xyz = pose.base + ( pose.tip - pose.base ) * along - base;
			vertex.SetColor( PackColor( idVec4( energy.x, energy.y, energy.z, 1.0f ) ) );
			geometry->bounds.AddPoint( vertex.xyz );
		}
	}
	glIndex_t *indices = geometry->indexes;
	for ( int i = 0; i < numPoses - 1; ++i ) {
		for ( int j = 0; j < columns - 1; ++j ) {
			const int first = i * columns + j;
			*indices++		= first;
			*indices++		= first + 1;
			*indices++		= first + columns + 1;
			*indices++		= first;
			*indices++		= first + columns + 1;
			*indices++		= first + columns;
		}
	}
	modelSurface_t surface = { };
	surface.shader		   = material;
	surface.geometry	   = geometry;
	trailModel->AddSurface( surface );
	renderEntity_t ribbon = { };
	if ( firstPersonHiltHandle != -1 ) {
		ribbon.allowSurfaceInViewID	   = owner->entityNumber + 1;
		ribbon.weaponDepthHackInViewID = ribbon.allowSurfaceInViewID;
	}
	ribbon.entityNum   = owner->entityNumber;
	ribbon.origin	   = base;
	ribbon.axis		   = mat3_identity;
	ribbon.bounds	   = geometry->bounds.Expand( 1.0f );
	ribbon.hModel	   = trailModel;
	ribbon.noShadow	   = true;
	ribbon.forceUpdate = true;
	if ( trailHandle == -1 ) {
		trailHandle = gameRenderWorld->AddEntityDef( &ribbon );
	} else {
		gameRenderWorld->UpdateEntityDef( trailHandle, &ribbon );
	}
}

int rvWeaponJKXSaber::OffenseRank( ) const {
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return 0;
	}
	return owner->spawnArgs.GetInt( "jkx_saber_offense" );
}

bool rvWeaponJKXSaber::UpdateHandMount( ) {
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

bool rvWeaponJKXSaber::ReadBladeSocket( idVec3 &origin, idMat3 &axis ) {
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

stateResult_t rvWeaponJKXSaber::State_Raise( const stateParms_t &parms ) {
	SetStatus( WP_RISING );
	SetState( "Idle", parms.blendFrames );
	return SRESULT_DONE;
}

stateResult_t rvWeaponJKXSaber::State_Lower( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXSaber::State_Idle( const stateParms_t &parms ) {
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
		 gameLocal.time < owner->spawnArgs.GetInt( "jkx_saber_stagger_until" ) ||
		 gameLocal.time < owner->spawnArgs.GetInt( "jkx_saber_parry_until" ) ) {
		return SRESULT_WAIT;
	}
	if ( !owner->spawnArgs.GetBool( "jkx_saber_active", "1" ) ) {
		// Outcast ignites during the attack, so its windup owns the torso.
		owner->spawnArgs.SetBool( "jkx_saber_active", true );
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

stateResult_t rvWeaponJKXSaber::State_Fire( const stateParms_t &parms ) {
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
	if ( !jkx::SaberOffenseSupported( rank ) || !owner->spawnArgs.GetBool( "jkx_saber_active", "1" ) ||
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
			 ( authored && !owner->StartJKXSaberAttackPose( attack ) ) ) {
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
	swing.Sample( *owner, rank, origin, tip, damage, 1.0f, true );
	if ( !swing.IsActive( ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

const char *rvWeaponJKXSaber::SelectSpecial( int style, idVec3 &velocity ) const {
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
	if ( owner->spawnArgs.GetInt( "jkx_force_jump_level" ) < 2 || crouch ||
		 ( owner->usercmd.upmove <= 0 && current.z <= 0 ) || gameLocal.time - lastGroundTime > 500 ) {
		return NULL;
	}
	if ( style == 3 && phase != PHASE_NONE && owner->usercmd.upmove > 0 &&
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
	velocity   = forward * 150.0f;
	velocity.z = idMath::ClampFloat( 50.0f, 400.0f,
									 ( 250.0f / 64.0f ) * ( targetBounds[ 1 ].z - targetBounds[ 0 ].z ) +
										 1.5f * ( target->GetPhysics( )->GetOrigin( ).z - physics->GetOrigin( ).z ) );
	return gameLocal.random.RandomInt( 2 ) == 0 ? "BOTH_JUMPFLIPSTABDOWN" : "BOTH_JUMPFLIPSLASHDOWN1";
}

bool rvWeaponJKXSaber::StartSpecial( const char *clip, const idVec3 &velocity, int rank ) {
	const phase_t previousPhase = phase;
	phase						= PHASE_SPECIAL;
	if ( !StartMove( clip, 100, true ) ) {
		phase = previousPhase;
		return false;
	}
	swing.Cancel( );
	if ( velocity.LengthSqr( ) > 0.0f ) {
		owner->GetPhysics( )->SetLinearVelocity( velocity );
	}
	swing.Begin( rank, gameLocal.time, owner->GetAnimator( )->AnimLength( actorAttack ) );
	StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

bool rvWeaponJKXSaber::StartMove( const char *clip, int blendMsec, bool fullBody ) {
	idAnimator *animator = owner->GetAnimator( );
	const int	anim	 = animator->GetAnim( clip );
	if ( anim == 0 || animator->AnimLength( anim ) <= 0 ||
		 !owner->StartJKXSaberAttackPose( anim, blendMsec, fullBody, actorAttack ) ) {
		gameLocal.Warning( "JKX saber cannot play %s", clip );
		return false;
	}
	actorAttack = anim;
	attackFullBody = fullBody;
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_MOVE %d %s %d fullBody=%d\n", int( phase ), clip, animator->AnimLength( anim ),
						  int( fullBody ) );
	}
	return true;
}

stateResult_t rvWeaponJKXSaber::AdvancePlayerAttack( ) {
	const int rank = OffenseRank( );
	if ( !jkx::SaberOffenseSupported( rank ) || !owner->spawnArgs.GetBool( "jkx_saber_active", "1" ) ||
		 !handMountReady || gameLocal.time < owner->spawnArgs.GetInt( "jkx_saber_stagger_until" ) ) {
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
			if ( ( phase == PHASE_STRIKE || phase == PHASE_TRANSITION ) && moveStyle >= 2 &&
				 owner->usercmd.upmove > 0 && owner->usercmd.forwardmove > 0 &&
				 gameLocal.time - pose->GetStartTime( ) <= 500 ) {
				idVec3		velocity;
				const char *special = SelectSpecial( moveStyle, velocity );
				if ( special != NULL && StartSpecial( special, velocity, rank ) ) {
					return SRESULT_WAIT;
				}
			}
			if ( swing.IsActive( ) ) {
				idVec3	base;
				idVec3	tip;
				trace_t solid;
				if ( TraceBlade( base, tip, solid ) && ( tip - base ).LengthSqr( ) > 0.01f ) {
					const float scale = phase == PHASE_STRIKE || phase == PHASE_SPECIAL ? 1.0f : 0.05f;
					swing.Sample( *owner, rank, base, tip, jkx::SaberStyleDamageDef( moveStyle ), scale, false );
				}
			}
			return SRESULT_WAIT;
		}
		if ( attackFullBody && phase == PHASE_SPECIAL ) {
			owner->StopJKXSaberAttackPose( actorAttack );
			actorAttack = 0;
		}
	}
	swing.Cancel( );
	const char *clip = NULL;
	if ( phase == PHASE_NONE ) {
		moveStyle  = jkx_saberStyle.GetInteger( );
		chainCount = 0;
		idVec3 velocity;
		clip = SelectSpecial( moveStyle, velocity );
		if ( clip != NULL ) {
			if ( StartSpecial( clip, velocity, rank ) ) {
				return SRESULT_WAIT;
			}
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		} else {
			strikeStart =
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
			phase = PHASE_START;
			clip  = va( "BOTH_S%d_S1_%s", moveStyle, jkx::SaberQuadrantName( strikeStart ) );
		}
	} else if ( phase == PHASE_START || phase == PHASE_TRANSITION ) {
		phase	  = PHASE_STRIKE;
		strikeEnd = jkx::SaberStrikeEnd( strikeStart );
		clip	  = va( "BOTH_A%d_%s_%s", moveStyle, jkx::SaberQuadrantName( strikeStart ),
						jkx::SaberQuadrantName( strikeEnd ) );
	} else if ( phase == PHASE_STRIKE && wsfl.attack && directionalInput && strikeEnd != jkx::SABER_B &&
				( moveStyle == 1 || chainCount <= ( moveStyle == 2 ? 2 + gameLocal.random.RandomInt( 4 ) : 2 ) ) ) {
		strikeStart = jkx::SaberStrikeDirection( owner->usercmd.forwardmove, owner->usercmd.rightmove, strikeEnd );
		if ( strikeStart == strikeEnd ) {
			strikeEnd = jkx::SaberStrikeEnd( strikeStart );
			clip	  = va( "BOTH_A%d_%s_%s", moveStyle, jkx::SaberQuadrantName( strikeStart ),
							jkx::SaberQuadrantName( strikeEnd ) );
		} else {
			phase = PHASE_TRANSITION;
			clip  = va( "BOTH_T%d_%s_%s", moveStyle, jkx::SaberQuadrantName( strikeEnd ),
						jkx::SaberQuadrantName( strikeStart ) );
		}
	} else if ( phase == PHASE_STRIKE ) {
		phase = PHASE_RETURN;
		clip  = va( "BOTH_R%d_%s_S1", moveStyle, jkx::SaberQuadrantName( strikeEnd ) );
	} else {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	// Outcast keeps locomotion on the legs if the player is moving, ducking
	// or jumping. With neutral grounded input the attack drives both channels.
	const bool fullBody = cmd.forwardmove == 0 && cmd.rightmove == 0 && cmd.upmove == 0 &&
						  owner->GetPhysics( )->HasGroundContacts( ) && !owner->IsCrouching( ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "jkx_roll_until" ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "jkx_takeoff_until" ) &&
						  gameLocal.time >= owner->spawnArgs.GetInt( "jkx_landing_until" );
	if ( !StartMove( clip, 100, fullBody ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	swing.Begin( rank, gameLocal.time, animator->AnimLength( actorAttack ) );
	if ( phase == PHASE_STRIKE ) {
		++chainCount;
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	return SRESULT_WAIT;
}
