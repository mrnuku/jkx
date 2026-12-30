// Copyright (C) 2026 JKX
#include "../../script/Behavior.h"
#include "../../jk3mp/ai/NPCSpawner.h"
#include "../../sp/script/CinematicSpawner.h"
#include "../../sp/script/CameraEvents.h"
#include "../../sp/script/Equipment.h"
#include "../../sp/script/LocationPolicy.h"
#include "../../script/Association.h"

extern const idEventDef EV_Actor_CinematicHandProp;

static bool HasScriptBehavior( const idDict &args ) {
	// ICARUS_ValidEnt also promotes spawners carrying only BSET_SPAWN.
	if ( gameLocal.isMultiplayer && *args.GetString( "spawnscript" ) ) {
		return true;
	}
	const char *const keys[] = {
		"function",			"spawn_function",	"mover_use_function", "actor_use_function",	  "actor_pain_function",
		"pain_function",	"death_function",	"anger_function",	  "attack_function",	  "victory_function",
		"blocked_function", "ffdeath_function", "mindtrick_function", "ffire_function",		  "delayed_function",
		"awakescript",		"lostenemyscript",	"fleescript",		  "entity_spawn_function" };
	for ( const char *key : keys ) {
		if ( *args.GetString( key ) ) {
			return true;
		}
	}
	return false;
}

bool jkx::ScriptPoseJK3MP( const idEntity &entity ) {
	// Compute on both peers from initial map keys, before server-only
	// association or BSET replacement. The converter numbers tracks from 0.
	if ( !gameLocal.world || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || entity.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	return ScriptPoseJK3MP( *entity.spawnArgs.GetString( "source_script_targetname" ) != 0,
							HasScriptBehavior( entity.spawnArgs ) );
}

bool jkx::RoffReceiverJK3MP( const idEntity &entity ) {
	return ScriptPoseJK3MP( entity ) && *gameLocal.world->spawnArgs.GetString( "roff_0_name" ) != 0;
}

void jkx::AssociateScriptAlias( idEntity &entity ) {
	idDict &args = entity.spawnArgs;
	if ( !*args.GetString( "source_targetname" ) || *args.GetString( "source_script_targetname" ) ||
		 ( !gameLocal.isMultiplayer && entity.entityNumber == gameLocal.localClientNum ) ||
		 ( gameLocal.isMultiplayer && entity.GetGameTitle( ) != GAME_JK3 ) ) {
		return;
	}
	// BSET_USE can be cleared on exhaustion, long before the receiver
	// is freed. Clearing the behavior must not undo the initial association.
	if ( HasScriptBehavior( args ) ) {
		args.Set( "scriptOriginalAlias", args.GetString( "source_targetname" ) );
	}
}

void jkx::InitScriptEntity( idEntity &entity ) {
	// G_SpawnGEntityFromSpawnVars associates the owner before BSET_SPAWN.
	// NPCs run their own spawn behavior when the spawner creates the actor.
	AssociateScriptAlias( entity );
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	const char *callback = entity.spawnArgs.GetString( "entity_spawn_function" );
	if ( *callback ) {
		if ( const function_t *function = FindTargetScript( callback, entity ) ) {
			RunTargetScript( function, &entity, callback, entity );
		}
	}
}

static const char *ActorScriptAlias( const idEntity &entity ) {
	const idDict &args = entity.spawnArgs;
	if ( gameLocal.isMultiplayer && entity.GetGameTitle( ) != jkx::GAME_JK3 ) {
		return "";
	}
	if ( args.FindKey( "scriptOriginalAlias" ) ) {
		return args.GetString( "scriptOriginalAlias" );
	}
	const char *alias  = args.GetString( "source_script_targetname" );
	const char *target = args.GetString( "source_targetname" );
	return jkx::ScriptAlias( gameLocal.isMultiplayer ? jkx::GAME_JK3 : gameLocal.CampaignTitle( ),
							 !gameLocal.isMultiplayer && entity.entityNumber == gameLocal.localClientNum, alias, target,
							 !*alias && *target && HasScriptBehavior( args ) );
}

bool jkx::MatchesScriptAlias( const idEntity &entity, const char *name ) {
	return !idStr::Icmp( ActorScriptAlias( entity ), name );
}

static bool SetScriptCount( idDict &args, const char *value ) {
	// Preserve the original count for target_counter's bounce reset.
	const char *key		  = args.FindKey( "counter_remaining" ) ? "counter_remaining" : "count";
	const float increment = jkx::ScriptIncrement( value );
	if ( !( increment >= -2147483648.0f && increment < 2147483648.0f ) ) {
		return false;
	}
	const double count =
		increment ? double( args.GetInt( key ) ) + int( increment ) : double( strtol( value, NULL, 10 ) );
	if ( !( count >= -2147483648.0 && count <= 2147483647.0 ) ) {
		return false;
	}
	args.SetInt( key, int( count ) );
	return true;
}

static const char *ScriptTargetKey( idEntity &owner, const char *field ) {
	if ( !idStr::Icmp( field, "SET_TARGETNAME" ) ) {
		return "source_targetname";
	}
	if ( !idStr::Icmp( field, "SET_TARGET" ) ) {
		// NPC_spawn fires the spawner's target after its final spawn. Only
		// the spawned actor inherits NPC_target as its own death target.
		if ( !gameLocal.isMultiplayer && owner.IsType( jkxCinematicSpawner::Type ) ) {
			return "source_spawn_target";
		}
		return !gameLocal.isMultiplayer && owner.IsType( jkxNPC::Type ) ? "source_death_target" : "source_target";
	}
	if ( !idStr::Icmp( field, "SET_TARGET2" ) ) {
		return gameLocal.isMultiplayer							? ""
			   : owner.spawnArgs.FindKey( "counter_remaining" ) ? "counter_target2"
																: "source_target2";
	}
	if ( !idStr::Icmp( field, "SET_PAINTARGET" ) ) {
		return gameLocal.isMultiplayer ? "" : owner.IsType( jkxEmplaced::Type ) ? "source_paintarget" : "paintarget";
	}
	if ( !idStr::Icmp( field, "SET_REMOVE_TARGET" ) ) {
		// Academy MP follows OpenJK's restored NPC target3 setter. The
		// original server only warned and left the map value unchanged.
		return owner.IsType( jkxNPC::Type ) ? "source_target3" : "";
	}
	return NULL;
}

// CTaskManager::Set reads the argument when the command executes. A failed
// GET never reaches the setter. An allocated but unset parm is empty.
static bool ReadScriptTextOperand( const idEntity &owner, const char *name, idStr &program ) {
	if ( !idStr::Icmpn( name, "SET_PARM", 8 ) ) {
		if ( !owner.spawnArgs.MatchPrefix( "source_parm" ) ) {
			return false;
		}
		const int slot = atoi( name + 8 );
		if ( slot < 1 || slot > 16 ) {
			return false;
		}
		program = owner.spawnArgs.GetString( va( "source_parm%d", slot ) );
	} else {
		idStr key;
		if ( ScriptVariable( owner, name, key ) != SCRIPT_STRING ) {
			return false;
		}
		program = gameLocal.world->spawnArgs.GetString( key );
	}
	return true;
}

// The script may supply a retail path, never a native function name. Only
// the converter may publish the public entry point for a new program.
static idStr FindBehaviorProgram( const idStr &program, const char *field ) {
	if ( program.IsEmpty( ) || !program.Icmp( "NULL" ) || !program.Icmp( "NONE" ) || !program.Icmp( "DEFAULT" ) ) {
		return "";
	}
	idStr path = program;
	path.BackSlashesToSlashes( );
	idStr key = "scriptBinding_";
	if ( path.Icmpn( "scripts/", 8 ) ) {
		key += "scripts/";
	}
	key += path;
	if ( !idStr::CheckExtension( path, ".ibi" ) ) {
		key += ".ibi";
	}
	const char *function = gameLocal.world->spawnArgs.GetString( key );
	if ( *function ) {
		return function;
	}
	const bool academy = gameLocal.world->GetGameTitle( ) == jkx::GAME_JK3;
	if ( !gameLocal.isClient &&
		 ( academy || ( !gameLocal.isMultiplayer && gameLocal.world->GetGameTitle( ) == jkx::GAME_JK2 ) ) ) {
		idStr file = academy ? "scripts/jk3/" : "scripts/jk2/";
		file += key.c_str( ) + strlen( "scriptBinding_scripts/" );
		file.SetFileExtension( "script" );
		file.ToLower( );
		idProgram &scripts = gameLocal.program;
		int		   index   = 0;
		while ( index < scripts.NumFilenames( ) && file.IcmpPath( scripts.GetFilename( index ) ) ) {
			++index;
		}
		if ( index < scripts.NumFilenames( ) || scripts.CompileFile( file, false ) ) {
			const unsigned keyHash = CRC32_BlockChecksum( file.c_str( ), file.Length( ) );
			const char	  *scope   = academy ? "jk3::" : "";
			if ( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_SPAWNSCRIPT" ) ) {
				const idStr spawn = va( "%sicarus_spawn_pk3_%08x", scope, keyHash );
				if ( scripts.FindFunction( spawn ) ) {
					return spawn;
				}
			}
			const idStr name = va( "%sicarus_pk3_%08x", scope, keyHash );
			if ( scripts.FindFunction( name ) ) {
				return name;
			}
		}
	}
	// A missing program must not leave the old callback armed.
	gameLocal.Warning( "ICARUS behavior '%s' was not linked for this map", program.c_str( ) );
	return "";
}

static const char *ScriptBehaviorKey( const idEntity &owner, const char *field ) {
	if ( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_SPAWNSCRIPT" ) &&
		 owner.spawnArgs.FindKey( "entity_spawn_function" ) ) {
		return "entity_spawn_function";
	}
	if ( const jkx::campaignBehaviorField_t *slot = jkx::CampaignBehaviorField( field ) ) {
		return slot->Binding( gameLocal.isMultiplayer );
	}
	if ( !idStr::Icmp( field, "SET_DELAYEDSCRIPT" ) ) {
		return "delayed_function";
	}
	if ( owner.IsType( jkxNPC::Type ) || owner.IsType( jkxCinematicSpawner::Type ) ||
		 owner.IsType( jkxNPCSpawner::Type ) ) {
		return "actor_use_function";
	}
	// A func_breakable keeps its own BSET_USE slot when promoted to
	// mover physics. Clearing it must disable the next brush activation.
	if ( owner.IsType( jkxBreakableBrush::Type ) ) {
		return "function";
	}
	if ( !gameLocal.isMultiplayer && owner.IsType( idMover_Binary::GetClassType( ) ) &&
		 owner.spawnArgs.FindKey( "mover_use_function" ) ) {
		return "mover_use_function";
	}
	return owner.IsType( idMover::GetClassType( ) ) ? "mover_use_function" : "function";
}

static bool TargetOperand( idEntity &owner, const char *source, idStr &result ) {
	const char *actual = NULL;
	if ( !idStr::Icmp( source, "SET_ENEMY" ) ) {
		const idEntity *enemy = ScriptEnemy( owner );
		actual				  = enemy ? jkx::ScriptTargetName( *enemy ) : NULL;
		if ( !actual || !*actual ) {
			return false;
		}
	} else if ( const char *key = ScriptBehaviorNameKey( source ) ) {
		const idKeyValue *entry = owner.spawnArgs.FindKey( key );
		if ( !entry || entry->GetValue( ).IsEmpty( ) ) {
			return false;
		}
		result = entry->GetValue( );
		return true;
	} else if ( !ReadScriptTarget( owner, source, actual ) ) {
		return ReadScriptTextOperand( owner, source, result );
	}
	if ( !actual ) {
		return false;
	}
	// Copy before writing. The destination may be the source key itself.
	result = actual;
	return true;
}

static bool ReadRegisterOperand( idEntity &owner, const char *source, int type, idStr &result ) {
	if ( type == SCRIPT_STRING ) {
		return TargetOperand( owner, source, result );
	}
	// CTaskManager::Get passes SET the six-place spelling even when the
	// eventual destination is a parm or a register of a different type.
	char text[ 160 ];
	if ( type == SCRIPT_VECTOR ) {
		idVec3 vector;
		if ( !ReadSpatialOperand( owner, source, vector, false ) ) {
			return false;
		}
		idStr::snPrintf( text, sizeof( text ), "%f %f %f", double( vector.x ), double( vector.y ), double( vector.z ) );
	} else {
		float number;
		if ( !ScriptComparisonValue( owner, source, number ) ) {
			return false;
		}
		idStr::snPrintf( text, sizeof( text ), "%f", double( number ) );
	}
	result = text;
	return true;
}

// Invoke the same SDK events used by literal SET instructions. Only a
// successful receiver assignment can be joined by an enclosing task.
static int ComputedActorOrder( idEntity &owner, const char *field, const char *value ) {
	if ( !idStr::Icmp( field, "SET_NAVGOAL" ) ) {
		if ( gameLocal.isMultiplayer ) {
			gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
			return jkx::COMPUTED_SET_COMPLETE;
		}
		if ( !owner.ProcessEvent( &AI_StartNavGoal, value ) ) {
			return jkx::COMPUTED_SET_FAILED;
		}
		const int status = gameLocal.program.GetReturnedInteger( );
		return status < 0 ? jkx::COMPUTED_SET_FAILED : status == 0 ? jkx::COMPUTED_SET_NAV : jkx::COMPUTED_SET_COMPLETE;
	}
	const bool view = !idStr::Icmp( field, "SET_VIEWTARGET" );
	if ( view || !idStr::Icmp( field, "SET_DYAW" ) || !idStr::Icmp( field, "SET_DPITCH" ) ) {
		if ( gameLocal.isMultiplayer ) {
			// The shipped Academy server assigns TID_ANGLE_FACE even though
			// the facing setters themselves are stubs.
			gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
			return jkx::COMPUTED_SET_FACING;
		}
		const bool called = view ? owner.ProcessEvent( &AI_ViewTarget, value )
								 : owner.ProcessEvent( &AI_SetActor, field, float( atof( value ) ) );
		return called && gameLocal.program.GetReturnedInteger( ) ? jkx::COMPUTED_SET_FACING : jkx::COMPUTED_SET_FAILED;
	}
	const idEventDef *play	= !idStr::Icmp( field, "SET_ANIM_UPPER" )	? &AI_PlayUpperAnim
							  : !idStr::Icmp( field, "SET_ANIM_LOWER" ) ? &AI_PlayLowerAnim
							  : !idStr::Icmp( field, "SET_ANIM_BOTH" )	? &AI_PlayBodyAnim
																		: NULL;
	const bool		  upper = !idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" );
	const bool		  both	= !idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" );
	if ( !play && !upper && !both && idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" ) ) {
		return -1;
	}
	const int previous = owner.spawnArgs.GetInt( "anim_task_serial" );
	bool	  called;
	if ( play ) {
		called = owner.ProcessEvent( play, value );
	} else {
		const int duration = gameLocal.isMultiplayer ? 0 : atoi( value );
		called = duration == -1 && ( upper || both ) ? owner.ProcessEvent( upper ? &AI_HoldUpperAnim : &AI_HoldAnim )
													 : owner.ProcessEvent( &AI_SetActor, field, float( duration ) );
	}
	// A rejected clip is acknowledged without taking the running pose.
	return called && gameLocal.program.GetReturnedInteger( ) && previous != owner.spawnArgs.GetInt( "anim_task_serial" )
			   ? jkx::COMPUTED_SET_ANIM
			   : jkx::COMPUTED_SET_COMPLETE;
}

// CG_G2PlayerAngles flattens the procedural spine and head before
// evaluating gaze or aim. Keep animation channels, eye blinks and IK.
static void SetNoAnglesJK3SP( idEntity &owner, bool enabled ) {
	owner.spawnArgs.SetBool( "script_no_angles", enabled );
	idAnimator *body = owner.IsType( idActor::Type ) ? owner.GetAnimator( ) : NULL;
	if ( !enabled || !body ) {
		return;
	}
	const char *const joints[] = { "cranium", "cervical", "thoracic", "upper_lumbar", "lower_lumbar" };
	for ( const char *name : joints ) {
		const jointHandle_t joint = body->GetJointHandle( name );
		if ( joint != INVALID_JOINT ) {
			body->SetJointAxis( joint, JOINTMOD_NONE, mat3_identity );
		}
	}
	owner.spawnArgs.Delete( "headBobActive" );
	owner.spawnArgs.Delete( "weapon_spine_applied" );
}

void idEntity::Event_SetScriptField( const char *field, const char *value ) {
	if ( !ScriptReceiver( *this ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( !gameLocal.isMultiplayer && gameLocal.world && !idStr::Icmp( field, "SET_END_SCREENDISSOLVE" ) ) {
		// Record intent before the scripted cut. Capturing at the start
		// command would already show the incoming camera.
		const bool arm	 = !idStr::Icmp( value, "arm" );
		idDict	  &state = gameLocal.world->spawnArgs;
		state.SetBool( "icarusDissolveArmed", arm );
		state.SetInt( "icarusDissolveStart", arm ? -1 : gameLocal.time );
		idThread::ReturnInt( 1 );
		return;
	}
	idStr destination, resolved;
	if ( !gameLocal.isMultiplayer && !idStr::Icmpn( field, "TAG:", 4 ) ) {
		// Read the receiver's current parameter before resolving the tag.
		// A failed lookup must leave the previous vector register intact.
		idVec3 point;
		if ( ( field[ 4 ] != 'O' && field[ 4 ] != 'A' ) || field[ 5 ] != ':' || !field[ 6 ] ||
			 !ReadRegisterOperand( *this, value, SCRIPT_STRING, resolved ) ||
			 !ComputedVectorOperand( *this, field[ 4 ], resolved, point ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		Event_TextVar( field + 6, 3, va( "%f %f %f", double( point.x ), double( point.y ), double( point.z ) ) );
		return;
	}
	const char *copiedSlot = NULL;
	const bool	fixed	   = !idStr::Icmpn( field, "VALUE:", 6 );
	if ( fixed || !idStr::Icmpn( field, "FIELD:", 6 ) ) {
		// Raven evaluates the destination first. Take copies before either
		// dictionary is modified, including self-assignment of a parm.
		const char mode = field[ 6 ];
		if ( !mode || field[ 7 ] != ':' || !field[ 8 ] ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( fixed ) {
			destination = field + 8;
		} else if ( !TargetOperand( *this, field + 8, destination ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
		field = destination.c_str( );
		const bool				  academy	= GetGameTitle( ) == jkx::GAME_JK3;
		const jkx::immediateSet_t immediate = jkx::ImmediateScriptField( field, academy, gameLocal.isMultiplayer );
		if ( fixed && immediate == jkx::immediateSet_t::Unsupported ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// Defer the value GET itself to the typed worker call. The VM keeps
		// the result in a local argument across polls and placement retries.
		if ( strchr( "VPXOASL", mode ) && !idStr::Icmp( field, "SET_TELEPORT_DEST" ) ) {
			idThread::ReturnInt( jkx::COMPUTED_SET_TELEPORT );
			return;
		}
		if ( ( mode == 'S' || mode == 'L' ) && !idStr::Icmp( field, "SET_LOCATION" ) ) {
			if ( gameLocal.isMultiplayer ) {
				gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
			}
			idThread::ReturnInt( gameLocal.isMultiplayer ? jkx::COMPUTED_SET_COMPLETE : jkx::COMPUTED_SET_LOCATION );
			return;
		}
		if ( mode == 'R' ) {
			float number;
			if ( idStr::Icmpn( value, "RANDOM:", 7 ) || !ScriptVectorComponent( *this, value, number ) ) {
				idThread::ReturnInt( 1 );
				return;
			}
			resolved = va( "%f", double( number ) );
			value	 = resolved.c_str( );
		} else if ( mode == 'X' || mode == 'O' || mode == 'A' ) {
			idVec3 point;
			if ( !ComputedVectorOperand( *this, mode, value, point ) ) {
				idThread::ReturnInt( 1 );
				return;
			}
			resolved = va( "%f %f %f", double( point.x ), double( point.y ), double( point.z ) );
			value	 = resolved.c_str( );
		} else if ( mode != 'L' && mode != 'P' ) {
			const int type = mode == 'F'   ? SCRIPT_FLOAT
							 : mode == 'S' ? SCRIPT_STRING
							 : mode == 'V' ? SCRIPT_VECTOR
										   : SCRIPT_REJECTED;
			if ( type == SCRIPT_REJECTED ) {
				idThread::ReturnInt( 0 );
				return;
			}
			if ( !ReadRegisterOperand( *this, value, type, resolved ) ) {
				idThread::ReturnInt( 1 );
				return;
			}
			if ( mode == 'S' && ScriptBehaviorNameKey( value ) ) {
				copiedSlot = ScriptBehaviorKey( *this, value );
			}
			value = resolved.c_str( );
		}
		if ( idStr::Icmpn( field, "SET_", 4 ) ) {
			Event_TextVar( field, 3, value );
			return;
		}
		if ( !idStr::Icmpn( field, "SET_PARM", 8 ) && jkx::ScriptParameterSlot( field + 8 ) ) {
			Event_SetScriptParm( jkx::ScriptParameterSlot( field + 8 ), value );
			return;
		}
		const bool enabled = !idStr::Icmp( value, "true" );
		if ( immediate != jkx::immediateSet_t::Unsupported ) {
			// Some Q3_Set cases test "true" and "false" independently.
			// In particular a numeric operand must not clear NOTARGET.
			if ( !enabled && jkx::ScriptRequiresBoolean( field, academy ) && idStr::Icmp( value, "false" ) ) {
				idThread::ReturnInt( 1 );
				return;
			}
			float argument = enabled ? 1.0f : 0.0f;
			switch ( immediate ) {
				case jkx::immediateSet_t::Lean:
					argument = float( jkx::ScriptLeanSP( value ) );
					break;
				case jkx::immediateSet_t::LockYaw:
					// AUTO samples the receiving NPC's current yaw, including
					// any turn between the declaration of a task and its DO.
					if ( !idStr::Icmp( value, "auto" ) || !idStr::Icmp( value, "off" ) ) {
						field	 = !idStr::Icmp( value, "auto" ) ? "SET_LOCKYAW_AUTO" : "SET_LOCKYAW_OFF";
						argument = 0.0f;
						break;
					}
					[[fallthrough]];
				case jkx::immediateSet_t::NpcScalar:
					argument = float( atof( value ) );
					break;
				case jkx::immediateSet_t::NpcInteger:
					argument = float( atoi( value ) );
					break;
				case jkx::immediateSet_t::Skin: {
					// Q3_Set changes the player model's surface bindings in place.
					// Leave animations, attachments and the previous skin intact on failure.
					idStr path = value;
					path.BackSlashesToSlashes( );
					path.ToLower( );
					if ( IsType( idActor::Type ) && !idStr::Icmpn( path, "models/players/", 15 ) &&
						 path.Find( ".." ) < 0 && idStr::CheckExtension( path, ".skin" ) ) {
						path.StripFileExtension( );
						const idDeclSkin *skin = declManager->FindSkin( "jk3/" + path, false );
						if ( skin ) {
							SetSkin( skin );
						} else {
							gameLocal.Warning( "Unregistered ICARUS skin '%s'", value );
						}
					}
					idThread::ReturnInt( 1 );
					return;
				}
				case jkx::immediateSet_t::WinterGear:
					jkx::SetWinterGearJK3SP( *this, enabled );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::NoAngles:
					SetNoAnglesJK3SP( *this, enabled );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::Face:
					// Hold times are seconds, including fractional GETs.
					argument = float( atof( value ) );
					break;
				case jkx::immediateSet_t::HandProp: {
					const char *prop = jkx::ScriptHandProp( field, value, academy );
					if ( !prop || !ProcessEvent( &EV_Actor_CinematicHandProp, jkx::ScriptPropHand( field ), prop ) ) {
						gameLocal.Warning( "JKX_ICARUS_UNKNOWN %s '%s'", field, value );
						idThread::ReturnInt( 0 );
					}
					return;
				}
				case jkx::immediateSet_t::Vehicle:
					// Academy uses the same USE path as a script command.
					// Boarding eligibility and a possible AT-ST exit still apply.
					Event_UseNamedTarget( value, field );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::SecurityKey:
					Event_SecurityKey( value );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::SaberHilt:
					// WP_SetSaber ignores a receiver without client state.
					idThread::ReturnInt(
						!IsType( idActor::Type ) ||
						jkx::SetScriptSaberJK3( static_cast<idActor &>( *this ), field[ 9 ] - '0', value ) );
					return;
				case jkx::immediateSet_t::Music: {
					// Q3_SetMusicState leaves the previous request intact for
					// a value outside DMSTable.
					if ( const char *state = jkx::ScriptMusicState( value ) ) {
						idEntity *score = gameLocal.FindEntity( "music_controller" );
						if ( !score ) {
							gameLocal.Warning( "JKX_MUSIC_CONTROLLER_MISSING" );
							idThread::ReturnInt( 0 );
							return;
						}
						score->spawnArgs.Set( "music_request", state );
					}
					idThread::ReturnInt( 1 );
					return;
				}
				case jkx::immediateSet_t::ServerWarning:
					// The shipped Academy server stubs complete the command.
					gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::Camera: {
					// Group membership belongs to the receiver. The tag and
					// vertical offset instead affect the current follow camera.
					idThread *thread = idThread::CurrentThread( );
					bool	  called = false;
					if ( thread ) {
						if ( !idStr::Icmp( field, "SET_CAMERA_GROUP" ) ) {
							called = thread->ProcessEvent( &EV_Thread_CameraGroup, this, value );
						} else if ( !idStr::Icmp( field, "SET_CAMERA_GROUP_TAG" ) ) {
							called = thread->ProcessEvent( &EV_Thread_CameraFollowTag, value );
						} else {
							called = thread->ProcessEvent( &EV_Thread_CameraFollowOffset, float( atof( value ) ) );
						}
					}
					if ( !called ) {
						idThread::ReturnInt( 0 );
					}
					return;
				}
				case jkx::immediateSet_t::Objective: {
					const int	action = jkx::ScriptObjectiveAction( field, academy );
					const char *id	   = action == jkx::OBJECTIVE_STATUS_TEXT ? jkx::ScriptStatusText( value )
										 : action == jkx::OBJECTIVE_CLEAR_ALL ? ""
																			  : value;
					if ( !id ) {
						gameLocal.Warning( "JKX_ICARUS_UNKNOWN %s '%s'", field, value );
						idThread::ReturnInt( 1 );
						return;
					}
					Event_Objective( id, action );
					return;
				}
				case jkx::immediateSet_t::ForceRank:
					argument = float( atoi( value ) );
					if ( !jkx::ForceRankSP( field, argument, academy, false ) ) {
						// Invalid ranks leave the old level and known bit intact.
						gameLocal.Warning( "JKX_ICARUS_UNKNOWN %s '%s'", field, value );
						idThread::ReturnInt( 1 );
						return;
					}
					break;
				case jkx::immediateSet_t::ActorValue:
					Event_SetScriptActorValue( field, argument );
					return;
				case jkx::immediateSet_t::Scale:
					if ( gameLocal.isMultiplayer ) {
						Event_SetScriptActorValue( field, float( atof( value ) ) );
					} else {
						Event_CrystalProperty( 0, float( atof( value ) ) );
					}
					return;
				case jkx::immediateSet_t::FullName:
					Event_SetScriptFullName( value );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::Clean:
					Event_CleanDamagingEnts( );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::Damage:
					Event_DamageEntity( float( atoi( value ) ) );
					idThread::ReturnInt( 1 );
					return;
				case jkx::immediateSet_t::CullRadius:
					argument = float( atof( value ) );
					break;
				case jkx::immediateSet_t::Weapon:
				case jkx::immediateSet_t::Item: {
					const bool weaponOrder = immediate == jkx::immediateSet_t::Weapon;
					const int  selection =
						weaponOrder ? jkx::ScriptWeaponOrderSP( value, academy ) : jkx::ScriptItemOrderSP( value );
					if ( selection < ( weaponOrder ? -1 : 0 ) ) {
						gameLocal.Warning( "JKX_ICARUS_UNKNOWN %s '%s'", field, value );
						idThread::ReturnInt( 1 );
						return;
					}
					argument = float( selection );
					break;
				}
				case jkx::immediateSet_t::ActorOrder:
					if ( !idStr::Icmp( field, "SET_FORCE_PUSH_FAKE" ) ) {
						argument = 1.0f;
					}
					break;
				default:
					idThread::ReturnInt( 0 );
					return;
			}
			if ( !ProcessEvent( &AI_SetActor, field, argument ) ) {
				idThread::ReturnInt( 0 );
			}
			return;
		}
		const int order = ComputedActorOrder( *this, field, value );
		if ( order >= 0 ) {
			idThread::ReturnInt( order );
			return;
		}
		const bool axis = !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" );
		if ( axis && gameLocal.isMultiplayer ) {
			gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( axis || !idStr::Icmp( field, "SET_HEALTH" ) || !idStr::Icmp( field, "SET_ARMOR" ) ||
			 !idStr::Icmp( field, "SET_GRAVITY" ) || !idStr::Icmp( field, "SET_XVELOCITY" ) ||
			 !idStr::Icmp( field, "SET_YVELOCITY" ) || !idStr::Icmp( field, "SET_ZVELOCITY" ) ||
			 ( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_FRICTION" ) ) ) {
			Event_SetScriptActorValue( field, float( atof( value ) ) );
			return;
		}
		if ( !idStr::Icmp( field, "SET_COPY_ORIGIN" ) ) {
			Event_CopyScriptOrigin( value );
			idThread::ReturnInt( 1 );
			return;
		}
		const bool origin = !idStr::Icmp( field, "SET_ORIGIN" );
		const bool saber =
			!gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( field, "SET_SABER_ORIGIN" );
		if ( origin || saber || !idStr::Icmp( field, "SET_ANGLES" ) ) {
			idVec3 vector;
			if ( !ScriptVectorOperand( value, vector, false ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
			if ( saber ) {
				if ( ScriptVectorInRange( vector, 131072.0f ) ) {
					Event_SetSaberOrigin( vector );
				}
			} else if ( origin ) {
				Event_SetScriptOrigin( vector );
			} else {
				Event_SetScriptAngles( vector );
			}
			idThread::ReturnInt( 1 );
			return;
		}
		const bool primary = !idStr::Icmp( field, "SET_BEHAVIOR_STATE" );
		if ( primary || ( gameLocal.isMultiplayer && ( !idStr::Icmp( field, "SET_TEMP_BSTATE" ) ||
													   !idStr::Icmp( field, "SET_DEFAULT_BSTATE" ) ) ) ) {
			const int previous = spawnArgs.GetInt( "advanceFightSerial" );
			if ( IsType( jkxNPC::Type ) ) {
				jkxNPC *npc = static_cast<jkxNPC *>( this );
				if ( gameLocal.isMultiplayer ) {
					npc->SetOrderJK3MP( field, value );
				} else {
					npc->ActivateBehaviorOrderSP( value );
				}
			}
			// A rejected order leaves the previous serial intact. Temporary
			// and default states never assign TID_BSTATE to this command.
			idThread::ReturnInt( primary && previous != spawnArgs.GetInt( "advanceFightSerial" )
									 ? jkx::COMPUTED_SET_ADVANCE
									 : jkx::COMPUTED_SET_COMPLETE );
			return;
		}
		if ( !idStr::Icmp( field, "SET_SOLID" ) ) {
			// The sequencer owns SolidifyOwner's retry thread and the
			// group to join. Do not attempt placement twice on dispatch.
			if ( enabled ) {
				idThread::ReturnInt( jkx::COMPUTED_SET_SOLID );
			} else {
				Event_MakeNonSolid( );
			}
			return;
		}
		if ( !idStr::Icmp( field, "SET_INVISIBLE" ) ) {
			Event_SetScriptInvisible( enabled );
			return;
		}
		if ( !idStr::Icmp( field, "SET_FUNC_USABLE_VISIBLE" ) ) {
			Event_SetBrushVisible( enabled );
			return;
		}
		const int frame = !idStr::Icmp( field, "SET_ANIMFRAME" )	? 0
						  : !idStr::Icmp( field, "SET_ENDFRAME" )	? 2
						  : !idStr::Icmp( field, "SET_STARTFRAME" ) ? 3
																	: -1;
		if ( frame >= 0 ) {
			if ( !gameLocal.isMultiplayer ) {
				Event_SetBrushFrame( frame, float( atoi( value ) ) );
				if ( !gameLocal.program.GetReturnedInteger( ) ) {
					return;
				}
			} else if ( frame == 2 ) {
				// Academy's server assigns TID_ANIM_BOTH even though the
				// model playback callback is absent on that path.
				Event_SetScriptActorValue( field, 0 );
			}
			idThread::ReturnInt( frame == 2	  ? jkx::COMPUTED_SET_END_FRAME
								 : frame == 0 ? jkx::COMPUTED_SET_ANIM_FRAME
											  : jkx::COMPUTED_SET_COMPLETE );
			return;
		}
		if ( !gameLocal.isMultiplayer ) {
			const int toggle = !idStr::Icmp( field, "SET_SHADER_ANIM" )			  ? 1
							   : !idStr::Icmp( field, "SET_DISABLE_SHADER_ANIM" ) ? 4
							   : !idStr::Icmp( field, "SET_LOOP_ANIM" )			  ? 5
																				  : -1;
			if ( toggle >= 0 ) {
				Event_SetBrushFrame( toggle, enabled );
				return;
			}
		}
		// A behavior assignment itself completes immediately. Its program
		// runs only when the corresponding trigger fires.
		const bool callback = !idStr::Icmp( field, "SET_USESCRIPT" ) || !idStr::Icmp( field, "SET_DELAYEDSCRIPT" ) ||
							  jkx::BehaviorSetter( field, gameLocal.isMultiplayer );
		if ( !callback && !ScriptTargetKey( *this, field ) && idStr::Icmp( field, "SET_LOOPSOUND" ) &&
			 idStr::Icmp( field, "SET_COUNT" ) && idStr::Icmp( field, "SET_WAIT" ) &&
			 idStr::Icmp( field, "SET_DELAYSCRIPTTIME" ) &&
			 ( gameLocal.isMultiplayer || idStr::Icmp( field, "SET_MISSIONSTATUSTIME" ) ) ) {
			gameLocal.Warning( "JKX_ICARUS_UNSUPPORTED computed SET '%s'", field );
			idThread::ReturnInt( 0 );
			return;
		}
	}
	if ( !idStr::Icmp( field, "GET:SET_LOOPSOUND" ) ) {
		if ( !TargetOperand( *this, value, resolved ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
		field = "SET_LOOPSOUND";
		value = resolved.c_str( );
	}
	if ( !idStr::Icmp( field, "SET_LOOPSOUND" ) ) {
		if ( !idStr::Icmp( value, "NULL" ) || !idStr::Icmp( value, "NONE" ) ) {
			Event_LoopSound( "" );
			return;
		}
		// Only the converter may resolve a retail path to a native shader.
		// A failed lookup leaves both the previous loop and its channel intact.
		const char *cue = gameLocal.world && !idStr::Icmpn( value, "sound/", 6 )
							  ? gameLocal.world->spawnArgs.GetString( va( "scriptBinding_%s", value ) )
							  : "";
		if ( *cue ) {
			Event_LoopSound( cue );
		} else {
			gameLocal.Warning( "JKX_LOOP_SOUND_INVALID '%s' on '%s'", value, GetName( ) );
			idThread::ReturnInt( 1 );
		}
		return;
	}
	if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3MP &&
		 ( !idStr::Icmp( field, "SET_BEHAVIOR_STATE" ) || !idStr::Icmp( field, "SET_TEMP_BSTATE" ) ||
		   !idStr::Icmp( field, "SET_DEFAULT_BSTATE" ) ) ) {
		if ( IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( this )->SetOrderJK3MP( field, value );
		} else {
			gameLocal.Warning( "%s: '%s' is not an NPC", field, GetName( ) );
		}
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmpn( field, "GET:", 4 ) ) {
		field += 4;
		if ( !gameLocal.isMultiplayer ) {
			if ( !idStr::Icmp( field, "SET_DPITCH" ) || !idStr::Icmp( field, "SET_DYAW" ) ) {
				float angle;
				if ( !ScriptComparisonValue( *this, value, angle ) ||
					 !ProcessEvent( &AI_SetActor, field, ScriptSetNumber( angle ) ) ) {
					idThread::ReturnInt( 0 );
				}
				return;
			}
			const int mode = !idStr::Icmp( field, "SET_ANIMFRAME" )	   ? 0
							 : !idStr::Icmp( field, "SET_STARTFRAME" ) ? 3
							 : !idStr::Icmp( field, "SET_ENDFRAME" )   ? 2
																	   : -1;
			if ( mode >= 0 ) {
				// CTaskManager::Get resolves the float on the AFFECT receiver.
				// A failed read must not claim an older ENDFRAME assignment.
				float frame;
				if ( !ScriptComparisonValue( *this, value, frame ) ) {
					idThread::ReturnInt( 0 );
					return;
				}
				Event_SetBrushFrame( mode, ScriptSetNumber( frame ) );
				return;
			}
		}
		const bool scalar = !idStr::Icmp( field, "SET_HEALTH" ) || !idStr::Icmp( field, "SET_ARMOR" ) ||
							!idStr::Icmp( field, "SET_GRAVITY" ) || !idStr::Icmp( field, "SET_XVELOCITY" ) ||
							!idStr::Icmp( field, "SET_YVELOCITY" ) || !idStr::Icmp( field, "SET_ZVELOCITY" );
		const bool axis = !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" );
		if ( scalar || axis || CampaignActivationNumber( field ) ||
			 ( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_FRICTION" ) ) ) {
			float number;
			if ( !ScriptComparisonValue( *this, value, number ) ) {
				// A failed GET never reaches the setter. In particular it must
				// not clear an existing command or refresh the knockback window.
				idThread::ReturnInt( 1 );
				return;
			}
			if ( axis && gameLocal.isMultiplayer ) {
				gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
				idThread::ReturnInt( 1 );
				return;
			}
			Event_SetScriptActorValue( field, ScriptSetNumber( number ) );
			return;
		}
		const bool origin = !idStr::Icmp( field, "SET_ORIGIN" );
		if ( origin || !idStr::Icmp( field, "SET_ANGLES" ) ) {
			idVec3 vector;
			const float limit = origin ? 131072.0f : 3600.0f;
			if ( ReadSpatialOperand( *this, value, vector, false ) && vector.x >= -limit && vector.x <= limit &&
				 vector.y >= -limit && vector.y <= limit && vector.z >= -limit && vector.z <= limit ) {
				if ( origin ) {
					Event_SetScriptOrigin( vector );
				} else {
					Event_SetScriptAngles( vector );
				}
			}
			idThread::ReturnInt( 1 );
			return;
		}
		if ( !idStr::Icmp( field, "SET_COPY_ORIGIN" ) ) {
			if ( TargetOperand( *this, value, resolved ) ) {
				Event_CopyScriptOrigin( resolved );
			}
			idThread::ReturnInt( 1 );
			return;
		}
		if ( !ScriptTargetKey( *this, field ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( !TargetOperand( *this, value, resolved ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
		value = resolved.c_str( );
	}
	const bool							renameTarget = !idStr::Icmp( field, "SET_TARGETNAME" );
	const jkx::campaignBehaviorField_t *slot		 = jkx::BehaviorSetter( field, gameLocal.isMultiplayer );
	const bool	behavior = slot || !idStr::Icmp( field, "SET_USESCRIPT" ) || !idStr::Icmp( field, "SET_DELAYEDSCRIPT" );
	const char *targetKey = ScriptTargetKey( *this, field );
	idStr		program;
	idStr		binding;
	const bool	computed = behavior && ( !destination.IsEmpty( ) || !idStr::Icmpn( value, "GET:", 4 ) );
	if ( behavior && !destination.IsEmpty( ) ) {
		// FIELD has already resolved both operands. An authored "GET:"
		// prefix here is literal data, never another instruction or a
		// native function name.
		program = value;
		if ( copiedSlot ) {
			binding = spawnArgs.GetString( copiedSlot );
		} else {
			binding = !program.Icmpn( "bs_", 3 ) ? program : FindBehaviorProgram( program, field );
		}
		value = binding.c_str( );
	} else if ( computed ) {
		if ( const char *source = ScriptBehaviorNameKey( value + 4 ) ) {
			const idKeyValue *entry = spawnArgs.FindKey( source );
			if ( !entry || entry->GetValue( ).IsEmpty( ) ) {
				idThread::ReturnInt( 1 );
				return;
			}
			program = entry->GetValue( );
			binding = spawnArgs.GetString( ScriptBehaviorKey( *this, value + 4 ) );
		} else if ( !TargetOperand( *this, value + 4, program ) ) {
			gameLocal.Warning( "ICARUS behavior GET failed for '%s'", value + 4 );
			idThread::ReturnInt( 1 );
			return;
		} else {
			binding = !program.Icmpn( "bs_", 3 ) ? program : FindBehaviorProgram( program, field );
		}
		value = binding.c_str( );
	}
	if ( behavior && *value ) {
		if ( !idStr::Icmpn( value, "bs_", 3 ) ) {
			if ( idStr::Icmp( ScriptBehaviorKey( *this, "SET_USESCRIPT" ), "actor_use_function" ) ||
				 !jkx::BehaviorOrderIndex( value, GetGameTitle( ) == jkx::GAME_JK3, gameLocal.isMultiplayer ) ) {
				value = "";
			}
		} else if ( !FindTargetScript( value, *this ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
	}
	if ( ( renameTarget || behavior ) && !spawnArgs.FindKey( "scriptOriginalAlias" ) ) {
		// ICARUS associates the initial script_targetname once. Renaming a
		// USE target or replacing its behavior never re-registers the actor.
		const idStr alias = ActorScriptAlias( *this );
		spawnArgs.Set( "scriptOriginalAlias", alias );
	}
	if ( behavior ) {
		const char *key = ScriptBehaviorKey( *this, field );
		spawnArgs.Set( key, value );
		if ( !idStr::Icmp( key, "function" ) ) {
			spawnArgs.SetBool( "script_use_override", true );
		}
		// Literal SET writes the authored spelling after this binding succeeds.
		const char *rawKey = slot ? slot->original : ScriptBehaviorNameKey( field );
		if ( computed && program.Icmp( "NULL" ) ) {
			spawnArgs.Set( rawKey, program );
		} else {
			spawnArgs.Delete( rawKey );
		}
	} else if ( targetKey != NULL ) {
		// The unsupported Academy MP target fields are completed no-ops.
		if ( !*targetKey ) {
			gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
		} else {
			// A scripted reassignment supersedes even a compiled point
			// or camera link. A failed subsequent G_Find holds the last aim.
			if ( IsType( jkxSecurityViewCamera::Type ) && !idStr::Icmp( targetKey, "source_target" ) ) {
				spawnArgs.Delete( "security_aim_entity" );
				spawnArgs.Delete( "aim_origin" );
			} else if ( IsType( jkxSecurityViewCamera::Type ) && !idStr::Icmp( targetKey, "source_target2" ) ) {
				spawnArgs.Delete( "security_next_entity" );
			}
			if ( !idStr::Icmp( value, "NULL" ) ) {
				if ( renameTarget && !gameLocal.isMultiplayer && entityNumber == gameLocal.localClientNum ) {
					spawnArgs.Set( targetKey, "" );
				} else {
					spawnArgs.Delete( targetKey );
				}
			} else {
				spawnArgs.Set( targetKey, value );
			}
		}
	} else if ( !idStr::Icmp( field, "SET_COUNT" ) ) {
		idThread::ReturnInt( SetScriptCount( spawnArgs, value ) );
		return;
	} else if ( !idStr::Icmp( field, "SET_WAIT" ) ) {
		const float wait = float( atof( value ) );
		if ( FLOAT_IS_NAN( wait ) || FLOAT_IS_INF( wait ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetFloat( "wait", ScriptWaitMilliseconds( *this ) ? wait * 0.001f : wait );
	} else if ( !idStr::Icmp( field, "SET_DELAYSCRIPTTIME" ) ||
				( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_MISSIONSTATUSTIME" ) ) ) {
		if ( !gameLocal.isMultiplayer ) {
			// Despite the editor's seconds label, Q3_SetDelayScriptTime adds
			// the integer directly to level.time. Only NPCs consume this field.
			const double deadline = double( gameLocal.time ) + strtol( value, NULL, 10 );
			if ( !( deadline >= -2147483648.0 && deadline <= 2147483647.0 ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
			if ( !idStr::Icmp( field, "SET_MISSIONSTATUSTIME" ) ) {
				// cg.missionStatusDeadTime belongs to the local campaign, even
				// when an NPC or a target runner issues the command.
				idPlayer *local = gameLocal.GetLocalPlayer( );
				if ( !local ) {
					idThread::ReturnInt( 0 );
					return;
				}
				local->spawnArgs.SetInt( "missionStatusDeadTime", int( deadline ) );
			} else {
				spawnArgs.SetInt( "delayScriptTime", int( deadline ) );
			}
		} else {
			gameLocal.Warning( "SET_DELAYSCRIPTTIME is unsupported in Academy MP" );
		}
	} else {
		idThread::ReturnInt( 0 );
		return;
	}
	idThread::ReturnInt( 1 );
}

void jkx::ReleaseScriptAlias( const idEntity &entity ) {
	const char *alias = ActorScriptAlias( entity );
	if ( !*alias ) {
		return;
	}
	// ICARUS_FreeEnt erases the name even if another entity registered it
	// later. Never revive an older receiver or erase its ordinary use target.
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
		if ( other != &entity && other->GetInstance( ) == entity.GetInstance( ) &&
			 !idStr::Icmp( alias, ActorScriptAlias( *other ) ) ) {
			other->spawnArgs.SetBool( "scriptAliasRetired", true );
		}
	}
}

static idEntity *FindAffectReceiver( const idEntity &owner, const char *target ) {
	if ( !*target ) {
		return NULL;
	}
	// AssociateEntity overwrites earlier registrations. Q4 saves spawn order
	// independently of slot numbers, which may have been reused.
	for ( idEntity *entity = gameLocal.spawnedEntities.Prev( ); entity; entity = entity->spawnNode.Prev( ) ) {
		if ( entity->GetInstance( ) == owner.GetInstance( ) && !idStr::Icmp( target, ActorScriptAlias( *entity ) ) &&
			 !entity->spawnArgs.GetBool( "scriptAliasRetired" ) ) {
			return entity;
		}
	}
	return NULL;
}

void idEntity::Event_AffectReceiver( const char *target ) {
	idThread::ReturnEntity( ScriptReceiver( *this ) && target ? FindAffectReceiver( *this, target ) : NULL );
}

// ParseAffect stores a sequence on the original sequencer. CheckAffect
// looks up the alias again, but another sequencer cannot run that ID.
// A linked RUN may use the same source offset on several different owners.
static idStr AffectRouteKey( const idEntity &owner, const char *source ) {
	return va( "%d:%s", gameLocal.GetSpawnId( &owner ), source );
}

void idEntity::Event_RouteAffect( const char *target, const char *source, idEntity *keeper, const char *group ) {
	idThread *thread = idThread::CurrentThread( );
	if ( !thread || !ScriptReceiver( *this ) || !target || !source || !*source ) {
		idThread::ReturnEntity( NULL );
		return;
	}
	idEntity   *receiver = FindAffectReceiver( *this, target );
	const int	spawnId	 = receiver ? gameLocal.GetSpawnId( receiver ) : -1;
	const idStr key		 = AffectRouteKey( *this, source );
	thread->IcarusRoutes( ).SetInt( key, spawnId );
	// SQ_RETAIN groups can outlive their registering thread. Keep their
	// own copy, including failed lookups, until ParseTask replaces them.
	if ( group && *group && keeper && keeper->GetInstance( ) == GetInstance( ) && ScriptReceiver( *keeper ) ) {
		keeper->spawnArgs.SetInt( va( "script_route_%s:%s", group, key.c_str( ) ), spawnId );
	}
	idThread::ReturnEntity( receiver );
}

void idEntity::Event_TaskRoutes( const char *group ) {
	idThread *thread = idThread::CurrentThread( );
	if ( !thread || !ScriptReceiver( *this ) || !group || !*group ) {
		return;
	}
	const idStr		  prefix = va( "script_route_%s:", group );
	const idKeyValue *entry	 = NULL;
	while ( ( entry = spawnArgs.MatchPrefix( prefix, entry ) ) != NULL ) {
		thread->IcarusRoutes( ).Set( entry->GetKey( ).c_str( ) + prefix.Length( ), entry->GetValue( ) );
	}
}

static idEntity *RoutedAffectReceiver( const idEntity &owner, const char *target, const char *source ) {
	idEntity *receiver = FindAffectReceiver( owner, target );
	idThread *thread   = idThread::CurrentThread( );
	if ( receiver && thread && source ) {
		// Native callers without a parsed sequence still address a live alias.
		int spawnId;
		if ( thread->IcarusRoutes( ).GetInt( AffectRouteKey( owner, source ), "-1", spawnId ) &&
			 ( spawnId == -1 || spawnId != gameLocal.GetSpawnId( receiver ) ) ) {
			return NULL;
		}
	}
	return receiver;
}

void idEntity::Event_ScriptFreeze( const char *target, float frozen ) {
	if ( !ScriptReceiver( *this ) || !*target ) {
		return;
	}
	// Q3_SetICARUSFreeze uses two G_Find calls, not the AFFECT registry.
	// The first live targetname takes precedence over every script alias.
	jkx::freezeTarget_t match;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *receiver = gameLocal.entities[ i ];
		if ( !receiver || receiver->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		const char *name  = jkx::ScriptTargetName( *receiver );
		const bool alias = match.slot < 0 && !idStr::Icmp( ActorScriptAlias( *receiver ), target );
		if ( match.Visit( i, !idStr::Icmp( name, target ), alias ) ) {
			break;
		}
	}
	if ( match.slot < 0 ) {
		gameLocal.Warning( "JKX_ICARUS_FREEZE_INVALID on '%s' (target '%s')", GetName( ), target );
	} else if ( frozen != 0.0f ) {
		gameLocal.entities[ match.slot ]->spawnArgs.SetBool( "icarus_frozen", true );
	} else {
		gameLocal.entities[ match.slot ]->spawnArgs.Delete( "icarus_frozen" );
	}
}

// Raven CIcarus::Signal latches a name once. The first successful WaitSignal consumes it.
// The world dictionary follows map lifetime and is already serialized. Its keys ignore case.
void idEntity::Event_ScriptSignal( const char *name, float publish ) {
	if ( !ScriptReceiver( *this ) || !name[ 0 ] ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// All receivers in one arena share the interpreter's latch. Parallel
	// matches on the same map must not consume one another's signals.
	idStr		key = gameLocal.isMultiplayer ? va( "instance_%d_icarus_signal_", GetInstance( ) ) : "icarus_signal_";
	const char *digits = "0123456789abcdef";
	for ( const char *at = name; *at; ++at ) {
		const unsigned char byte = static_cast<unsigned char>( *at );
		key.Append( digits[ byte >> 4 ] );
		key.Append( digits[ byte & 15 ] );
	}
	idDict &signals = gameLocal.world->spawnArgs;
	if ( publish != 0.0f ) {
		signals.SetBool( key, true );
	} else if ( signals.GetBool( key ) ) {
		signals.Delete( key );
	} else {
		idThread::ReturnInt( 0 );
		return;
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_InsertLoopClear( const char *target, const char *source ) {
	if ( !ScriptReceiver( *this ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *receiver = RoutedAffectReceiver( *this, target, source );
	if ( receiver == NULL ) {
		// A missing sequence skips this INSERT and continues the caller.
		idThread::ReturnInt( 1 );
		return;
	}
	// An INSERT containing only this immediate side effect leaves any
	// native callback already running on the receiver intact.
	// Use SET_LOOPSOUND's own channel, replicated state and return value.
	receiver->Event_LoopSound( "" );
}

void idEntity::Event_MatchAnimBoth( const char *clip ) {
	// Raven Q3_GetAnimBoth requires two valid names but returns the legs
	// when the channels disagree. A failed GET must also fail a != test.
	const bool actor =
		gameLocal.isMultiplayer ? IsType( idPlayer::Type ) || IsType( jkxNPC::Type ) : IsType( idActor::Type );
	idAnimator *body = ScriptReceiver( *this ) && actor ? GetAnimator( ) : NULL;
	if ( !body || !body->ModelDef( ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	const char *lower = body->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const char *upper = body->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	if ( !lower[ 0 ] || !upper[ 0 ] ) {
		idThread::ReturnInt( -1 );
		return;
	}
	idThread::ReturnInt( idStr::Icmp( lower, clip ) == 0 ? 1 : 0 );
}

static bool LocationContact( const idDict &args, const idBounds &bounds ) {
	idVec3	  minimum;
	idVec3	  maximum;
	const int count = args.GetInt( "location_brushes" );
	if ( !count ) {
		return args.GetVector( "location_min", NULL, minimum ) && args.GetVector( "location_max", NULL, maximum ) &&
			   bounds.IntersectsBounds( idBounds( minimum, maximum ) );
	}
	for ( int i = 0; i < count && i < args.GetNumKeyVals( ); ++i ) {
		if ( !args.GetVector( va( "location_%d_min", i ), NULL, minimum ) ||
			 !args.GetVector( va( "location_%d_max", i ), NULL, maximum ) ||
			 !bounds.IntersectsBounds( idBounds( minimum, maximum ) ) ) {
			continue;
		}
		// CM_TestBoxInBrush already accounted for six axial sides above.
		// Reject this brush only if the entire actor lies beyond another face.
		const int planes = args.GetInt( va( "location_%d_planes", i ), "-1" );
		int		  side	 = 0;
		for ( ; side < planes; ++side ) {
			idVec4 plane;
			if ( !args.GetVec4( va( "location_%d_plane_%d", i, side ), NULL, plane ) ) {
				break;
			}
			idVec3 corner;
			for ( int axis = 0; axis < 3; ++axis ) {
				corner[ axis ] = bounds[ plane[ axis ] < 0 ? 1 : 0 ][ axis ];
			}
			if ( corner * plane.ToVec3( ) > plane.w ) {
				break;
			}
		}
		if ( side == planes ) {
			return true;
		}
	}
	return false;
}

static const char *GetLocationForEnt( const idEntity &entity ) {
	if ( gameLocal.world != NULL && !gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET ) {
		const idBounds bounds = entity.GetPhysics( )->GetAbsBounds( );
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			const idEntity *marker = gameLocal.entities[ i ];
			if ( marker == NULL ) {
				continue;
			}
			const char *location = marker->spawnArgs.GetString( "location" );
			if ( location[ 0 ] && LocationContact( marker->spawnArgs, bounds ) ) {
				return location;
			}
		}
	}
	return "";
}

void idEntity::Event_GetLocation( ) {
	idThread::ReturnString( GetLocationForEnt( *this ) );
}

void idEntity::Event_MatchLocation( const char *name ) {
	// Raven's sequencer fails the GET before evaluating either comparison
	// when no location touches this actor. Preserve that third result.
	const char *location = GetLocationForEnt( *this );
	idThread::ReturnInt( jkx::MatchLocation( location, name ) );
}

// Raven's task group names are case-sensitive and belong to the receiver
// across separate callbacks. Encode each byte so idDict cannot fold names.
static bool TaskBindingKey( const idEntity &owner, const char *name, idStr &key ) {
	if ( !ScriptReceiver( owner ) || !name || !*name || idStr::Length( name ) >= MAX_STRING_LEN ) {
		return false;
	}
	const char hex[] = "0123456789abcdef";
	key				 = "icarus_task_";
	for ( ; *name; ++name ) {
		const unsigned char ch = *name;
		key += hex[ ch >> 4 ];
		key += hex[ ch & 15 ];
	}
	return true;
}

static bool ValidTaskBinding( const char *binding ) {
	// Only generated task wrappers in the map's namespace may be called.
	const char *prefix = gameLocal.gameTitle == jkx::GAME_JK3 ? "jk3::icarus_group_" : "icarus_group_";
	const int	length = idStr::Length( prefix );
	if ( !binding || idStr::Cmpn( binding, prefix, length ) || idStr::Length( binding ) >= MAX_STRING_LEN ) {
		return false;
	}
	const char *stem	  = binding + length;
	const char *separator = strrchr( stem, '_' );
	if ( !separator || separator == stem || !separator[ 1 ] ) {
		return false;
	}
	for ( const char *p = stem; p < separator; ++p ) {
		if ( !( *p >= 'a' && *p <= 'z' ) && !( *p >= 'A' && *p <= 'Z' ) && !( *p >= '0' && *p <= '9' ) && *p != '_' ) {
			return false;
		}
	}
	for ( const char *p = separator + 1; *p; ++p ) {
		if ( *p < '0' || *p > '9' ) {
			return false;
		}
	}
	return true;
}

void idEntity::Event_BindTask( const char *name, const char *binding ) {
	idStr key;
	if ( !TaskBindingKey( *this, name, key ) || !binding ) {
		return;
	}
	if ( !*binding ) {
		spawnArgs.Delete( key );
	} else if ( ValidTaskBinding( binding ) ) {
		// Do not retain a previous nested receiver after a fresh route.
		const char *stem =
			binding + idStr::Length( gameLocal.gameTitle == jkx::GAME_JK3 ? "jk3::icarus_group_" : "icarus_group_" );
		const idStr prefix = va( "script_route_%s:", stem );
		while ( const idKeyValue *entry = spawnArgs.MatchPrefix( prefix ) ) {
			spawnArgs.Delete( entry->GetKey( ) );
		}
		spawnArgs.Set( key, binding );
	}
}

void idEntity::Event_TaskBound( const char *name, const char *binding ) {
	idStr key;
	idThread::ReturnFloat( TaskBindingKey( *this, name, key ) && ValidTaskBinding( binding ) &&
								   !idStr::Cmp( spawnArgs.GetString( key ), binding )
							   ? 1.0f
							   : 0.0f );
}

void idEntity::Event_CallTask( const char *name, float wait ) {
	idStr	  key;
	idThread *thread = idThread::CurrentThread( );
	if ( !thread || !TaskBindingKey( *this, name, key ) ) {
		idThread::ReturnFloat( 0.0f );
		return;
	}
	const char *binding = spawnArgs.GetString( key );
	if ( !*binding ) {
		// CheckDo ends the chain on an unknown task. CTaskManager::Go
		// requeues an unresolved WAIT for another lookup next frame.
		if ( !wait ) {
			gameLocal.Warning( "ICARUS unable to find task group '%s' on '%s'", name, GetName( ) );
		}
		idThread::ReturnFloat( wait ? -1.0f : 0.0f );
		return;
	}
	const function_t *function = ValidTaskBinding( binding )
									 ? gameLocal.program.FindFunction( va( "%s%s", binding, wait ? "_wait" : "_do" ) )
									 : NULL;
	if ( !function || function->eventdef || function->type->ReturnType( ) != &type_float ||
		 function->type->NumParameters( ) != 1 || function->type->GetParmType( 0 ) != &type_entity ||
		 !thread->CanCallNestedFunction( function ) ) {
		gameLocal.Warning( "ICARUS invalid or recursive task '%s' on '%s'", name, GetName( ) );
		idThread::ReturnFloat( 0.0f );
		return;
	}
	// EnterObjectFunction pops the pending event arguments before pushing
	// the single entity argument. The wrapper supplies our return value.
	thread->CallFunction( this, function, false );
}

static void Affect( idEntity &owner, const char *target, const char *callback, const char *source, bool insert ) {
	if ( !ScriptReceiver( owner ) ) {
		return;
	}
	const function_t *function = gameLocal.program.FindFunction( callback );
	if ( function == NULL || function->eventdef != NULL || function->type->ReturnType( ) != &type_void ||
		 function->type->NumParameters( ) != 1 || function->type->GetParmType( 0 ) != &type_entity ) {
		gameLocal.Warning( "JKX_SOURCE_AFFECT_CALLBACK %s: '%s'", source, callback );
		return;
	}
	idEntity *receiver = RoutedAffectReceiver( owner, target, source );
	if ( receiver == NULL ) {
		gameLocal.Warning( "JKX_SOURCE_AFFECT_EMPTY %s: '%s' on '%s'", source, target, owner.GetName( ) );
		return;
	}
	char threadName[ 48 ];
	idStr::snPrintf( threadName, sizeof( threadName ), "jkx-affect:%d:", gameLocal.GetSpawnId( receiver ) );
	const idThread *caller = idThread::CurrentThread( );
	const int		scope  = caller != NULL ? caller->GetCinematicScope( ) : 0;
	if ( !insert ) {
		// TYPE_FLUSH replaces the receiver's full return chain, including
		// world runners interrupted by another script or cinematic scope.
		idThread::FlushActorCallbacks( gameLocal.GetSpawnId( receiver ) );
		// In both SP sequencers FLUSH discards code. The receiver's G_Roff
		// trajectory continues independently until completion or replacement.
		if ( gameLocal.isMultiplayer &&
			 ( receiver->IsType( idMover::GetClassType( ) ) || receiver->spawnArgs.GetBool( "roff_named_mp" ) ) ) {
			receiver->CancelRoff( scope );
		}
	}
	idThread *thread = new idThread;
	thread->SetCinematicScope( scope );
	thread->InheritIcarusRoutes( caller );
	thread->SetActorOwner( gameLocal.GetSpawnId( receiver ), insert );
	thread->MarkIcarusTask( );
	thread->ClearStack( );
	thread->PushEntity( receiver );
	thread->CallFunction( function, false );
	thread->SetThreadName( threadName );
	thread->DelayedStart( 0 );
}

void idEntity::Event_Affect( const char *target, const char *callback, const char *source ) {
	Affect( *this, target, callback, source, false );
}

void idEntity::Event_InsertAffect( const char *target, const char *callback, const char *source ) {
	Affect( *this, target, callback, source, true );
}

void idEntity::Event_FlushActor( ) {
	if ( !idThread::CurrentThread( ) || !ScriptReceiver( *this ) ) {
		return;
	}
	idThread::FlushActorCallbacks( gameLocal.GetSpawnId( this ) );
}

void idEntity::ActivateNamedTargets( const char *target, const char *source, idEntity *activator ) {
	// G_UseTargets (Outcast) and G_UseTargets2 (Academy) publish the
	// substitution before looking up the group, including remap-only uses.
	if ( gameLocal.isMultiplayer ) {
		jkx::RemapTargetShader( *this );
		if ( !target || !*target ) {
			return;
		}
	}
	const idStr			  name( target );
	const idStr			  location( source );
	idEntityPtr<idEntity> owner( this );
	idEntityPtr<idEntity> activatorRef( activator );
	// Academy SP resolves the literal "self" before the targetname scan.
	// Both multiplayer implementations skip the sender on a group match.
	const bool useSelf = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !name.Icmp( "self" );
	const int  first   = useSelf ? entityNumber : 0;
	const int  end	   = useSelf ? first + 1 : ENTITYNUM_MAX_NORMAL;
	int		   matched = 0;
	for ( int i = first; i < end && !name.IsEmpty( ); ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity == NULL || entity->GetInstance( ) != GetInstance( ) ||
			 ( !useSelf && name.Icmp( entity->spawnArgs.GetString( "source_targetname" ) ) != 0 ) ) {
			continue;
		}
		++matched;
		if ( ( gameLocal.isMultiplayer && entity == this ) || entity->IsUseInactive( ) ) {
			continue;
		}
		// Raven G_UseTargets2 stops if a callback removes the source. A Q4 signal can
		// also remove the receiver before its activation event, so resolve it again.
		idEntityPtr<idEntity> receiver( entity );
		entity->Signal( SIG_TRIGGER );
		if ( owner.GetEntity( ) == NULL ) {
			return;
		}
		entity = receiver.GetEntity( );
		if ( entity != NULL && entity->GetInstance( ) == GetInstance( ) && !entity->IsUseInactive( ) ) {
			jkxScriptRunner::ActivateFrom( entity, this, activatorRef.GetEntity( ) );
		}
		if ( owner.GetEntity( ) == NULL ) {
			return;
		}
	}
	if ( matched == 0 ) {
		// In both SP games G_UseTargets2 silently exhausts a named group.
		// A looping USE may outlive all its receivers after a scripted REMOVE.
		if ( !gameLocal.isMultiplayer ) {
			if ( jkx::LogEnabled( d_icarus, 2 ) ) {
				gameLocal.Printf( "JKX_SOURCE_USE_EMPTY %s: '%s' on '%s'\n", location.c_str( ), name.c_str( ),
								  GetName( ) );
			}
		} else {
			gameLocal.Warning( "JKX_SOURCE_USE_EMPTY %s: '%s' on '%s'", location.c_str( ), name.c_str( ), GetName( ) );
		}
	}
}
