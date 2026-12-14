#pragma once

#include "../OutcastRandom.h"

namespace jkx {

idVec3 ThrownAimPoint( idActor &actor, const idVec3 &hand, const idVec3 &forward, float distance );

bool HandleHiltImpact( idActor &owner, const trace_t &trace, const idVec3 &direction, bool lit );

inline idVec3 OutcastActorOrigin( const idActor &actor ) {
	idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	origin.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	return origin;
}

inline bool SaberWristObstructed( idActor &actor, const idVec3 &base, trace_t &trace ) {
	gameLocal.TracePoint( &actor, trace, OutcastActorOrigin( actor ), base, CONTENTS_SOLID, &actor );
	return trace.fraction < 1.0f;
}

inline void TraceHeldBlade( idActor &actor, const idVec3 &base, const idVec3 &direction, float length,
							trace_t &trace ) {
	if ( SaberWristObstructed( actor, base, trace ) ) {
		// CG_AddSaberBlade shortens the blade without producing a blade impact.
		trace			  = { };
		trace.fraction	  = 1.0f;
		trace.c.entityNum = ENTITYNUM_NONE;
		trace.endpos	  = base + direction * Min( length, 0.1f );
		return;
	}
	gameLocal.TracePoint( &actor, trace, base, base + direction * length, MASK_SOLID, &actor );
}

inline bool SaberThrowHand( idActor &actor, idVec3 &hand ) {
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( "rhand" );
	idMat3				axis;
	return joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, hand, axis );
}

inline bool ClearSaberLaunch( idActor &actor, const idVec3 &hand ) {
	const idClipModel hull( ( idTraceModel( idBounds( vec3_origin ).Expand( 3.0f ) ) ) );
	const idVec3	  origin = OutcastActorOrigin( actor );
	trace_t			  clearance;
	gameLocal.TracePoint( &actor, clearance, origin, hand, MASK_SOLID, &actor );
	return clearance.fraction == 1.0f &&
		   !gameLocal.Contents( &actor, origin, NULL, mat3_identity, MASK_SOLID, &actor ) &&
		   !gameLocal.Contents( &actor, hand, &hull, mat3_identity, MASK_SOLID, &actor );
}

inline idActor *ThrownSaberEnemy( idActor &owner, idEntity *enemy, const idVec3 &hand, const idVec3 &position,
								  bool traceTargets ) {
	const idVec3 origin = OutcastActorOrigin( owner );
	idVec3		 eye;
	idMat3		 view;
	owner.GetViewPos( eye, view );
	const idVec3 forward = idAngles( 0.0f, view[ 0 ].ToYaw( ), 0.0f ).ToForward( );
	idEntity	*entities[ MAX_GENTITIES ];
	const int	 count = gameLocal.EntitiesTouchingBounds( &owner, idBounds( position ).Expand( 400.0f ), CONTENTS_BODY,
														   entities, MAX_GENTITIES );
	const pvsHandle_t pvs		 = gameLocal.pvs.SetupCurrentPVS( owner.GetPVSAreas( ), owner.GetNumPVSAreas( ) );
	idActor			 *best		 = NULL;
	float			  bestRating = 0.0f;
	for ( int i = -1; i < count; ++i ) {
		idEntity *entity = i < 0 ? enemy : entities[ i ];
		if ( entity == NULL || entity == best || !entity->IsType( idActor::Type ) || entity->health <= 0 ||
			 entity->IsHidden( ) || entity->fl.notarget ) {
			continue;
		}
		idActor		*candidate = static_cast<idActor *>( entity );
		const idVec3 target	   = OutcastActorOrigin( *candidate );
		if ( candidate->team == owner.team || ( target - hand ).LengthSqr( ) > Square( 400.0f ) ) {
			continue;
		}
		const idVec3 offset = target - origin;
		if ( i >= 0 && !gameLocal.pvs.InCurrentPVS( pvs, candidate->GetPVSAreas( ), candidate->GetNumPVSAreas( ) ) ) {
			continue;
		}
		const bool distant =
			offset.x * offset.x + offset.y * offset.y > Square( 256.0f ) || idMath::Fabs( offset.z ) > 384.0f;
		if ( distant && offset * view[ 0 ] <= 0.0f ) {
			continue;
		}
		// G_ClearLOS tests SPOT_ORIGIN first and falls back to the target's head.
		if ( i >= 0 || distant ) {
			const bool originVisible = owner.CanSeeFrom( eye, target, false );
			const bool headVisible	 = ( !originVisible || traceTargets ) && owner.CanSeeFrom( eye, candidate, false );
			if ( traceTargets && i >= 0 ) {
				gameLocal.Printf( "DUEL_THROW_SIGHT t=%d actor=%s designated=%s candidate=%s origin=%d head=%d\n",
								  gameLocal.time, owner.GetName( ), enemy ? enemy->GetName( ) : "",
								  candidate->GetName( ), int( originVisible ), int( headVisible ) );
			}
			if ( !originVisible && !headVisible ) {
				continue;
			}
		}
		idVec3		direction = target - position;
		const float distance  = direction.Normalize( );
		const float rating	  = ( 1.0f - distance / 400.0f ) * ( forward * direction );
		if ( i < 0 || rating > bestRating ) {
			best	   = candidate;
			bestRating = rating;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return best;
}

inline bool HasEquippedSaber( const idEntity &actor ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		const int slot = static_cast<const idPlayer &>( actor ).GetCurrentWeapon( );
		return idStr::Icmp( actor.spawnArgs.GetString( va( "def_weapon%d", slot ) ), "weapon_saber" ) == 0;
	}
	return actor.spawnArgs.GetBool( "saber_equipped" );
}

// WP_SaberImpact consumes one bounce first, then charges the extra out-of-PVS cost.
inline bool BounceReturningHilt( idActor &owner, idEntity &solid, const trace_t &impact, const idVec3 &hand,
								 bool returning, bool debug, idVec3 &position, float &command, int &remaining ) {
	if ( remaining != 0 ) {
		--remaining;
		if ( remaining <= 0 ) {
			if ( debug ) {
				gameLocal.Printf( "DUEL_HILT_EXHAUST t=%d actor=%s solid=%s\n", gameLocal.time, owner.GetName( ),
								  solid.GetName( ) );
			}
			return false;
		}
		const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( position );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, hand );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			remaining -= 25;
		}
		if ( debug ) {
			gameLocal.Printf( "DUEL_HILT_BOUNCE t=%d actor=%s visible=%d remaining=%d solid=%s\n", gameLocal.time,
							  owner.GetName( ), int( visible ), remaining, solid.GetName( ) );
		}
	}
	const float impactDistance = ( position - hand ).Length( );
	trace_t		clearance;
	gameLocal.TraceBounds( &owner, clearance, position, position + 10.0f * impact.c.normal,
						   idBounds( vec3_origin ).Expand( 3.0f ), MASK_SOLID, &owner );
	position = clearance.endpos;
	if ( impactDistance > 0.0f ) {
		command = Max( 0.0f, impactDistance - 50.0f );
	}
	if ( debug ) {
		gameLocal.Printf(
			"DUEL_THROW_WALL t=%d actor=%s returning=%d distance=%.2f command=%.2f clearance=%.2f solid=%s\n",
			gameLocal.time, owner.GetName( ), int( returning ), impactDistance, command,
			( position - impact.endpos ).Length( ), solid.GetName( ) );
	}
	return true;
}

// Outcast shortens the return command each update and never commands a point beyond the hilt.
inline float ReturningHiltDistance( float command, const idVec3 &hand, const idVec3 &hilt ) {
	return Min( Max( 0.0f, command - 25.0f ), ( hand - hilt ).Length( ) );
}

inline float HiltSpinSpeed( int rank ) {
	return rank >= 3 ? 1200.0f : ( rank == 2 ? 800.0f : 600.0f );
}

// The converted blade extends along negative socket X. WP_RunSaber stops the spin on return.
inline idAngles FlyingHiltAngles( bool returning, const idVec3 &forward, float launchYaw, float spin, int age ) {
	if ( returning ) {
		return ( -forward ).ToAngles( );
	}
	return idAngles( 0.0f, launchYaw + 180.0f + MS2SEC( age ) * spin, 0.0f );
}

inline idAngles LooseHiltAngles( const idDict &state ) {
	return state.GetAngles( "throw_angles" ) +
		   state.GetAngles( "throw_spin" ) * MS2SEC( gameLocal.time - state.GetInt( "throw_spin_time" ) );
}

inline void SetLooseHiltSpin( idDict &state, const idAngles &angles, float yawSpeed ) {
	state.Delete( "throw_bounce_elapsed" );
	idAngles spin;
	spin.pitch = jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	spin.roll  = jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	spin.yaw   = yawSpeed != 0.0f ? yawSpeed : jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	state.SetAngles( "throw_angles", angles );
	state.SetAngles( "throw_spin", spin );
	state.SetInt( "throw_spin_time", gameLocal.time );
}

// CG_SaberHumSoundForEnt selects the hum from the wielder's class and team.
inline const char *SaberHumSample( const idActor &owner ) {
	const char *type = owner.spawnArgs.GetString( "npc_class", owner.GetEntityDefName( ) );
	if ( !idStr::Icmp( type, "desann" ) ) {
		return "sound/jk2/saberhum2.wav";
	}
	if ( !idStr::Icmp( type, "luke" ) ) {
		return "sound/jk2/saberhum5.wav";
	}
	if ( owner.IsType( idPlayer::Type ) || !idStr::Icmp( type, "kyle" ) ) {
		return "sound/jk2/saberhum4.wav";
	}
	return owner.team == TEAM_STROGG ? "sound/jk2/saberhum3.wav" : "saber_hum";
}

inline void UpdateHeldSaberHum( const idActor &owner, idEntity *model, bool active, const char *loop = NULL ) {
	if ( model == NULL || model->spawnArgs.GetBool( "heldSaberHum" ) == active ) {
		return;
	}
	if ( active ) {
		const char *sample	 = loop && *loop ? loop : SaberHumSample( owner );
		int			duration = 0;
		if ( !model->StartSoundShader( declManager->FindSound( sample ), SND_CHANNEL_BODY3, SSF_LOOPING, false,
									   &duration ) ) {
			return;
		}
		model->spawnArgs.SetBool( "heldSaberHum", true );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_HELD_HUM t=%d actor=%s sample=%s duration=%d\n", gameLocal.time, owner.GetName( ),
							  sample, duration );
		}
	} else {
		model->StopSound( SND_CHANNEL_BODY3, false );
		model->spawnArgs.Delete( "heldSaberHum" );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_HELD_HUM t=%d actor=%s stopped=1\n", gameLocal.time, owner.GetName( ) );
		}
	}
}

// Outcast CG_General gives the moving hilt its own positional loop.
inline void StopFlightSound( idDict &state ) {
	const int index = state.GetInt( "hiltLoopEmitter" );
	if ( index == 0 ) {
		return;
	}
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index );
	if ( emitter != NULL ) {
		emitter->Free( true );
	}
	state.Delete( "hiltLoopEmitter" );
	state.Delete( "hiltLoopSample" );
}

inline void UpdateFlightSound( idActor &owner, const idVec3 &position, int rank, bool returning ) {
	idDict		 &state	 = owner.spawnArgs;
	const char	 *sample = returning ? SaberHumSample( owner )
									 : va( "sound/jk2/saberspin%d.wav", rank == 1	? 3
																		: rank == 2 ? 2
																					: 1 );
	idSoundWorld *world	 = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( world == NULL ) {
		return;
	}
	const int		index	= state.GetInt( "hiltLoopEmitter" );
	idSoundEmitter *emitter = index ? world->EmitterForIndex( index ) : NULL;
	if ( emitter == NULL ) {
		emitter = world->AllocSoundEmitter( );
		state.SetInt( "hiltLoopEmitter", emitter->Index( ) );
		state.Delete( "hiltLoopSample" );
	}
	const soundShaderParms_t overrides = { };
	emitter->UpdateEmitter( position, 0, &overrides );
	if ( idStr::Cmp( state.GetString( "hiltLoopSample" ), sample ) != 0 ) {
		const int duration =
			emitter->StartSound( declManager->FindSound( sample ), SND_CHANNEL_BODY3, 0.0f, SSF_LOOPING );
		state.Set( "hiltLoopSample", sample );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_FLIGHT_SOUND t=%d actor=%s sample=%s origin=%s duration=%d\n", gameLocal.time,
							  owner.GetName( ), sample, position.ToString( 2 ), duration );
		}
	}
}

// The hilt's render model has no sound emitter of its own.
inline void PlayHiltSound( const idActor &owner, const idVec3 &position, const char *sample ) {
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( world == NULL ) {
		return;
	}
	const idSoundShader		*shader	   = declManager->FindSound( sample );
	idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
	const soundShaderParms_t overrides = { };
	emitter->UpdateEmitter( position, 0, &overrides );
	const int duration = emitter->StartSound( shader, SND_CHANNEL_ANY );
	emitter->Free( false );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_HILT_SOUND t=%d owner=%s sample=%s origin=%s duration=%d\n", gameLocal.time,
						  owner.GetName( ), sample, position.ToString( 2 ), duration );
	}
}

// WP_SaberDrop uses gravity and G_BounceMissile's half-speed bounce.
inline bool StepDroppedHilt( idActor &owner, idDict &state, idVec3 &position, idVec3 &velocity, bool lit ) {
	// G_BounceMissile dates the new trajectory from impactTime - 10.
	const int elapsed = state.GetInt( "throw_bounce_elapsed" );
	state.Delete( "throw_bounce_elapsed" );
	const int	 frame	 = gameLocal.time - gameLocal.previousTime;
	const float	 dt		 = MS2SEC( frame + elapsed );
	const idVec3 gravity = gameLocal.GetGravity( );
	trace_t		 impact;
	gameLocal.TraceBounds( &owner, impact, position, position + dt * ( velocity + gravity * ( 0.5f * dt ) ),
						   idBounds( vec3_origin ).Expand( 3.0f ), MASK_SOLID, &owner );
	position = impact.endpos;
	const int hitOffset = int( frame * impact.fraction );
	velocity += gravity * MS2SEC( elapsed + hitOffset );
	if ( impact.fraction >= 1.0f ) {
		return false;
	}
	if ( HandleHiltImpact( owner, impact, velocity.ToNormal( ), lit ) ) {
		return false;
	}
	const idVec3 normal = impact.c.normal;
	PlayHiltSound( owner, position, va( "sound/jk2/bounce%d.wav", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ) );
	velocity		= ( velocity - 2.0f * ( velocity * normal ) * normal ) * 0.5f;
	idAngles angles = LooseHiltAngles( state );
	if ( normal.z > 0.7f && velocity.z < 40.0f ) {
		velocity.Zero( );
		// The MD5 socket already points along X. Retail adds 90 degrees for its upright hilt model.
		angles.pitch = 0.0f;
		state.SetAngles( "throw_angles", angles );
		state.SetAngles( "throw_spin", ang_zero );
		return true;
	}
	idAngles spin;
	spin.pitch = jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	spin.yaw   = jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	spin.roll  = jk2::RandomInteger( gameLocal.random, 601 ) - 300;
	state.SetAngles( "throw_angles", angles );
	state.SetAngles( "throw_spin", spin );
	state.SetInt( "throw_spin_time", gameLocal.time );
	state.SetInt( "throw_bounce_elapsed", frame - hitOffset + 10 );
	position += normal;
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_HILT_BOUNCE t=%d owner=%s previous=%d fraction=%.6f base=%s velocity=%s gravity=%s\n",
						  gameLocal.time, owner.GetName( ), gameLocal.previousTime, impact.fraction,
						  position.ToString( 4 ), velocity.ToString( 4 ), gravity.ToString( 4 ) );
	}
	return false;
}

// Outcast checks from the actor's axis at wrist height so a hand posed through a wall cannot catch the hilt.
inline void TraceSaberCatch( idActor &actor, const idVec3 &hand, trace_t &trace, bool &startSolid ) {
	idVec3 axisPoint = actor.GetPhysics( )->GetOrigin( );
	axisPoint.z		 = hand.z;
	gameLocal.TracePoint( &actor, trace, axisPoint, hand, MASK_SOLID, &actor );
	startSolid = gameLocal.Contents( &actor, axisPoint, NULL, mat3_identity, MASK_SOLID, &actor ) != 0;
}

inline bool HasActiveSaber( const idEntity &actor ) {
	return actor.spawnArgs.GetBool( "saber_active" ) && HasEquippedSaber( actor );
}

inline const idDict *SaberHiltDefinition( const idAnimatedEntity &hilt ) {
	return gameLocal.FindEntityDefDict( hilt.spawnArgs.GetString( "throw_hilt_def", "weapon_saber" ), false );
}

inline bool SaberHiltSocket( idAnimatedEntity &hilt, const idDict &definition, idVec3 &offset, idMat3 &socket ) {
	const bool			configured = definition.FindKey( "blade1_joint" ) != NULL;
	const jointHandle_t joint	   = hilt.GetAnimator( )->GetJointHandle(
		definition.GetString( configured ? "blade1_joint" : "saber_flash_joint" ) );
	idVec3				local;
	idMat3				localAxis;
	idMat3				flash;
	if ( joint == INVALID_JOINT || !hilt.GetAnimator( )->GetJointTransform( joint, gameLocal.time, local, localAxis ) ||
		 !definition.GetMatrix( configured ? "blade1_axis" : "saber_flash_axis", NULL, flash ) ) {
		return false;
	}
	socket = flash * localAxis;
	offset = local + definition.GetVector( configured ? "blade1_origin" : "saber_flash_origin" ) * localAxis;
	return true;
}

// WP_SaberDrop reads currentAngles. A newly spawned hilt has zero model rotation.
inline bool InitDisarmAngles( idActor &owner, idAnimatedEntity &hilt ) {
	if ( owner.spawnArgs.FindKey( "saberLastFlightAngles" ) ) {
		return true;
	}
	const idDict *definition = SaberHiltDefinition( hilt );
	idVec3		  offset;
	idMat3		  socket;
	if ( definition == NULL || !SaberHiltSocket( hilt, *definition, offset, socket ) ) {
		return false;
	}
	owner.spawnArgs.SetAngles( "saberLastFlightAngles", socket.ToAngles( ) );
	return true;
}

// Place the authored socket at the flight origin. The blade extends along its negative X axis.
inline bool SaberFlightModel( idAnimatedEntity &hilt, const idDict &definition, const idVec3 &position,
							  const idAngles &angles, renderEntity_t &model, idVec3 &base, idMat3 &bladeAxis ) {
	idVec3 socketOffset;
	idMat3 socket;
	if ( !SaberHiltSocket( hilt, definition, socketOffset, socket ) ) {
		return false;
	}
	bladeAxis					  = angles.ToMat3( );
	model						  = *hilt.GetRenderEntity( );
	model.axis					  = socket.Transpose( ) * bladeAxis;
	model.origin				  = position - socketOffset * model.axis;
	model.suppressSurfaceInViewID = 0;
	model.allowSurfaceInViewID	  = 0;
	model.weaponDepthHackInViewID = 0;
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_FLIGHT_AXIS t=%d hilt=%s angles=%s socket=%s position=%s\n", gameLocal.time,
						  hilt.GetName( ), angles.ToString( 2 ), bladeAxis[ 0 ].ToString( 3 ), position.ToString( 4 ) );
	}
	base						  = position;
	return true;
}

// Player and NPC blades share the same local illumination, including throws.
inline void ClearSaberLight( qhandle_t &handle ) {
	if ( handle != -1 ) {
		gameRenderWorld->FreeLightDef( handle );
		handle = -1;
	}
}

inline void PresentSaberLight( qhandle_t &handle, const idVec3 &base, const idVec3 &tip, float extension,
							   const idVec3 &tint, int viewID = 0 ) {
	const float		  amount = idMath::ClampFloat( 0.0f, 1.0f, extension );
	const idMaterial *shader = declManager->FindMaterial( "lights/saber", false );
	if ( g_perfTest_weaponNoFX.GetBool( ) || amount <= 0.0f || ( tip - base ).LengthSqr( ) < 0.0001f ||
		 shader == NULL || shader->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearSaberLight( handle );
		return;
	}
	const float	  radius = 32.0f + 368.0f * amount;
	const idVec3  rgb	 = tint * ( 0.65f * amount );
	renderLight_t light	 = { };
	light.origin		 = ( base + tip ) * 0.5f;
	light.axis			 = mat3_identity;
	light.pointLight	 = true;
	light.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
	light.shader		 = shader;
	light.lightRadius.Set( radius, radius, radius );
	light.allowLightInViewID				  = viewID;
	light.shaderParms[ SHADERPARM_RED ]		  = rgb.x;
	light.shaderParms[ SHADERPARM_GREEN ]	  = rgb.y;
	light.shaderParms[ SHADERPARM_BLUE ]	  = rgb.z;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	// Only the blue blade has a pale crest in the shared hum cycle.
	light.shaderParms[ SHADERPARM_DIVERSITY ] = tint == idVec3( 0.20f, 0.50f, 1.0f ) ? 0.25f : 0.0f;
	if ( handle == -1 ) {
		handle = gameRenderWorld->AddLightDef( &light );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "SABER_LIGHT handle=%d origin=%s radius=%.1f tint=%s view=%d\n", handle,
							  light.origin.ToString( ), double( radius ), tint.ToString( ), viewID );
		}
	} else {
		gameRenderWorld->UpdateLightDef( handle, &light );
	}
}

constexpr float SABER_CORE_TINT	  = 0.20f;
constexpr int	SABER_BLADE_PARTS = 4;
const idVec3	SABER_RED_TINT( 1.0f, 0.25f, 0.20f );

inline void ClearSaberBlade( qhandle_t ( &handles )[ SABER_BLADE_PARTS ] ) {
	for ( qhandle_t &handle : handles ) {
		if ( handle != -1 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}
}

inline void PresentSaberBlade( qhandle_t ( &bladeHandles )[ SABER_BLADE_PARTS ], int entityNumber, int viewID,
							   const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const idMaterial *gradient,
							   const renderView_t *view, float radiusScale = 1.0f ) {
	const idVec3 white( 1.0f, 1.0f, 1.0f );
	const idVec3 core	  = white + ( tint - white ) * SABER_CORE_TINT;
	const float	 widths[] = { 7.0f, 4.0f, 2.2f };
	const idVec3 colors[] = { tint * 0.18f, tint * 0.65f, core };
	for ( int i = 0; i < 3; ++i ) {
		renderEntity_t beam			 = { };
		beam.allowSurfaceInViewID	 = viewID;
		beam.weaponDepthHackInViewID = viewID;
		beam.entityNum				 = entityNumber;
		beam.origin					 = base;
		beam.axis					 = mat3_identity;
		beam.hModel					 = renderModelManager->FindModel( "_beam" );
		beam.customShader			 = gradient;
		beam.noShadow				 = true;
		beam.noSelfShadow			 = true;
		beam.bounds					 = idBounds( vec3_origin );
		beam.bounds.AddPoint( tip - base );
		beam.bounds.ExpandSelf( 4.0f * radiusScale );
		for ( int component = 0; component < 3; ++component ) {
			beam.shaderParms[ component ]						  = colors[ i ][ component ];
			beam.shaderParms[ SHADERPARM_BEAM_END_X + component ] = tip[ component ];
		}
		beam.shaderParms[ SHADERPARM_ALPHA ]	  = 1.0f;
		beam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = widths[ i ] * radiusScale;
		if ( bladeHandles[ i ] == -1 ) {
			bladeHandles[ i ] = gameRenderWorld->AddEntityDef( &beam );
		} else {
			gameRenderWorld->UpdateEntityDef( bladeHandles[ i ], &beam );
		}
	}
	const idMaterial *tipMaterial = declManager->FindMaterial( "jkx/saber/hot_tip", false );
	if ( tipMaterial != NULL && view != NULL ) {
		renderEntity_t cap							= { };
		cap.allowSurfaceInViewID					= viewID;
		cap.weaponDepthHackInViewID					= viewID;
		cap.entityNum								= entityNumber;
		cap.origin									= tip;
		cap.axis									= view->viewaxis;
		cap.hModel									= renderModelManager->FindModel( "_sprite" );
		cap.customShader							= tipMaterial;
		cap.noShadow								= true;
		cap.bounds									= idBounds( vec3_origin ).Expand( 2.0f );
		cap.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	= 1.7f;
		cap.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = 1.7f;
		cap.shaderParms[ SHADERPARM_RED ]			= core.x;
		cap.shaderParms[ SHADERPARM_GREEN ]			= core.y;
		cap.shaderParms[ SHADERPARM_BLUE ]			= core.z;
		if ( bladeHandles[ 3 ] == -1 ) {
			bladeHandles[ 3 ] = gameRenderWorld->AddEntityDef( &cap );
		} else {
			gameRenderWorld->UpdateEntityDef( bladeHandles[ 3 ], &cap );
		}
	} else if ( bladeHandles[ 3 ] != -1 ) {
		gameRenderWorld->FreeEntityDef( bladeHandles[ 3 ] );
		bladeHandles[ 3 ] = -1;
	}
}

} // namespace jkx
