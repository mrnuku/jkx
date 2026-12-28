// Copyright (C) 2026 JKX
#include "Footstep.h"

// Keep the virtual call so idAI still executes its authored footstep callback.
// The command belongs to this synchronous dispatch only, including nested events.
void idActor::FootstepCommand( const idEventDef &command ) {
	const idEventDef *previous = footstepCommand;
	footstepCommand			   = &command;
	FootStep( );
	footstepCommand = previous;
}

void idActor::Event_LeftFoot( ) {
	FootstepCommand( EV_FootstepLeft );
}

void idActor::Event_RightFoot( ) {
	FootstepCommand( EV_FootstepRight );
}

void idActor::Event_HeavyLeftFoot( ) {
	FootstepCommand( EV_HeavyLeftFoot );
}

void idActor::Event_HeavyRightFoot( ) {
	FootstepCommand( EV_HeavyRightFoot );
}

namespace jkx {
idCVar cg_footsteps( "cg_footsteps", "3", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
					 "Academy foot contacts: 0 off, 1 sound, 2 effects, 3 prints, 4 prints on all surfaces", 0, 4 );

static void FootstepVisualJK3( idActor &actor, const trace_t &trace, bool right, bool heavy ) {
	const int level = cg_footsteps.GetInteger( );
	if ( level < 2 || ( gameLocal.isMultiplayer && !gameLocal.isClient && !gameLocal.isListenServer ) ||
		 trace.c.normal.LengthSqr( ) == 0.0f ) {
		return;
	}
	const terrainStep_t *step = TerrainStep( trace.c.material );
	if ( FootstepEffect( level, step && step->contact ) ) {
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, step->contact, false ), trace.endpos,
							  trace.c.normal.ToMat3( ), false, vec3_origin, false );
	}
	if ( !FootstepMark( level, step && step->soft ) ) {
		return;
	}
	// Raven projects most campaign prints vertically to avoid twisting
	// them on slopes. Multiplayer keeps the contact normal.
	idVec3 normal = trace.c.normal;
	if ( !gameLocal.isMultiplayer && normal.z > 0.5f ) {
		normal.Set( 0.0f, 0.0f, 1.0f );
	}

	// CG_ImpactMark constructs the unrotated T axis by projecting the
	// least parallel cardinal axis into the contact plane. Express its S
	// axis in ProjectDecal's basis before applying the legs' yaw.
	int axis = 0;
	for ( int i = 1; i < 3; ++i ) {
		if ( idMath::Fabs( normal[ i ] ) < idMath::Fabs( normal[ axis ] ) ) {
			axis = i;
		}
	}
	const idVec3 side = normal.Cross( mat3_identity[ axis ] );
	idVec3		 left;
	idVec3		 down;
	( -normal ).NormalVectors( left, down );
	const float angle =
		-idMath::ATan( side * down, side * left ) - DEG2RAD( actor.GetRenderEntity( )->axis[ 0 ].ToYaw( ) );
	const char *material = heavy ? ( right ? "jk3/movement/footstep_heavy_r" : "jk3/movement/footstep_heavy_l" )
								 : ( right ? "jk3/movement/footstep_r" : "jk3/movement/footstep_l" );
	// ProjectDecal reserves zero for a random orientation.
	gameLocal.ProjectDecal( trace.endpos, -normal, 20.0f, true, 12.0f, material,
							angle == 0.0f ? idMath::TWO_PI : angle );
}

static bool FootstepJoint( idActor &actor, const char *name, idVec3 &point, idMat3 &axis ) {
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( name );
	return joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, point, axis );
}

static const char *FootstepForSurfaceJK2MP( idActor &actor, const char *clip ) {
	// CG_FootstepForSurface traces along the body rather than straight down
	// so a wall runner can still plant a foot on a vertical surface.
	if ( !actor.GetPhysics( )->HasGroundContacts( ) && idStr::Icmp( clip, "BOTH_WALL_RUN_LEFT" ) &&
		 idStr::Icmp( clip, "BOTH_WALL_RUN_RIGHT" ) ) {
		return NULL;
	}
	idVec3 lumbar;
	idVec3 pelvis;
	idMat3 axis;
	if ( !FootstepJoint( actor, "lower_lumbar", lumbar, axis ) || !FootstepJoint( actor, "pelvis", pelvis, axis ) ) {
		return NULL;
	}
	idVec3 down = pelvis - lumbar;
	if ( down.Normalize( ) == 0.0f ) {
		return NULL;
	}
	const idBounds bounds( idVec3( -15, -15, -24 ), idVec3( 15, 15, 40 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &actor, trace, lumbar, lumbar + down * 64.0f, bounds, MASK_PLAYERSOLID, &actor );
	if ( trace.fraction >= 1.0f || ( trace.c.material && ( trace.c.material->GetSurfaceFlags( ) & SURF_NOSTEPS ) ) ) {
		return NULL;
	}
	return BootStepJK2MP( actor.spawnArgs, trace.c.material );
}

static const char *FootstepForSurfaceJK3( idActor &actor, bool right, bool heavy, waterLevel_t &water ) {
	// CG_PlayerFootsteps uses the selected foot bolt. Where the source bolt
	// was a single-weight marker, its offset survived in the native rig data.
	idVec3 foot;
	idMat3 axis;
	if ( !FootstepJoint( actor, right ? "rtalus" : "ltalus", foot, axis ) ) {
		return NULL;
	}
	const idVec3		 ankle	 = foot;
	const idRenderModel *model	 = actor.GetAnimator( )->ModelHandle( );
	const idDict		*markers = gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false );
	const char			*marker	 = right ? "*r_leg_foot" : "*l_leg_foot";
	if ( markers && markers->GetInt( marker ) == 1 &&
		 !idStr::Icmp( markers->GetString( va( "%s_joint0", marker ) ), right ? "rtalus" : "ltalus" ) ) {
		foot += markers->GetVector( va( "%s_offset0", marker ) ) * axis;
	}
	idPhysics &physics = *actor.GetPhysics( );
	idVec3	   down	   = physics.GetGravityNormal( );
	if ( gameLocal.isMultiplayer ) {
		foot -= down * 15.0f;
	} else {
		// SP follows the animated leg. The MD5 rig retains the tibia and
		// ankle but does not store Ghoul2's foot bolt orientation.
		idVec3 knee;
		if ( FootstepJoint( actor, right ? "rtibia" : "ltibia", knee, axis ) && knee != ankle ) {
			down = ankle - knee;
			down.Normalize( );
		}
		foot -= down * 8.0f;
	}
	const idBounds bounds( idVec3( -7, -7, 0 ), idVec3( 7, 7, 2 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &actor, trace, foot, foot + down * 32.0f, bounds, MASK_PLAYERSOLID, &actor );
	if ( trace.fraction >= 1.0f ) {
		return NULL;
	}
	actor.spawnArgs.SetInt( "last_step_time", gameLocal.time );
	FootstepVisualJK3( actor, trace, right, heavy );
	// Academy MP traces the floor even in liquid. PM_Footsteps
	// issues the separate splash from bobCycle. Retain the native
	// water contact for NPCs and shallow open surfaces without a volume.
	if ( !gameLocal.isMultiplayer ) {
		if ( actor.IsType( idPlayer::Type ) ) {
			water = static_cast<idPhysics_Player *>( static_cast<idPlayer &>( actor ).GetPlayerPhysics( ) )
						->GetWaterLevel( );
			if ( water != WATERLEVEL_NONE ) {
				// CG_PlayerFootsteps still samples the floor. PM_Footsteps owns
				// the water cue separately, once per stride crossing.
				return GroundStepJK3( trace.c.material, heavy );
			}
		} else if ( physics.IsInWater( ) ) {
			water = WATERLEVEL_FEET;
		}
		bool wading = water >= WATERLEVEL_WAIST;
		if ( !wading ) {
			// A shallow stream can be an open patch. Point contents only detects closed volumes.
			const idVec3 &feet	  = physics.GetOrigin( );
			const idVec3 &gravity = physics.GetGravityNormal( );
			trace_t		  surface;
			gameLocal.TracePoint( &actor, surface, feet - gravity * 32.0f, feet, CONTENTS_WATER, &actor );
			if ( surface.fraction < 1.0f && surface.c.normal * gravity < 0.0f ) {
				// PM_SetWaterHeight: knees are 16 units below the 24-unit actor origin.
				water  = WATERLEVEL_FEET;
				wading = ( feet - surface.endpos ) * gravity > 8.0f;
			}
		}
		if ( wading ) {
			return "water_wade_0";
		}
		if ( water == WATERLEVEL_FEET ) {
			return heavy ? "water_run" : "water_walk";
		}
	}
	return GroundStepJK3( trace.c.material, heavy );
}

static bool PlayerFootsteps( idActor &actor, const idEventDef *command ) {
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	// Mute the contact itself on hidden NPCs, leaving the server AI callback intact.
	if ( actor.IsHidden( ) && actor.IsType( idAI::Type ) &&
		 ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP ) ) {
		return true;
	}
	if ( variant == gameVariant_t::NONE || actor.GetAnimator( )->GetJointHandle( "lower_lumbar" ) == INVALID_JOINT ) {
		return false;
	}
	if ( actor.IsInVehicle( ) || ( gameLocal.isClient && !gameLocal.isNewFrame ) ||
		 actor.spawnArgs.GetInt( "last_step_time", "-1" ) == gameLocal.time ) {
		return true;
	}
	const char	*clip	 = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const char	*cue	 = NULL;
	waterLevel_t water	 = WATERLEVEL_NONE;
	const bool	 academy = variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
	if ( academy ) {
		if ( !cg_footsteps.GetInteger( ) ) {
			return true;
		}
		const bool right = command == &EV_FootstepRight || command == &EV_HeavyRightFoot;
		// Older converted gait clips supplied no side or weight.
		const bool heavy = command == &EV_HeavyRightFoot || command == &EV_HeavyLeftFoot ||
						   ( command == &EV_Footstep && !idStr::Icmpn( clip, "BOTH_RUN", 8 ) );
		cue				 = FootstepForSurfaceJK3( actor, right, heavy, water );
	} else if ( variant == gameVariant_t::JK2MP ) {
		cue = FootstepForSurfaceJK2MP( actor, clip );
	} else {
		// CG_PlayerAnimSounds suppresses keyframed contacts for first-person
		// Kyle, who hears EV_FOOTSTEP and EV_FOOTSTEP_METAL instead.
		if ( FirstPersonKyle( actor ) ) {
			return true;
		}
		// Outcast SP animsounds.cfg can queue boots or clanks during wall
		// maneuvers and death poses, independent of walkable ground.
		if ( actor.GetPhysics( )->HasGroundContacts( ) &&
			 !( actor.IsType( idPlayer::Type ) && actor.GetPhysics( )->IsInWater( ) ) ) {
			actor.spawnArgs.SetInt( "last_step_time", gameLocal.time );
			return false;
		}
		cue = actor.spawnArgs.GetString( "snd_footstep" );
	}
	if ( !cue || !*cue ) {
		return true;
	}
	const idSoundShader *shader = declManager->FindSound( academy ? va( "jk3/steps/%s", cue ) : cue, false );
	if ( shader ) {
		// Full-body animation can service the same command on both channels.
		actor.spawnArgs.SetInt( "last_step_time", gameLocal.time );
		const bool played = actor.StartSoundShader( shader, SND_CHANNEL_BODY, 0, false, NULL );
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_STEP time=%d clip=%s cue=%s water=%d played=%d actor=%s\n", gameLocal.time, clip,
							  cue, int( water ), played, actor.GetName( ) );
		}
	}
	return true;
}
} // namespace jkx
