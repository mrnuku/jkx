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
	const char *boot = actor.spawnArgs.GetString( "snd_footstep" );
	return trace.c.material && trace.c.material->GetSurfaceType( ) == SURFTYPE_METAL
			   ? actor.spawnArgs.GetString( "snd_footstep_metal", boot )
			   : boot;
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
	// Academy MP traces the floor even in liquid. PM_Footsteps
	// issues the separate splash from bobCycle. Only the campaign
	// substitutes a water cue for the animated foot contact.
	if ( !gameLocal.isMultiplayer ) {
		if ( actor.IsType( idPlayer::Type ) ) {
			water = static_cast<idPhysics_Player *>( static_cast<idPlayer &>( actor ).GetPlayerPhysics( ) )
						->GetWaterLevel( );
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
	switch ( trace.c.material ? trace.c.material->GetSurfaceType( ) : SURFTYPE_NONE ) {
		case SURFTYPE_METAL:
			return heavy ? "metal_run" : "metal_step";
		case SURFTYPE_WOOD:
			return heavy ? "wood_run" : "wood_walk";
		case SURFTYPE_PLASTIC:
			return heavy ? "rug_run" : "rug_step";
		default:
			return heavy ? "stone_run" : "stone_step";
	}
}

static bool PlayerFootsteps( idActor &actor, const idEventDef *command ) {
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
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
		const bool right = command == &EV_FootstepRight || command == &EV_HeavyRightFoot;
		// Older converted gait clips supplied no side or weight.
		const bool heavy = command == &EV_HeavyRightFoot || command == &EV_HeavyLeftFoot ||
						   ( command == &EV_Footstep && !idStr::Icmpn( clip, "BOTH_RUN", 8 ) );
		cue				 = FootstepForSurfaceJK3( actor, right, heavy, water );
	} else if ( variant == gameVariant_t::JK2MP ) {
		cue = FootstepForSurfaceJK2MP( actor, clip );
	} else {
		// Outcast SP animsounds.cfg can queue boots or clanks during wall
		// maneuvers and death poses, independent of walkable ground.
		if ( actor.GetPhysics( )->HasGroundContacts( ) ) {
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
