#include "../../weapon/SaberPickup.h"

jkxNPC::arenaHilt_t::~arenaHilt_t( ) {
	if ( handle != -1 && gameRenderWorld ) {
		gameRenderWorld->FreeEntityDef( handle );
	}
}

bool jkxNPC::PoseHiltJK3MP( int slot, const idDict &def ) {
	const char		   *model = def.GetString( "hilt" );
	const jointHandle_t hand  = animator.GetJointHandle( slot ? "lhang_tag_bone" : "rhang_tag_bone" );
	if ( !*model || hand == INVALID_JOINT ) {
		return false;
	}
	if ( !arenaHilts[ slot ].get( ) ) {
		arenaHilts[ slot ].reset( new arenaHilt_t );
	}
	arenaHilt_t &hilt = *arenaHilts[ slot ];
	if ( !hilt.pose.ModelDef( ) || idStr::Icmp( hilt.pose.ModelDef( )->GetName( ), model ) ) {
		if ( !hilt.pose.SetModel( model ) ) {
			return false;
		}
	}
	return GetJointWorldTransform( hand, gameLocal.time, hilt.origin, hilt.axis );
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

// Sample the same hand and hilt joints on the server and the replica. The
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
	if ( !viewer || !spawnArgs.FindKey( "saber" ) ) {
		return;
	}
	const bool visible = !aifl.dead && !IsHidden( ) && viewer->GetInstance( ) == GetInstance( );
	for ( int slot = 0; slot < 2; ++slot ) {
		const idDict *def = visible ? ArenaHiltDefinition( spawnArgs, slot ) : NULL;
		if ( !def || !PoseHiltJK3MP( slot, *def ) ) {
			arenaHilts[ slot ].reset( );
			continue;
		}
		arenaHilt_t	  &hilt					  = *arenaHilts[ slot ];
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
		for ( int blade = 0; blade < count; ++blade ) {
			const int index = slot * 8 + blade;
			idVec3	  base;
			idVec3	  tip;
			if ( !spawnArgs.GetBool( "saber_active" ) ||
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
			const idVec3 tint = jkx::SaberNameTint( spawnArgs.GetString( slot ? "saberColor2" : "saberColor", "red" ) );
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

void jkxNPC::JediFlightUpdateJK3MP( ) {
	jkx::saberFlight_t &flight = jediFlightJK3MP;
	if ( !flight.rank || !gameLocal.isServer ) {
		return;
	}
	const int	  now	  = gameLocal.time;
	const int	  elapsed = now - flight.launchTime;
	const idDict *def	  = ArenaHiltDefinition( spawnArgs, 0 );
	const bool	  cancel  = health <= 0 || IsHidden( ) || !def ||
							jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER || !PoseHiltJK3MP( 0, *def );
	if ( !cancel && elapsed < 100 ) {
		return;
	}
	const idVec3 hand	   = cancel ? vec3_origin : arenaHilts[ 0 ]->origin;
	const float	 distance  = ( hand - flight.position ).Length( );
	const bool	 returning = flight.returning;
	const idVec3 previous  = flight.velocity;
	if ( cancel || flight.Catch( now, distance ) ) {
		if ( cancel ) {
			flight = jkx::saberFlight_t( );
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
