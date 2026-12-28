// Copyright (C) 2026 JKX
#include "../../weapon/SaberPickup.h"
#include "../../weapon/SaberWrist.h"
#include "../../mp/DeadSaber.h"
#include "../../mp/SaberGuard.h"
#include "../../mp/SaberActivation.h"

jkxNPC::arenaHilt_t::~arenaHilt_t( ) {
	if ( handle != -1 && gameRenderWorld ) {
		gameRenderWorld->FreeEntityDef( handle );
	}
}

bool jkxNPC::PoseHiltJK3MP( int slot, const idDict &def ) {
	const char *model = def.GetString( "hilt" );
	if ( !*model ) {
		return false;
	}
	// Release the render handle and all blade trails before replacing the
	// animator whose joints they reference.
	if ( arenaHilts[ slot ].get( ) && arenaHilts[ slot ]->pose.ModelDef( ) &&
		 idStr::Icmp( arenaHilts[ slot ]->pose.ModelDef( )->GetName( ), model ) ) {
		arenaHilts[ slot ].reset( );
	}
	if ( !arenaHilts[ slot ].get( ) ) {
		arenaHilts[ slot ].reset( new arenaHilt_t );
	}
	arenaHilt_t &hilt = *arenaHilts[ slot ];
	if ( !hilt.pose.ModelDef( ) && !hilt.pose.SetModel( model ) ) {
		return false;
	}
	// G_SaberModelSetup and CG_InitG2SaberData use the matching wrist
	// instead of the hand. The same attachment guides the return.
	if ( def.GetBool( "boltToWrist" ) ) {
		return jkx::SaberWristPose( *this, slot, hilt.origin, hilt.axis );
	}
	const jointHandle_t hand = animator.GetJointHandle( slot ? "lhang_tag_bone" : "rhang_tag_bone" );
	return hand != INVALID_JOINT && GetJointWorldTransform( hand, gameLocal.time, hilt.origin, hilt.axis );
}

static const idDict *ArenaHiltDefinition( const idDict &args, int slot ) {
	const char *name = args.GetString( slot ? "saber2" : "saber" );
	return *name ? gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false ) : NULL;
}

static bool ArenaBladePoseJK3MP( idAnimator &pose, const idVec3 &origin, const idMat3 &basis, const idDict *def,
								 int blade, idVec3 &base, idVec3 &tip ) {
	idVec3 offset;
	idMat3 axis;
	if ( !jkx::SaberPoseSocket( pose, *def, offset, axis, blade ) ) {
		return false;
	}
	const float length = def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
	base			   = origin + offset * basis;
	tip				   = base - ( axis[ 0 ] * basis ) * length;
	return length > 0;
}

// Sample the same attachment and hilt joints on the server and the replica. The
// server sweep must never depend on an interpolated view or a render handle.
bool jkxNPC::ArenaBladeJK3MP( int index, idVec3 &base, idVec3 &tip ) {
	if ( index < 0 || index >= 16 || !spawnArgs.GetBool( "saber_active" ) ) {
		return false;
	}
	const int	  slot	= index / 8;
	const int	  blade = index % 8 + 1;
	const idDict *def	= ArenaHiltDefinition( spawnArgs, slot );
	if ( !jkx::NPCHeldBladeJK3MP( index, spawnArgs.GetInt( "saberHolstered" ), jediFlightJK3MP.rank != 0,
								  *spawnArgs.GetString( "saber2" ) != 0 ) ||
		 !def || blade > def->GetInt( "numBlades", "1" ) || !PoseHiltJK3MP( slot, *def ) ) {
		return false;
	}
	arenaHilt_t &hilt = *arenaHilts[ slot ];
	return ArenaBladePoseJK3MP( hilt.pose, hilt.origin, hilt.axis, def, blade, base, tip );
}

void jkxNPC::PresentHiltsJK3MP( ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer && !IsNetworkReplica( ) ) {
		// Dedicated server poses are still needed by the authoritative sweep.
		return;
	}
	const bool visible = jkx::ShowHiltsJK3MP( viewer && viewer->GetInstance( ) == GetInstance( ), fl.networkStale,
											  aifl.dead, IsHidden( ), *spawnArgs.GetString( "saber" ) != 0 );
	for ( int slot = 0; slot < 2; ++slot ) {
		const idDict *def = visible && ( slot || !jediRetrieveAfter ) ? ArenaHiltDefinition( spawnArgs, slot ) : NULL;
		if ( !def || !PoseHiltJK3MP( slot, *def ) ) {
			arenaHilts[ slot ].reset( );
			continue;
		}
		arenaHilt_t &hilt = *arenaHilts[ slot ];
		if ( !slot && jediFlightJK3MP.rank ) {
			PoseFlightJK3MP( hilt, *def );
		}
		renderEntity_t model				  = { };
		model.entityNum						  = entityNumber;
		model.hModel						  = hilt.pose.ModelDef( )->ModelHandle( );
		model.customSkin					  = jediCloakSkin;
		model.origin						  = hilt.origin;
		model.axis							  = hilt.axis;
		model.shaderParms[ SHADERPARM_RED ]	  = 1;
		model.shaderParms[ SHADERPARM_GREEN ] = 1;
		model.shaderParms[ SHADERPARM_BLUE ]  = 1;
		model.shaderParms[ SHADERPARM_ALPHA ] = 1;
		hilt.pose.GetJoints( &model.numJoints, &model.joints );
		model.bounds = model.hModel->Bounds( &model );
		if ( hilt.handle == -1 ) {
			hilt.handle = gameRenderWorld->AddEntityDef( &model );
		} else {
			gameRenderWorld->UpdateEntityDef( hilt.handle, &model );
		}
		const int count = idMath::ClampInt( 1, 8, def->GetInt( "numBlades", "1" ) );
		for ( int blade = 0; blade < 8; ++blade ) {
			const int index = slot * 8 + blade;
			idVec3	  base;
			idVec3	  tip;
			if ( blade >= count || !spawnArgs.GetBool( "saber_active" ) ||
				 !jkx::NPCHeldBladeJK3MP( index, spawnArgs.GetInt( "saberHolstered" ), false,
										  *spawnArgs.GetString( "saber2" ) != 0 ) ||
				 !ArenaBladePoseJK3MP( hilt.pose, hilt.origin, hilt.axis, def, blade + 1, base, tip ) ) {
				hilt.blades[ blade ].reset( );
				continue;
			}
			trace_t solid;
			gameLocal.TracePoint( this, solid, base, tip, MASK_SOLID, this );
			if ( solid.fraction <= 0 ) {
				hilt.blades[ blade ].reset( );
				continue;
			}
			if ( !hilt.blades[ blade ].get( ) ) {
				hilt.blades[ blade ].reset( new jkxSaberPresentation );
			}
			const float radius =
				def->GetFloat( va( "saberRadius%d", blade + 1 ), def->GetString( "saberRadius", "3" ) );
			const char *color = def->GetString( "saberColor", "red" );
			if ( blade ) {
				color = def->GetString( va( "saberColor%d", blade + 1 ), color );
			}
			const idVec3 tint = jkx::SaberNameTint( jkx::NPCBladeColorJK3MP(
				slot, spawnArgs.GetString( "saberColor" ), spawnArgs.GetString( "saber2Color" ), color ) );
			hilt.blades[ blade ]->Present(
				*this, base, solid.endpos, tint, 1.0f, 0, viewer->GetRenderView( ), solid.fraction >= 1.0f,
				arenaSaberMoves.get( ) && arenaSaberMoves->AttackingBlade( ), true, radius / 3.0f, index );
		}
	}
}

// The arena NPC issues the same alternate-fire command as a player. Check
// clearance before spending Force so a blocked attempt stays a legal attack.
bool jkxNPC::JediThrowJK3MP( idEntity &target ) {
	jkx::saberFlight_t &flight = jediFlightJK3MP;
	if ( flight.rank ) {
		return true;
	}
	const idDict *def = ArenaHiltDefinition( spawnArgs, 0 );
	if ( !def ||
		 !jkx::ThrowableJK3MP( spawnArgs.GetInt( "saberAnimLevel" ), def->GetBool( "throwable", "1" ),
							   def->GetBool( "singleBladeThrowable" ), def->GetInt( "numBlades", "1" ),
							   spawnArgs.GetInt( "saberHolstered" ) == 1 ) ||
		 !JediPowerAvailableJK3MP( "saberthrow" ) || !PoseHiltJK3MP( 0, *def ) ) {
		return false;
	}
	const idVec3 origin	 = jkx::OutcastActorOrigin( *this );
	idVec3		 forward = target.GetPhysics( )->GetAbsBounds( ).GetCenter( ) - origin;
	if ( !forward.Normalize( ) ) {
		return false;
	}
	trace_t hit;
	gameLocal.TraceBounds( this, hit, origin, origin + forward * 80.0f, idBounds( vec3_origin ).Expand( 3 ),
						   MASK_PLAYERSOLID, this );
	int energy = spawnArgs.GetInt( "forcePower", "100" );
	if ( hit.fraction < 1 || !flight.Launch( gameLocal.time, spawnArgs.GetInt( "force_saberthrow_level" ), energy ) ) {
		return false;
	}
	SaberActiveJK3MP( true, true );
	spawnArgs.SetInt( "forcePower", energy );
	spawnArgs.SetBool( "saberInFlight", true );
	spawnArgs.SetBool( "saberLeaving", true );
	flight.position	   = arenaHilts[ 0 ]->origin;
	flight.velocity	   = forward * 400.0f;
	flight.yaw		   = forward.ToYaw( );
	flight.turnTime	   = 0;
	jediFlightSyncTime = gameLocal.time;
	SendJediFlightJK3MP( -1 );
	return true;
}

bool jkxNPC::JediDetachHiltJK3MP( const idVec3 &base, const idVec3 &velocity, const idAngles &angles ) {
	jkxDeadSaber *part = jkxDeadSaber::MakeDeadSaber( *this, base, velocity, angles, true );
	if ( !part ) {
		return false;
	}
	jediDownedHilt			   = part;
	jediFlightSyncTime		   = gameLocal.time;
	jediRetrieveAfter		   = gameLocal.time + jkx::SABER_RETRIEVE_DELAY;
	jkx::saberFlight_t &flight = jediFlightJK3MP;
	// Disarm, unlike a throw, spends no Force and needs no throw rank.
	flight			  = jkx::saberFlight_t( );
	flight.rank		  = idMath::ClampInt( 1, 3, spawnArgs.GetInt( "force_saberthrow_level" ) );
	flight.launchTime = gameLocal.time;
	flight.position	  = base;
	flight.velocity	  = velocity;
	flight.yaw		  = angles.yaw;
	spawnArgs.SetBool( "saberInFlight", true );
	spawnArgs.SetBool( "saberLeaving", false );
	spawnArgs.SetBool( "saber_active", false );
	jkxSaberMoveController::UpdateFlightGuardMP( *this, base, false );
	ServerSendInstanceEvent( EVENT_SABER_OFF, NULL, false, -1 );
	SendJediFlightJK3MP( -1 );
	const char *cue = spawnArgs.GetString( "snd_saber_off", "saber_off" );
	part->StartSoundShader( declManager->FindSound( cue ), SND_CHANNEL_BODY, 0, true, NULL );
	return true;
}

bool jkxNPC::KnockSaberOutJK3MP( const idVec3 &base, const idVec3 &velocity, bool duelLoss ) {
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ||
		 !arenaSaberMoves.get( ) || jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ) {
		return false;
	}
	const idDict *primary = ArenaHiltDefinition( spawnArgs, 0 );
	if ( !primary || !jkx::SaberDisarmMP( jediFlightJK3MP.rank != 0, arenaSaberMoves->Paired( ),
										  primary->GetBool( "disarmable", "1" ), arenaSaberMoves->LockWeaponUntil( ),
										  gameLocal.time, duelLoss ) ) {
		return false;
	}
	if ( !PoseHiltJK3MP( 0, *primary ) ) {
		return false;
	}
	return JediDetachHiltJK3MP( base.Compare( vec3_origin ) ? arenaHilts[ 0 ]->origin : base, velocity,
								idAngles( 0, move.current_yaw, 0 ) );
}

bool jkxNPC::DeflectHiltJK3MP( idActor &defender ) {
	const jkx::saberFlight_t &flight = jediFlightJK3MP;
	if ( !gameLocal.isServer || !flight.rank || jediRetrieveAfter || health <= 0 ||
		 !spawnArgs.GetBool( "saber_active" ) ||
		 ( &defender != this &&
		   ( JediLockedJK3MP( ) || spawnArgs.GetInt( "saberLockTime" ) > gameLocal.time - 100 ) ) ) {
		return false;
	}
	// saberKnockDown only redirects a hilt knocked away by someone else.
	idVec3 velocity = flight.velocity;
	if ( defender.IsType( idPlayer::Type ) ) {
		velocity = static_cast<idPlayer &>( defender ).viewAngles.ToForward( ) * 200.0f;
	} else if ( &defender != this ) {
		idVec3 origin;
		idMat3 axis;
		defender.GetViewPos( origin, axis );
		velocity = axis[ 0 ] * 200.0f;
	}
	const idVec3   base		= flight.position;
	const idAngles angles	= jkx::FlyingHiltAngles( flight.returning, viewAxis[ 0 ], flight.yaw, 800.0f,
													 gameLocal.time - flight.launchTime );
	return JediDetachHiltJK3MP( base, velocity, angles );
}

void jkxNPC::JediFlightUpdateJK3MP( ) {
	jkx::saberFlight_t &flight = jediFlightJK3MP;
	if ( !flight.rank || !gameLocal.isServer ) {
		return;
	}
	const int	  now	  = gameLocal.time;
	const int	  elapsed = now - flight.launchTime;
	const idDict *def	  = ArenaHiltDefinition( spawnArgs, 0 );
	const bool	  cancel  = health <= 0 || IsHidden( ) || !def || !spawnArgs.GetInt( "saber_offense" ) ||
							jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER || !PoseHiltJK3MP( 0, *def );
	if ( jediRetrieveAfter ) {
		jkxDeadSaber *part = static_cast<jkxDeadSaber *>( jediDownedHilt.GetEntity( ) );
		if ( part ) {
			flight.position = part->GetPhysics( )->GetOrigin( );
			flight.velocity = part->Velocity( );
			if ( !cancel && !jkx::RetrieveSaberJK3MP( now, jediRetrieveAfter, jediAttackJK3MP ) ) {
				return;
			}
			part->BecomeInactive( TH_THINK );
			part->GetPhysics( )->SetContents( 0 );
			part->Hide( );
			part->PostEventMS( &EV_Remove, 0 );
		}
		jediDownedHilt	  = NULL;
		jediRetrieveAfter = 0;
		if ( !cancel ) {
			if ( move.moveCommand == MOVE_TO_POSITION ) {
				StopMove( MOVE_STATUS_DONE );
			}
			flight.launchTime = now;
			flight.BeginReturn( now );
			spawnArgs.SetBool( "saber_active", true );
			ServerSendInstanceEvent( EVENT_SABER_ON, NULL, false, -1 );
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/pull" ), SND_CHANNEL_BODY, 0, true, NULL );
			StartSoundShader( declManager->FindSound( spawnArgs.GetString( "snd_saber_on", "saber_on" ) ),
							  SND_CHANNEL_WEAPON, 0, true, NULL );
			jediFlightSyncTime = now;
			SendJediFlightJK3MP( -1 );
			return;
		}
	}
	if ( !cancel && !flight.returning && elapsed < 100 ) {
		return;
	}
	const idVec3 hand	   = cancel ? vec3_origin : arenaHilts[ 0 ]->origin;
	const float	 distance  = ( hand - flight.position ).Length( );
	const bool	 returning = flight.returning;
	const idVec3 previous  = flight.velocity;
	if ( cancel || flight.Catch( now, distance ) ) {
		if ( cancel ) {
			if ( health <= 0 && gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
				jkxDeadSaber::MakeDeadSaber( *this, flight.position, flight.velocity, idAngles( 0, flight.yaw, 0 ) );
			}
			flight			  = jkx::saberFlight_t( );
			flight.throwDelay = now + 500;
		} else {
			StartSoundShader( declManager->FindSound( "jk3/anim/weapons/saber/saber_catch" ), SND_CHANNEL_ANY, 0, true,
							  NULL );
		}
	} else if ( !returning &&
				flight.ShouldReturn( now, ( flight.position - jkx::OutcastActorOrigin( *this ) ).Length( ),
									 jediAltAttackJK3MP && GetEnemy( ) ) ) {
		flight.BeginReturn( now );
		if ( now >= jediFlightWound ) {
			JediFlightDamageJK3MP( ENTITYNUM_NONE, distance );
		}
	} else {
		const int speed = flight.SteeringSpeed( now, false, true, distance );
		// The first callback consumes a full FRAMETIME. Evaluate the old
		// trajectory before rotating it towards the next steering target.
		const int	 step	= !returning && elapsed - gameLocal.GetMSec( ) < 100 ? elapsed : gameLocal.GetMSec( );
		const idVec3 end	= flight.position + flight.velocity * MS2SEC( step );
		int			 direct = ENTITYNUM_NONE;
		if ( !returning ) {
			trace_t wall;
			idVec3	direction = flight.velocity;
			direction.Normalize( );
			if ( speed ) {
				gameLocal.TraceBounds( this, wall, flight.position, end + direction * 32.0f,
									   idBounds( idVec3( -24, -24, -8 ), idVec3( 24, 24, 8 ) ), MASK_PLAYERSOLID,
									   this );
			} else {
				gameLocal.TraceBounds( this, wall, flight.position, end, idBounds( vec3_origin ).Expand( 3 ),
									   MASK_PLAYERSOLID | jkxSaberMoveController::HELD_GUARD_CONTENTS, this );
			}
			if ( wall.fraction < 1 ) {
				direct = wall.c.entityNum;
			}
			if ( !speed || direct == ENTITYNUM_NONE ) {
				flight.position = wall.fraction < 1 ? wall.endpos : end;
			}
		} else {
			flight.position = end;
		}
		if ( now >= jediFlightWound ) {
			JediFlightDamageJK3MP( direct, distance );
		}
		if ( jediRetrieveAfter ) {
			return;
		}
		if ( !flight.returning && direct != ENTITYNUM_NONE ) {
			flight.BeginReturn( now );
		}
		if ( speed && returning == flight.returning ) {
			idVec3 aim = returning	   ? hand
						 : GetEnemy( ) ? GetEnemy( )->GetPhysics( )->GetAbsBounds( ).GetCenter( )
									   : flight.position + flight.velocity;
			aim -= flight.position;
			aim.Normalize( );
			flight.velocity = aim * speed;
		}
	}
	if ( jediRetrieveAfter ) {
		return;
	}
	spawnArgs.SetBool( "saberInFlight", flight.rank != 0 );
	spawnArgs.SetBool( "saberLeaving", flight.rank && !flight.returning );
	spawnArgs.SetFloat( "saberEntityDist",
						flight.rank ? ( flight.position - jkx::OutcastActorOrigin( *this ) ).Length( ) : 0.0f );
	// Replicate a straight throw before the replica exhausts its extrapolation
	// window. Always publish turns and catches in the authoritative frame.
	if ( !flight.rank || returning != flight.returning || now - jediFlightSyncTime >= 400 ||
		 !previous.Compare( flight.velocity, 0.1f ) ) {
		jediFlightSyncTime = now;
		SendJediFlightJK3MP( -1 );
	}
}

void jkxNPC::PoseFlightJK3MP( arenaHilt_t &hilt, const idDict &def ) {
	const jkx::saberFlight_t &flight = jediFlightJK3MP;
	const int  delta = gameLocal.isClient ? idMath::ClampInt( 0, 500, gameLocal.time - jediFlightSyncTime ) : 0;
	const bool spin	 = jkx::SaberSpinMP( true, flight.returning, ( hilt.origin - flight.position ).Length( ),
										 def.GetBool( "returnDamage" ), spawnArgs.GetInt( "saberHolstered" ) != 0 );
	hilt.origin		 = flight.position + flight.velocity * MS2SEC( delta );
	hilt.axis =
		jkx::FlyingHiltAngles( !spin, viewAxis[ 0 ], flight.yaw, 800.0f, Max( 0, gameLocal.time - flight.launchTime ) )
			.ToMat3( );
}
