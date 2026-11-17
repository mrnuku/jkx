#include "Game_local.h"
#include "ai/AI.h"
#include "MouseDroid.h"

CLASS_DECLARATION( idEntity, idJKXMouseDroid )
EVENT( EV_Touch, idJKXMouseDroid::Event_Touch )
EVENT( AI_JKXSetActor, idJKXMouseDroid::Event_JKXSetActor )
EVENT( AI_JKXStartNavGoal, idJKXMouseDroid::Event_StartNavGoal )
EVENT( AI_JKXNavGoalStatus, idJKXMouseDroid::Event_NavGoalStatus )
END_CLASS

idJKXMouseDroid::idJKXMouseDroid( ) {
	remoteVelocity.Zero( );
	walkSpeed		  = 180.0f;
	runSpeed		  = 300.0f;
	remoteCommandTime = -1;
	motorPlaying	  = false;
}

void idJKXMouseDroid::Spawn( ) {
	const idClipModel *clip = GetPhysics( )->GetClipModel( );
	if ( clip == NULL || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const idMat3 axis	= GetPhysics( )->GetAxis( );
	physicsObj.SetSelf( this );
	physicsObj.SetClipModel( new idClipModel( clip ), 1.0f );
	physicsObj.SetGravity( gameLocal.GetGravity( ) );
	physicsObj.SetOrigin( origin );
	physicsObj.SetAxis( axis );
	physicsObj.SetClipMask( MASK_MONSTERSOLID );
	physicsObj.SetContents( CONTENTS_BODY | CONTENTS_RENDERMODEL );
	physicsObj.SetMaxStepHeight( 8.0f );
	SetPhysics( &physicsObj );
	health								 = spawnArgs.GetInt( "health", "10" );
	fl.takedamage						 = health > 0;
	fl.neverDormant						 = true;
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	BecomeActive( TH_THINK | TH_PHYSICS );
}

bool idJKXMouseDroid::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	// The retail mesh is centered at the NPC origin (24 units above its feet).
	// This droid's physics origin is at the bottom of its hull.
	origin.Set( 0.0f, 0.0f, 24.0f );
	axis.Identity( );
	return true;
}

void idJKXMouseDroid::Save( idSaveGame *savefile ) const {
	savefile->WriteStaticObject( physicsObj );
	savefile->WriteFloat( walkSpeed );
	savefile->WriteFloat( runSpeed );
	if ( spawnArgs.GetBool( "jkx_mouse_scripted" ) ) {
		navGoal.Save( savefile );
	}
}

void idJKXMouseDroid::Restore( idRestoreGame *savefile ) {
	savefile->ReadStaticObject( physicsObj );
	RestorePhysics( &physicsObj );
	savefile->ReadFloat( walkSpeed );
	savefile->ReadFloat( runSpeed );
	if ( spawnArgs.GetBool( "jkx_mouse_scripted" ) ) {
		navGoal.Restore( savefile );
	}
	ClearRemoteCommand( );
	StopSound( SND_CHANNEL_BODY, false );
	motorPlaying = false;
}

void idJKXMouseDroid::SetRemoteCommand( float yaw, float forward, float right, bool run ) {
	idVec3 direction( forward, -right, 0.0f );
	if ( direction.LengthSqr( ) > 1.0f ) {
		direction.Normalize( );
	}
	const idMat3 axis = idAngles( 0.0f, yaw, 0.0f ).ToMat3( );
	remoteVelocity	  = direction * axis * ( run ? runSpeed : walkSpeed );
	remoteCommandTime = gameLocal.time;
	// The mouse has monster physics and derives directly from idEntity.
	physicsObj.SetAxis( axis );
	UpdateVisuals( );
}

void idJKXMouseDroid::ClearRemoteCommand( ) {
	remoteVelocity.Zero( );
	remoteCommandTime = -1;
}

void idJKXMouseDroid::Think( ) {
	if ( health > 0 ) {
		const bool		commanded = remoteCommandTime >= 0 && gameLocal.time - remoteCommandTime <= gameLocal.msec;
		idVec3			delta	  = commanded ? remoteVelocity * MS2SEC( gameLocal.msec ) : vec3_origin;
		const idEntity *goal	  = navGoal.GetEntity( );
		if ( !commanded && gameLocal.time < backAwayUntil ) {
			const float	 seconds = MS2SEC( gameLocal.msec );
			const float	 yaw	 = physicsObj.GetAxis( )[ 0 ].ToYaw( ) + 50.0f * seconds;
			const idMat3 axis	 = idAngles( 0.0f, yaw, 0.0f ).ToMat3( );
			physicsObj.SetAxis( axis );
			UpdateVisuals( );
			delta = -axis[ 0 ] * ( runSpeed * seconds );
		} else if ( !commanded && goal != NULL ) {
			const idVec3 start		 = physicsObj.GetOrigin( );
			const idVec3 destination = goal->GetPhysics( )->GetOrigin( );
			if ( start.Dist2XY( destination ) <= Square( 8.0f ) ) {
				navGoal = NULL;
			} else {
				idVec3	seek = destination;
				trace_t trace;
				gameLocal.TraceBounds( this, trace, start, idVec3( destination.x, destination.y, start.z ),
									   physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
				idAAS *aas = gameLocal.GetAAS( "aas32" );
				if ( trace.fraction < 1.0f && aas != NULL ) {
					const idBounds &search	  = aas->DefaultSearchBounds( );
					const int		startArea = aas->PointReachableAreaNum( start, search, AREA_REACHABLE_WALK );
					const int		goalArea  = aas->PointReachableAreaNum( destination, search, AREA_REACHABLE_WALK );
					if ( startArea != 0 && goalArea != 0 ) {
						idVec3 from = start;
						idVec3 to	= destination;
						aas->PushPointIntoAreaNum( startArea, from );
						aas->PushPointIntoAreaNum( goalArea, to );
						aasPath_t path;
						if ( aas->WalkPathToGoal( path, startArea, from, goalArea, to, TFL_WALK | TFL_AIR ) ) {
							seek = path.moveGoal;
						}
					}
				}
				idVec3 offset		 = seek - start;
				offset.z			 = 0.0f;
				const float distance = offset.Normalize( );
				if ( distance > 0.0f ) {
					physicsObj.SetAxis( idAngles( 0.0f, offset.ToYaw( ), 0.0f ).ToMat3( ) );
					UpdateVisuals( );
					delta = offset * Min( distance, runSpeed * MS2SEC( gameLocal.msec ) );
				}
			}
		}
		const idVec3 before = physicsObj.GetOrigin( );
		physicsObj.SetDelta( delta );
		RunPhysics( );
		const bool moving = before.Dist2XY( physicsObj.GetOrigin( ) ) > Square( 0.1f );
		if ( moving && !motorPlaying ) {
			const idSoundShader *motor = declManager->FindSound( "jkx_mouse_motor", false );
			if ( motor != NULL ) {
				StartSoundShader( motor, SND_CHANNEL_BODY, 0, false, NULL );
				motorPlaying = true;
			}
		} else if ( !moving && motorPlaying ) {
			StopSound( SND_CHANNEL_BODY, false );
			motorPlaying = false;
		}
		TouchTriggers( );
	}
	Present( );
}

void idJKXMouseDroid::Event_Touch( idEntity *other, trace_t *trace ) {
	const float walkableNormal = 0.7f;
	if ( other->IsType( idPlayer::Type ) && other->health > 0 && health > 0 && physicsObj.HasGroundContacts( ) &&
		 trace->c.normal * -physicsObj.GetGravityNormal( ) >= walkableNormal ) {
		// JK2 sends a zero-damage pain event for standing on a droid.
		Pain( other, other, 0, vec3_origin, INVALID_JOINT );
	}
}

bool idJKXMouseDroid::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	backAwayUntil = gameLocal.time + 100;
	return true;
}

void idJKXMouseDroid::Event_StartNavGoal( const char *goalName ) {
	navGoal = NULL;
	if ( health > 0 && goalName[ 0 ] != '\0' ) {
		for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL;
			  entity		   = entity->spawnNode.Next( ) ) {
			if ( idStr::Icmp( goalName, entity->spawnArgs.GetString( "jkx_navgoal_name" ) ) == 0 ) {
				navGoal = entity;
				break;
			}
		}
	}
	if ( navGoal.GetEntity( ) == NULL ) {
		gameLocal.Warning( "JKX mouse '%s' cannot reach unknown goal '%s'", GetName( ), goalName );
		idThread::ReturnInt( -1 );
		return;
	}
	Event_NavGoalStatus( goalName );
}

void idJKXMouseDroid::Event_NavGoalStatus( const char *goalName ) {
	const idEntity *goal = navGoal.GetEntity( );
	if ( health <= 0 ) {
		idThread::ReturnInt( -1 );
	} else if ( goal == NULL ) {
		idThread::ReturnInt( 1 );
	} else {
		idThread::ReturnInt( idStr::Icmp( goalName, goal->spawnArgs.GetString( "jkx_navgoal_name" ) ) == 0 ? 0 : -1 );
	}
}

void idJKXMouseDroid::Event_JKXSetActor( const char *field, float value ) {
	if ( health <= 0 || !( value > 0.0f && value <= 4096.0f ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( field, "SET_WALKSPEED" ) == 0 ) {
		walkSpeed = value;
	} else if ( idStr::Icmp( field, "SET_RUNSPEED" ) == 0 ) {
		runSpeed = value;
	} else {
		Event_JKXSetActorUnsupported( field, value );
		return;
	}
	idThread::ReturnInt( 1 );
}

void idJKXMouseDroid::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	health		  = 0;
	fl.takedamage = false;
	StopSound( SND_CHANNEL_BODY, false );
	motorPlaying = false;
	ClearRemoteCommand( );
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
	spawnArgs.Delete( "jkx_source_script_targetname" );
	const char *target = spawnArgs.GetString( "jkx_mouse_respawn_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateJKXNamedTargets( target, GetName( ), this );
	}
	PostEventMS( &EV_Remove, 0 );
}
