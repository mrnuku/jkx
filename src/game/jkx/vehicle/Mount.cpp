// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../mp/match/MatchDeadline.h"
#include "Mount.h"
#include "MountOrigin.h"
#include "../sp/camera/Interface.h"
#include "../sp/script/ScriptAnimation.h"
#include "Camera.h"
#include "../jk3/vehicle/Camera.h"
#include "../jk3sp/vehicle/Camera.h"
#include "../jk3mp/vehicle/Camera.h"
#include "../gamesys/View.h"
#include "../jk3mp/vehicle/Hyperspace.h"
#include "../jk3/vehicle/Volley.h"
#include "../sp/camera/MatrixFocus.h"
#include "../sp/camera/TimeView.h"
#include "../mp/Player.h"
#include "../ai/NPC.h"
#include "../../Projectile.h"
#include "Boarding.h"
#include "../jk3mp/vehicle/Boarding.h"
#include "../jk3sp/vehicle/Transfer.h"
#include "../common/gamesys/Animation.h"
#include "../weapon/ForceSpeed.h"
#include "../weapon/ForcePresentation.h"
#include "../jk3/vehicle/FighterPose.h"
#include "../jk3/vehicle/FighterDeath.h"
#include "../jk3mp/vehicle/Hull.inl"
#include "../jk3/vehicle/Hover.h"
#include "../jk3/vehicle/Fighter.h"
#include "../jk3/vehicle/AnimalGait.inl"
#include "../sp/vehicle/WalkerPose.inl"
#include "../jk3/vehicle/WalkerPose.inl"
#include "../jk3mp/vehicle/Walker.h"
#include "../movement/ImpactBrush.inl"
#include "../sp/WeaponSelection.h"
#include "../sp/vehicle/WalkerShot.h"
#include "../sp/vehicle/WalkerDriver.h"
#include "../sp/vehicle/Hatch.h"
#include "../sp/LookEnemy.h"
#include "../weapon/WeaponFire.h"
#include "../weapon/WeaponSaber.h"
#include "../weapon/WeaponThermal.h"
#include "../weapon/ThermalCylinder.h"
#include "../jk3sp/vehicle/Movement.h"
#include "../jk3sp/vehicle/Effects.h"
#include "../jk3sp/vehicle/Walker.h"
#include "../jk3sp/vehicle/Front.h"
#include "../sp/Roll.h"
#include "../common/entity/BreakableCallbacks.h"
#include "../entity/SeveredLimb.h"

static const idEventDef EV_MountTransfer( "<mountTransfer>", "eed" );
static const idEventDef EV_MountDeathUpdate( "<mountDeathUpdate>", "EEdvd" );
static const idEventDef EV_VehicleSpawnScript( "<vehicleSpawnScript>" );

CLASS_DECLARATION( rvVehicleAnimated, jkxMount )
EVENT( AI_SetActor, jkxMount::Event_SetActor )
EVENT( AI_PlayBodyAnim, jkxMount::Event_PlayBodyAnim )
EVENT( AI_HoldAnim, jkxMount::Event_HoldAnim )
EVENT( AI_SetNamedEnemy, jkxMount::Event_SetNamedEnemy )
EVENT( AI_StartNavGoal, jkxMount::Event_StartNavGoal )
EVENT( AI_NavGoalStatus, jkxMount::Event_NavGoalStatus )
EVENT( EV_MountTransfer, jkxMount::Event_Transfer )
EVENT( EV_Activate, jkxMount::Event_Mount )
EVENT( EV_MountDeathUpdate, jkxMount::Event_DeathUpdate )
EVENT( EV_VehicleSpawnScript, jkxMount::Event_VehicleSpawnScript )
END_CLASS

// AFFECT on a vehicle addresses its own rig, independently of any
// rider. One native channel owns both halves of SET_ANIM_BOTH.
void jkxMount::Event_PlayBodyAnim( const char *clip ) {
	if ( gameLocal.isMultiplayer || !animator.ModelDef( ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const int animation = animator.GetAnim( clip );
	if ( !animation || animator.AnimLength( animation ) <= 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (vehicle '%s')", GetName( ), clip );
		idThread::ReturnInt( 0 );
		return;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 0 );
	const int end = animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( );
	jkx::WriteAnimationHold( spawnArgs, { end, end } );
	idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, true, true, true, true ) );
}

void jkxMount::Event_HoldAnim( ) {
	// The one-shot already retains its final frame. Holding changes the
	// script timers without restarting or looping the animation.
	Event_SetActor( "SET_ANIM_HOLDTIME_BOTH", -1 );
}

void jkxMount::Event_VehicleSpawnScript( ) {
	if ( health > 0 ) {
		jkx::BreakableBehavior( *this, "vehicle_spawn_function" );
	}
}

// The converted map and native monster physics use feet, while the GLA
// skeleton, its bolt positions and weapon traces retain Raven's origin.
idVec3 jkxMount::VehicleOrigin( ) const {
	const idPhysics &body	= *GetPhysics( );
	const idBounds	&bounds = body.GetBounds( );
	return body.GetOrigin( ) + idVec3( 0, 0, jkx::MountOriginOffset( Fighter( ), bounds[ 0 ].z, bounds[ 1 ].z ) );
}

bool jkxMount::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	rvVehicleAnimated::GetPhysicsToVisualTransform( origin, axis );
	if ( GetPhysics( ) == &physicsObj && physicsObj.GetClipModel( ) ) {
		// UpdateModelTransform rotates its local offset. The reference
		// plane is world Z, even for a pitched animal or banked fighter.
		origin += ( VehicleOrigin( ) - physicsObj.GetOrigin( ) ) * ( axis * physicsObj.GetAxis( ) ).Transpose( );
	}
	return true;
}

bool jkxMount::ConfiguredWalker( ) const {
	return !spawnArgs.GetBool( "legacy_walker" ) && !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_WALKER" );
}

void jkxMount::LimitWalkerView( idPlayer &pilot ) const {
	if ( !ConfiguredWalker( ) && !ArenaGroundMount( ) ) {
		return;
	}
	// Academy MP also applies lookPitch to speeders and animals. Correct
	// the input delta so reversing the mouse takes effect at once.
	const float limit  = spawnArgs.GetFloat( "veh_lookPitch" );
	idAngles	angles = pilot.viewAngles;
	if ( gameLocal.isMultiplayer ) {
		angles.pitch = jkx::PilotPitchJK3MP( OwnsSeatMP( pilot ), limit, angles.pitch );
	} else if ( limit > 0 ) {
		angles.pitch = idMath::ClampFloat( -limit, limit, angles.pitch );
	}
	if ( angles.pitch != pilot.viewAngles.pitch ) {
		pilot.SetViewAngles( angles );
	}
}

void jkxMount::Spawn( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 legacy	 = spawnArgs.GetBool( "legacy_walker" );
	const bool arena = variant == jkx::gameVariant_t::JK3MP && gameLocal.GameVariant( ) == variant && !legacy;
	if ( ( !arena && variant != jkx::gameVariant_t::JK3SP && !( legacy && variant == jkx::gameVariant_t::JK2SP ) ) ||
		 GetNumPositions( ) != 1 + BoundRiderCount( ) || !spawnArgs.FindKey( "veh_type" ) ) {
		gameLocal.Warning( "Invalid mount %s", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !legacy && ( spawnArgs.GetInt( "q3_spawnflags" ) & 1 ) ) {
		spawnArgs.SetInt( "vehiclePilotCheck", gameLocal.time );
		fl.neverDormant = true;
	}
	if ( variant == jkx::gameVariant_t::JK3SP && ( Fighter( ) || spawnArgs.GetFloat( "veh_hoverHeight" ) > 0 ) ) {
		// NPC_Begin holds dry friction off even on a hull immune to knockback.
		spawnArgs.SetInt( "vehKnockbackUntil", gameLocal.time + 100 );
	}
	if ( Fighter( ) ) {
		fl.noknockback	 = true;
		viewAngles.pitch = 0;
		viewAngles.roll	 = 0;
		viewAxis		 = viewAngles.ToMat3( );
		if ( arena ) {
			jkx::CenterFighterHullJK3MP( physicsObj );
			jkx::ApplyFighterHullJK3MP( *this, physicsObj, viewAngles );
		}
	} else if ( arena ) {
		jkx::ApplyGroundHullJK3MP( *this, physicsObj );
	}
	if ( spawnArgs.FindKey( "vehicleModel_0" ) ) {
		// The server chooses a skin once. A replica waits for that choice.
		const char *model = arena && gameLocal.isClient ? spawnArgs.GetString( "vehicleModel_0" )
														: spawnArgs.RandomPrefix( "vehicleModel_", gameLocal.random );
		if ( arena ) {
			for ( int i = 0; i < 254; ++i ) {
				const char *candidate = spawnArgs.GetString( va( "vehicleModel_%d", i ) );
				if ( !*candidate ) {
					break;
				}
				if ( !idStr::Icmp( model, candidate ) ) {
					modelChoice = i;
					break;
				}
			}
		}
		SetModel( model );
		spawnArgs.Set( "model", model );
	}
	if ( legacy ) {
		const idDict *tags = gameLocal.FindEntityDefDict(
			variant == jkx::gameVariant_t::JK2SP ? "jk2_atst_tags" : "jk3_atst_tags", false );
		if ( !tags ) {
			gameLocal.Warning( "Missing AT-ST bindings on %s", GetName( ) );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		spawnArgs.SetDefaults( tags );
	}
	health		  = legacy ? spawnArgs.GetInt( "health" ) : spawnArgs.GetInt( "veh_armor" );
	if ( legacy && spawnArgs.GetBool( "autonomous" ) ) {
		health		   = jkx::WalkerHealthSP( health, spawnArgs.GetInt( "npcHealth" ),
											  idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
		fl.noknockback = true;
	}
	if ( !legacy ) {
		spawnArgs.SetInt( "vehShields", spawnArgs.GetInt( "veh_shields" ) );
	}
	healthMax	  = health;
	fl.takedamage = health > 0;
	if ( !arena && *spawnArgs.GetString( "vehicle_spawn_function" ) ) {
		PostEventMS( &EV_VehicleSpawnScript, gameLocal.GetMSec( ) );
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		spawnArgs.SetVector( "animalGoal", physicsObj.GetOrigin( ) );
		spawnArgs.SetInt( "investigateDebounceTime", gameLocal.time + 2000 + gameLocal.random.RandomInt( 4001 ) );
	}
	if ( ConfiguredWalker( ) ) {
		jkx::WalkerGaitJK3( animator, 0, spawnArgs.GetFloat( "veh_speedMax" ), false, false );
		return;
	}
	if ( legacy ) {
		SetWalkerHatch( !spawnArgs.GetBool( "autonomous" ) );
		return;
	}
	animator.CycleAnim( ANIMCHANNEL_ALL, animator.GetAnim( "idle" ), gameLocal.time, 0 );
	if ( Fighter( ) ) {
		SetFlightPose( -1 );
		if ( arena && gameLocal.isServer && spawnArgs.FindKey( "droidunitBone0" ) ) {
			SpawnDroidJK3MP( );
		}
	}
}

#include "../jk3mp/vehicle/Droid.inl"

void jkxMount::Event_Mount( idEntity *activator ) {
	if ( activator && activator->IsType( idActor::Type ) ) {
		activator->ProcessEvent( &AI_EnterVehicle, this );
	}
}

static void PlayMountSound( jkxMount &ride, const char *key, s_channelType channel ) {
	if ( !ride.spawnArgs.FindKey( key ) ) {
		return;
	}
	int		   length  = 0;
	const bool started = ride.StartSound( key, channel, 0, false, &length );
	if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mountSound %d %s %s started=%d length=%d\n", gameLocal.time, ride.GetName( ), key, started,
						  length );
	}
}

void jkxMount::SetWalkerHatch( bool open ) {
	const int clip = animator.GetAnim( open ? "BOTH_STAND2" : "idle" );
	if ( clip ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
	// G_DriveATST hides the hatch underside while occupied. Keep the
	// independently damaged weapon surfaces untouched across handoffs.
	for ( int i = 0; renderEntity.hModel && i < 32; ++i ) {
		const char *surface = renderEntity.hModel->GetHitSurfaceName( i );
		if ( !surface ) {
			break;
		}
		if ( !idStr::Icmp( surface, "head_hatchcover" ) || !idStr::Icmp( surface, "head_hatchcover_off" ) ) {
			if ( open ) {
				renderEntity.suppressSurfaceMask &= ~( 1u << i );
			} else {
				renderEntity.suppressSurfaceMask |= 1u << i;
			}
			UpdateVisuals( );
			break;
		}
	}
}

bool jkxMount::FindClearExitPoint( int pos, idVec3 &origin, idMat3 &axis ) const {
	return FindRiderExitPoint( pos, origin, axis, NULL );
}

bool jkxMount::FindRiderExitPoint( int pos, idVec3 &origin, idMat3 &axis, const idActor *displaced ) const {
	const bool	walker = ConfiguredWalker( );
	const char *kind   = spawnArgs.GetString( "veh_type" );
	const bool	exposed =
		GetGameTitle( ) == jkx::GAME_JK3 && ( !idStr::Icmp( kind, "VH_SPEEDER" ) || !idStr::Icmp( kind, "VH_ANIMAL" ) );
	if ( ( pos == 0 && ( walker || exposed ) ) || Fighter( ) ) {
		const rvVehiclePosition *seat  = GetPosition( pos );
		const idActor			*pilot = displaced ? displaced : seat ? seat->GetDriver( ) : NULL;
		if ( !pilot ) {
			return false;
		}
		// VEH_TryEject uses the two hull diagonals plus a walker allowance.
		// The driver is bound at the hull origin. Sweep past the shell,
		// then check the destination against the shell as well.
		const idPhysics *body	= pilot->GetPhysics( );
		const idVec3	&start	= body->GetOrigin( );
		const float		 radius = physicsObj.GetBounds( )[ 1 ].ToVec2( ).Length( );
		// Codemp restores the normal player hull for the test. Exposed
		// riders may still have the larger seated hull or disabled contents.
		idClipModel		   standing;
		const idClipModel *hull = body->GetClipModel( );
		if ( gameLocal.isMultiplayer ) {
			standing.LoadModel( idTraceModel( idBounds( idVec3( -15, -15, 0 ), idVec3( 15, 15, 64 ) ) ), NULL );
			hull = &standing;
		}
		const float rider = hull->GetBounds( )[ 1 ].ToVec2( ).Length( );
		axis = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
		// VEH_Init starts left. Walker Use and EjectAll explicitly select
		// rear and top respectively. A directional roll chooses its own side.
		const jkx::ejectSide_t first =
			health <= 0								 ? jkx::ejectSide_t::Top
			: spawnArgs.GetBool( "animalExitRight" ) ? jkx::ejectSide_t::Right
			: walker
				? jkx::ejectSide_t::Rear
				: static_cast<jkx::ejectSide_t>( idMath::ClampInt( 0, 4, pilot->spawnArgs.GetInt( "ejectSide" ) ) );
		const idVec3 directions[] = { axis[ 1 ], -axis[ 1 ], axis[ 0 ], -axis[ 0 ], axis[ 2 ] };
		// Hidden passengers share the pilot origin. Ignore only the other
		// seated bodies during the sweep, never the hull at the destination.
		idStaticList<idClipModel *, maxPassengers> occupants;
		for ( int i = 0; i < GetNumPositions( ); ++i ) {
			const idActor *other = GetPosition( i )->GetDriver( );
			if ( other && i != pos ) {
				idClipModel *clip = other->GetPhysics( )->GetClipModel( );
				if ( clip && clip->IsEnabled( ) ) {
					occupants.Append( clip );
					clip->Disable( );
				}
			}
		}
		bool clear = false;
		for ( int i = 0; i < 5; ++i ) {
			const idVec3 &direction = directions[ int( jkx::EjectSideJK3( first, i ) ) ];
			const idVec3  end		= start + direction * ( ( radius + rider ) * ( walker ? 1.2f : 1.0f ) );
			trace_t		 trace;
			gameLocal.Translation( this, trace, start, end, hull, mat3_identity, MASK_PLAYERSOLID, this, pilot );
			if ( trace.fraction == 1.0f &&
				 !gameLocal.Contents( pilot, end, hull, mat3_identity, MASK_PLAYERSOLID, pilot ) ) {
				origin = end;
				clear  = true;
				break;
			}
		}
		for ( int i = 0; i < occupants.Num( ); ++i ) {
			occupants[ i ]->Enable( );
		}
		return clear;
	}
	if ( !spawnArgs.GetBool( "legacy_walker" ) || pos != 0 ) {
		return rvVehicleAnimated::FindClearExitPoint( pos, origin, axis );
	}
	const rvVehiclePosition *seat	= GetPosition( pos );
	idActor					*driver = seat ? seat->GetDriver( ) : NULL;
	if ( !driver ) {
		return false;
	}
	// Both SP games return the player to the roof, one unit above the hull.
	// Keep Q4's clearance check so a low ceiling cannot trap the player.
	idPhysics *body = static_cast<idPlayer *>( driver )->GetPlayerPhysics( );
	origin			= physicsObj.GetOrigin( );
	origin.z		= physicsObj.GetAbsBounds( )[ 1 ].z + 1.0f - body->GetBounds( )[ 0 ].z;
	axis			= viewAxis;
	return !gameLocal.Contents( driver, origin, body->GetClipModel( ), mat3_identity, MASK_PLAYERSOLID, driver );
}

int jkxMount::AddDriver( int position, idActor *driver ) {
	if ( gameLocal.isMultiplayer && ( !driver || !driver->IsType( jkxMultiplayerPlayer::Type ) ||
									  !static_cast<jkxMultiplayerPlayer *>( driver )->CanBoardJK3MP( *this ) ) ) {
		return -1;
	}
	if ( jkx::ReboardBlockedJK3( spawnArgs.GetBool( "legacy_walker" ), spawnArgs.GetInt( "mountThrow" ) != 0,
								 gameLocal.time, spawnArgs.GetInt( "reboardAfter" ) ) ) {
		if ( gameLocal.isMultiplayer && spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "reboardBlocked %d %s driver %s until=%d\n", gameLocal.time, GetName( ),
							  driver->GetName( ), spawnArgs.GetInt( "reboardAfter" ) );
		}
		return -1;
	}
	if ( jkx::BoardingBusyJK3( gameLocal.time, spawnArgs.GetInt( "boardingUntil" ),
							   spawnArgs.GetBool( "vehBucking" ) ) ||
		 spawnArgs.GetBool( "autonomous" ) ||
		 !jkx::CanBoardDriverSeat( position, driver && !driver->IsInVehicle( ), driver ? driver->health : 0, health,
								   IsLocked( ) || spawnArgs.GetBool( "inactive" ) ) ||
		 IsFrozen( ) || vfl.scripted ) {
		return -1;
	}
	if ( GetPosition( 0 )->IsOccupied( ) ) {
		return gameLocal.isMultiplayer && GetNumPositions( ) > 1 ? BoardPassengerMP( *driver ) : -1;
	}
	if ( spawnArgs.GetBool( "legacy_walker" ) ) {
		const bool				player = driver->IsType( idPlayer::Type );
		const idPhysics_Player *body =
			player ? static_cast<idPhysics_Player *>( static_cast<idPlayer *>( driver )->GetPlayerPhysics( ) ) : NULL;
		if ( !jkx::WalkerBoardSP( player, body && body->GetGroundEntity( ) == this ) ) {
			return -1;
		}
	}
	idVec3 approach = driver->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	approach.z		= 0;
	approach.Normalize( );
	// ValidateBoard uses yaw only, even on a banking speeder.
	const float rightDot = -( approach * idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ] );
	const int added = rvVehicleAnimated::AddDriver( position, driver );
	if ( added >= 0 && !gameLocal.isMultiplayer && driver == gameLocal.GetLocalPlayer( ) ) {
		jkx::ExitViewPromptSP( true );
	}
	if ( added >= 0 && gameLocal.isMultiplayer ) {
		pilotSpawnId = gameLocal.GetSpawnId( driver );
		pilotLife	 = static_cast<jkxMultiplayerPlayer *>( driver )->MountLifeMP( );
	} else if ( added >= 0 && spawnArgs.GetBool( "legacy_walker" ) ) {
		SetWalkerHatch( false );
		jkx::ResetWalkerWeaponSP( spawnArgs );
	} else if ( added >= 0 && GetPosition( 0 )->fl.driverVisible && spawnArgs.GetInt( "veh_numHands" ) == 2 &&
				driver->IsType( idPlayer::Type ) && driver->GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Board grants WP_NONE, keeping only a carried blaster or saber.
		const jkx::weapon_t held = jkxWeaponFire::Equipped( *driver );
		spawnArgs.SetInt( "riderWeapon",
						  held == jkx::weapon_t::WP_SABER ? 1 : ( held == jkx::weapon_t::WP_BLASTER ? 3 : 0 ) );
	}
	if ( added >= 0 && Fighter( ) ) {
		// FighterNPC::Board holds control even on rigs without a boarding clip.
		spawnArgs.SetInt( "boardingUntil", gameLocal.time + 1500 );
		if ( gameLocal.isMultiplayer && ( spawnArgs.GetInt( "q3_spawnflags" ) & 2 ) ) {
			spawnArgs.SetInt( "q3_spawnflags", spawnArgs.GetInt( "q3_spawnflags" ) & ~2 );
			// Board clears suspension even without a scripted drop. A zero
			// duration must not claim one command at the inclusive deadline.
			const int duration = spawnArgs.GetInt( "vehicle_drop_time" );
			if ( duration > 0 ) {
				spawnArgs.SetInt( "vehDropUntil", mpMatchAddMillisecondsClamped( gameLocal.time, duration ) );
			}
		}
	}
	if ( added >= 0 && ConfiguredWalker( ) ) {
		// WalkerNPC::Board delays control even though the pilot is hidden
		// and has no visible rider clip to supply a boarding duration.
		spawnArgs.SetInt( "boardingUntil", gameLocal.time + 1500 );
		jkx::WalkerGaitJK3( animator, 0, spawnArgs.GetFloat( "veh_speedMax" ), false, true );
	}
	if ( added >= 0 ) {
		PlayMountSound( *this, "snd_soundLoop", SND_CHANNEL_AMBIENT );
		if ( gameLocal.isMultiplayer ) {
			// Board plays the one-shot on each new rider. The continuous
			// sound is reconstructed independently from pilot ownership.
			StartSound( "snd_soundOn", SND_CHANNEL_ANY, 0, true, NULL );
		} else {
			PlayMountSound( *this, "snd_soundOn", SND_CHANNEL_BODY );
		}
	}
	if ( added >= 0 && !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		speed = 0;
		spawnArgs.Delete( "animalLeader" );
		spawnArgs.Delete( "investigateDebounceTime" );
	}
	if ( added >= 0 && GetPosition( 0 )->fl.driverVisible ) {
		const bool	animal	   = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
		const int	transfer   = spawnArgs.GetInt( "mountThrow" );
		const char *pose	   = transfer ? ( transfer > 0 ? "BOTH_VS_MOUNTTHROW_L" : "BOTH_VS_MOUNTTHROW_R" )
										  : jkx::BoardingAnimJK3( animal, rightDot );
		idAnimator *rider	   = driver->GetAnimator( );
		const int	clip	   = rider->GetAnim( pose );
		const int	animalClip = animal ? animator.GetAnim( pose ) : 0;
		if ( clip && ( !animal || animalClip ) ) {
			const int length = animal	  ? jkx::NominalAnimLength( animator, animalClip )
							   : transfer ? rider->AnimLength( clip )
										  : jkx::NominalAnimLength( *rider, clip );
			const int until	 = gameLocal.time + ( transfer ? length : jkx::BoardingDurationJK3( animal, length ) );
			spawnArgs.SetInt( "boardingUntil", until );
			if ( gameLocal.isMultiplayer ) {
				boardingPose  = rightDot >= 0.5f ? 1 : rightDot <= -0.5f ? 2 : 3;
				boardingStart = gameLocal.time;
			}
			const int blend =
				gameLocal.isMultiplayer ? RiderBlendJK3MP( *rider, pose ) : jkx::BoardingBlendJK3SP( transfer );
			rider->ClearAllAnims( gameLocal.time, blend );
			rider->PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, blend );
			if ( animal ) {
				const int mountBlend = gameLocal.isMultiplayer ? RiderBlendJK3MP( animator, pose ) : blend;
				animator.PlayAnim( ANIMCHANNEL_ALL, animalClip, gameLocal.time, mountBlend );
			}
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "boarding %d %s %s until=%d\n", gameLocal.time, GetName( ), pose, until );
			}
		} else if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "boarding %d %s missing=%s driver=%s\n", gameLocal.time, GetName( ), pose,
							  driver->GetName( ) );
		}
		// Drive publishes the controller before the first seat input arrives.
		// Do not inherit the previous rider's last pose during that interval.
		UpdateDriverOffset( *GetPosition( 0 ) );
	}
	if ( added >= 0 && spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s driver %s\n", gameLocal.time, GetName( ), driver->GetName( ) );
	}
	return added;
}

static jkxWeaponSaber *RiderSaber( idActor *driver ) {
	if ( !driver || !driver->IsType( idPlayer::Type ) || driver->GetGameTitle( ) != jkx::GAME_JK3 ) {
		return NULL;
	}
	rvWeapon *weapon = static_cast<idPlayer *>( driver )->weapon;
	return weapon && weapon->IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( weapon ) : NULL;
}

bool jkxMount::RemoveDriver( int position, bool force ) {
	if ( position > 0 && gameLocal.isMultiplayer ) {
		if ( position >= GetNumPositions( ) || !rvVehicleAnimated::RemoveDriver( position, force ) ) {
			return false;
		}
		passengerLife[ position - 1 ] = 0;
		seatCamera[ position ].time	  = -1;
		spawnArgs.SetInt( "reboardAfter", gameLocal.time + 1000 );
		return true;
	}
	jkxWeaponSaber *saber = spawnArgs.GetBool( "riderSaber" ) ? RiderSaber( GetPosition( 0 )->GetDriver( ) ) : NULL;
	idActor		   *previous = GetPosition( 0 )->GetDriver( );
	const bool		legacy	 = spawnArgs.GetBool( "legacy_walker" );
	// Campaign Eject refuses an ordinary release while mounting. Arena
	// UpdateRider gates voluntary exits before entering Eject instead.
	if ( !legacy && !gameLocal.isMultiplayer && !force && gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return false;
	}
	// DriveATST uses idle for stationary turns and slopes. RUN1START
	// already owns the legs even during its zero-speed windup.
	if ( legacy && !jkx::WalkerEjectSP( force, animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) ==
												   animator.GetAnim( "idle" ) ) ) {
		return false;
	}
	if ( !rvVehicleAnimated::RemoveDriver( position, force ) ) {
		return false;
	}
	seatCamera[ 0 ].time = -1;
	if ( legacy && previous && health > 0 ) {
		SetWalkerHatch( true );
		PlayMountSound( *this, "snd_hatchOpen", SND_CHANNEL_BODY );
	}
	// Academy Eject reserves the vacated vehicle for a second. Keep this
	// separate from boardingUntil, which drives the seated mount animation.
	if ( gameLocal.isMultiplayer ) {
		weaponTimeMP = 0;
		spawnArgs.Delete( "chargingBank" );
		spawnArgs.Delete( "rocketTarget" );
	}
	pilotSpawnId = 0;
	pilotLife	 = 0;
	boardingPose = 0;
	if ( !spawnArgs.GetBool( "legacy_walker" ) ) {
		spawnArgs.SetInt( "reboardAfter", gameLocal.time + 1000 );
		if ( previous ) {
			spawnArgs.SetInt( "lastPilot", gameLocal.GetSpawnId( previous ) );
		}
	}
	if ( previous ) {
		previous->CancelEvents( &AI_ExitVehicle );
		previous->CancelEvents( &AI_PostExitVehicle );
	}
	if ( gameLocal.isMultiplayer && GetNumPositions( ) > 1 && health > 0 && PromotePassengerMP( ) ) {
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "mount %d %s released force=%d\n", gameLocal.time, GetName( ), force );
		}
		return true;
	}
	if ( previous && previous->IsType( jkxNPC::Type ) && previous->spawnArgs.FindKey( "pilotSide" ) ) {
		static_cast<jkxNPC *>( previous )->FinishPilotSidearm( );
	}
	if ( saber ) {
		saber->EndRiderAttack( );
	}
	if ( spawnArgs.FindKey( "snd_soundLoop" ) ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "mountSound %d %s stopLoop\n", gameLocal.time, GetName( ) );
		}
	}
	spawnArgs.Delete( "riderSaber" );
	spawnArgs.Delete( "riderWeapon" );
	spawnArgs.Delete( "riderRequested" );
	spawnArgs.Delete( "riderSwitching" );
	spawnArgs.Delete( "rocketTarget" );
	spawnArgs.Delete( "chargingBank" );
	spawnArgs.Delete( "pilotSpeed" );
	spawnArgs.Delete( "pilotShotPose" );
	spawnArgs.Delete( "pilotPoseUntil" );
	spawnArgs.Delete( "pilotAvoidSide" );
	spawnArgs.Delete( "pilotYield" );
	spawnArgs.Delete( "pilotSpeedLimit" );
	spawnArgs.Delete( "pilotLeader" );
	spawnArgs.Delete( "pilotPass" );
	spawnArgs.Delete( "pilotPassForward" );
	spawnArgs.Delete( "pilotPassLane" );
	spawnArgs.Delete( "pilotBrake" );
	spawnArgs.Delete( "ramFrames" );
	spawnArgs.Delete( "slideBraking" );
	spawnArgs.Delete( "lastSlideMove" );
	spawnArgs.Delete( "speederYawDelta" );
	spawnArgs.Delete( "speederWasFlying" );
	spawnArgs.Delete( "ramTurn" );
	if ( ConfiguredWalker( ) || spawnArgs.GetFloat( "veh_hoverHeight" ) > 0 ) {
		viewAngles.pitch = 0;
	}
	spawnArgs.Delete( "strafeTime" );
	spawnArgs.Delete( "fighterStrafe" );
	spawnArgs.Delete( "ramVictim" );
	spawnArgs.Delete( "riderLanding" );
	viewAngles.roll = 0;
	viewAxis		= viewAngles.ToMat3( );
	spawnArgs.Delete( "boardingUntil" );
	spawnArgs.Delete( "boardingVelocity" );
	spawnArgs.Delete( "animalDismount" );
	spawnArgs.Delete( "animalExitRight" );
	if ( health > 0 && !vfl.scripted && !legacy && !Fighter( ) &&
		 ( gameLocal.isMultiplayer || jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time ).Done( ) ) ) {
		if ( ConfiguredWalker( ) ) {
			if ( gameLocal.isMultiplayer ) {
				viewAxis = jkx::WalkerPoseJK3( animator, viewAngles );
			}
			jkx::WalkerGaitJK3( animator, 0, spawnArgs.GetFloat( "veh_speedMax" ), false, false );
		} else {
			animator.CycleAnim( ANIMCHANNEL_ALL, animator.GetAnim( "idle" ), gameLocal.time, 100 );
		}
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s released force=%d\n", gameLocal.time, GetName( ), force );
	}
	return true;
}

// SP CG_ScanForCrosshairEntity distinguishes exposed riders from enclosed pilots.
// The camera boom is never a firing origin.
bool jkxMount::GetNominalShotRay( idVec3 &start, idVec3 &direction ) {
	const rvVehiclePosition *seat = GetPosition( 0 );
	if ( !seat->GetDriver( ) || !seat->fl.inputValid || health <= 0 ||
		 gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return false;
	}
	if ( spawnArgs.GetBool( "legacy_walker" ) ) {
		const int index = spawnArgs.GetBool( "walkerSideActive" ) ? 3 : 1;
		idVec3	  offset;
		if ( spawnArgs.GetInt( va( "armDamage%d", index ) ) > 40 || !TagPoint( va( "muzzle%d", index ), offset ) ) {
			return false;
		}
		start	  = VehicleOrigin( ) + offset * viewAxis;
		direction = seat->mInputAngles.ToForward( );
	} else if ( seat->fl.driverVisible ) {
		start	  = seat->GetDriver( )->GetEyePosition( );
		direction = seat->mInputAngles.ToForward( );
	} else {
		start	  = physicsObj.GetOrigin( );
		direction = viewAxis[ 0 ];
	}
	return true;
}

static idCVar pm_vehiclePitch( "pm_vehiclePitch", "0", CVAR_GAME | CVAR_FLOAT | CVAR_ROM,
							   "Mounted mouse pitch coefficient" );
static idCVar pm_vehicleYaw( "pm_vehicleYaw", "0", CVAR_GAME | CVAR_FLOAT | CVAR_ROM, "Mounted mouse yaw coefficient" );

void jkxMount::SetPilotLook( const idPlayer &viewer, const rvVehicle *mounted ) {
	float pitch = 0;
	float yaw	= 0;
	if ( mounted && mounted->IsType( jkxMount::Type ) && viewer.health > 0 && !viewer.spectating &&
		 mounted->GetNumPositions( ) && mounted->GetPosition( 0 )->GetDriver( ) == &viewer ) {
		const jkxMount *vehicle = static_cast<const jkxMount *>( mounted );
		if ( vehicle->Fighter( ) ) {
			vehicle->FighterLookRates( pitch, yaw );
		}
	}
	if ( pm_vehiclePitch.GetFloat( ) != pitch ) {
		pm_vehiclePitch.SetFloat( pitch );
	}
	if ( pm_vehicleYaw.GetFloat( ) != yaw ) {
		pm_vehicleYaw.SetFloat( yaw );
	}
}

bool jkxMount::UnrestrainedPitchRollJK3MP( ) const {
	// BG_UnrestrainedPitchRoll is a server option for real fighter pilots.
	return gameLocal.isMultiplayer && Fighter( ) && gameLocal.serverInfo.GetBool( "bg_fighterAltControl" ) &&
		   GetNumPositions( ) && GetPosition( 0 )->GetDriver( ) &&
		   GetPosition( 0 )->GetDriver( )->IsType( idPlayer::Type );
}

// CG_OffsetThirdPersonView and G_EstimateCamPos face the clipped target,
// falling back to the requested forward axis for degenerate and axial rays.
static idMat3 SeatFocusAxisJK3MP( const idVec3 &target, const idVec3 &eye, const idVec3 &forward ) {
	idVec3 direction = target - eye;
	if ( !direction.Normalize( ) || !direction.x || !direction.y ) {
		direction = forward;
	}
	return direction.ToAngles( ).ToMat3( );
}

// CG_CalcIdealThirdPersonViewTarget and G_EstimateCamPos both lift the
// rider's origin along world Z, even when the vehicle banks. Native eye
// height includes the translation from Raven's origin to the foot plane.
static idVec3 SeatFocusJK3( const idActor &rider ) {
	return rider.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, rider.EyeHeight( ) );
}

void jkxMount::GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) {
	const rvVehiclePosition *seat		= GetPosition( position );
	idAngles				 angles		= seat->fl.inputValid ? seat->mInputAngles : viewAxis.ToAngles( );
	const bool				 arena		= gameLocal.isMultiplayer;
	const bool				 freeFlight = UnrestrainedPitchRollJK3MP( );
	const idActor			*rider		= seat->GetDriver( );
	const bool	  chase = !freeFlight && GetGameTitle( ) == jkx::GAME_JK3 && rider && rider->IsType( idPlayer::Type ) &&
						  position >= 0 && position <= maxPassengers;
	seatCamera_t *history = chase ? &seatCamera[ position ] : NULL;
	const int	  riderId = chase ? gameLocal.GetSpawnId( rider ) : 0;
	const int elapsed = history ? jkx::SeatElapsedJK3( gameLocal.time, history->time, riderId, history->rider ) : -1;
	if ( freeFlight && position >= 0 && position <= maxPassengers ) {
		seatCamera[ position ].time = -1;
	}
	// CG_CalcViewValues uses the predicted hull here. Pilot input leads the
	// bank and can differ from the actual orientation during a forced turn.
	if ( jkx::SeatHullAnglesJK3MP( freeFlight, position,
								   arena && Fighter( ) && spawnArgs.GetBool( "veh_hideRider" ) ) ) {
		angles = viewAngles;
	}
	const bool	legacy	   = spawnArgs.GetBool( "legacy_walker" );
	const bool	configured = spawnArgs.GetBool( "veh_cameraOverride" );
	const float strafe	   = arena && configured ? spawnArgs.GetInt( "fighterStrafe" ) / 2000.0f : 0;
	float		range	   = legacy		  ? 240
							 : configured ? jkx::StrafeRangeJK3MP( spawnArgs.GetFloat( "veh_cameraRange" ), strafe )
										  : pm_thirdPersonRange.GetFloat( );
	float		vertical = configured ? spawnArgs.GetFloat( "veh_cameraVertOffset" ) : pm_thirdPersonHeight.GetFloat( );
	if ( !legacy && !configured && ( chase || freeFlight ) ) {
		range = jkx::ChaseRangeJK3( range );
		vertical += 16.0f;
	}
	const float lateral =
		arena && configured
			? jkx::SeatLeftOffsetJK3MP( jkx::StrafeOffsetJK3MP( spawnArgs.GetFloat( "veh_cameraHorzOffset" ), strafe ),
										freeFlight )
		: GetGameTitle( ) == jkx::GAME_JK3
			? jkx::SeatLeftOffsetJK3MP( cvarSystem->GetCVarFloat( "cg_thirdPersonHorzOffset" ), freeFlight )
			: 0;
	float		 yaw   = pm_thirdPersonAngle.GetFloat( );
	const idMat3 local = angles.ToMat3( );
	if ( legacy ||
		 ( arena && configured && !freeFlight && spawnArgs.GetBool( "veh_cameraPitchDependantVertOffset" ) ) ) {
		const float pitch = idMath::AngleNormalize180( angles.pitch );
		vertical		  = jkx::SeatHeight( pitch, legacy );
		angles.pitch	  = pitch - pitch * 0.75f;
	} else if ( configured ) {
		angles.pitch += spawnArgs.GetFloat( "veh_cameraPitchOffset" );
	} else if ( chase || freeFlight ) {
		angles.pitch += cvarSystem->GetCVarFloat( "cg_thirdPersonPitchOffset" );
	}
	if ( !arena && configured && gameLocal.time > turboTime &&
		 !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		idActor *driver = seat->GetDriver( );
		if ( seat->fl.inputValid && seat->mInputCmd.rightmove && ( seat->mInputCmd.buttons & BUTTON_USE ) ) {
			// Strafe and use put the camera in front of the bike, except during turbo.
			range *= -2;
			yaw = seat->mInputCmd.rightmove > 0 ? 20 : -20;
		} else if ( driver && driver->IsType( idPlayer::Type ) ) {
			if ( idActor *enemy = jkx::PlayerLookEnemy( *static_cast<idPlayer *>( driver ) ) ) {
				idVec3		direction = enemy->GetPhysics( )->GetOrigin( ) - driver->GetPhysics( )->GetOrigin( );
				const float distance  = direction.Normalize( );
				range				  = jkx::PullbackJK3SP( range, distance, direction * viewAxis[ 0 ] );
			}
		}
	}
	if ( !arena && seat->GetDriver( ) && seat->GetDriver( )->IsType( idPlayer::Type ) ) {
		idPlayer &viewer = *static_cast<idPlayer *>( seat->GetDriver( ) );
		if ( viewer.spawnArgs.FindKey( "matrixSpeeder" ) ) {
			float pitchOffset = 0.0f;
			jkx::MatrixViewSP( viewer, range, range, yaw, pitchOffset );
			angles.pitch += pitchOffset;
		} else {
			jkx::MatrixFocusViewJK3SP( viewer, range, yaw );
		}
	}
	angles.yaw += yaw;
	if ( !freeFlight ) {
		const float limit = chase ? jkx::SeatPitchLimitJK3( arena, elapsed < 0 ) : 80.0f;
		angles.pitch	  = idMath::ClampFloat( -limit, limit, idMath::AngleNormalize180( angles.pitch ) );
	}
	axis = angles.ToMat3( );
	idVec3 pivot = physicsObj.GetOrigin( );
	if ( chase ) {
		pivot = SeatFocusJK3( *rider );
	} else if ( freeFlight && rider ) {
		// CG_OffsetFighterView starts at ps.origin without adding viewheight.
		pivot	= rider->GetPhysics( )->GetOrigin( );
		pivot.z = jkx::VehicleOriginHeightJK3( pivot.z );
	} else if ( seat->fl.driverVisible ) {
		pivot += ( seat->mDriverOffset + idVec3( 0, 0, 30 ) ) * viewAxis;
	}
	// Free flight lifts in the banked fighter frame before pulling back along the camera axis.
	const idVec3 ideal =
		pivot + ( freeFlight ? local[ 2 ] * vertical + local[ 1 ] * lateral : idVec3( 0, 0, vertical ) );
	const idBounds camera( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) );
	trace_t		   trace;
	idVec3		   focus = ideal;
	idVec3		   eye	 = ideal - axis[ 0 ] * range;
	if ( history ) {
		// CG_UpdateThirdPersonTargetDamp keeps a mounted MP focus tight.
		// Campaign smooths both endpoints independently in real time.
		const float setting	   = cvarSystem->GetCVarFloat( "cg_thirdPersonCameraDamp" );
		float		interval   = float( elapsed );
		float		targetDamp = 1.0f;
		float		cameraDamp;
		if ( arena ) {
			cameraDamp = jkx::SeatDampingJK3MP( setting, jkx::InHyperspaceJK3MP( gameLocal.time, hyperSpaceTime ) );
		} else {
			const idEntity *ground = physicsObj.GetGroundEntity( );
			const bool		moving = ground && ground->IsType( idMover::Type ) &&
									 ground->GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) > 0;
			interval   = jkx::ChaseIntervalSP( moving ? -1 : elapsed,
											   cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) );
			targetDamp = cvarSystem->GetCVarFloat( "cg_thirdPersonTargetDamp" );
			const float turn = idMath::Fabs( idMath::AngleNormalize180( angles.yaw - history->yaw ) );
			cameraDamp		 = jkx::ChaseDamping( true, setting, angles.pitch, jkx::ChaseStiffness( turn, elapsed ) );
		}
		jkx::ChasePoint( history->target, focus, targetDamp, interval );
		if ( jkx::SeatCarryLateralJK3( elapsed, cameraDamp ) ) {
			history->eye += history->lateral;
		}
		jkx::ChasePoint( history->eye, eye, cameraDamp, interval );
		focus = history->target;
		eye	  = history->eye;
	}
	gameLocal.TraceBounds( this, trace, pivot, focus, camera, MASK_SOLID | CONTENTS_PLAYERCLIP, this );
	const idVec3 target = trace.endpos;
	gameLocal.TraceBounds( this, trace, target, freeFlight ? target - axis[ 0 ] * range : eye, camera,
						   MASK_SOLID | CONTENTS_PLAYERCLIP, this );
	origin = trace.endpos;
	if ( history ) {
		history->time	= gameLocal.time;
		history->rider	= riderId;
		history->yaw	= angles.yaw;
		history->target = target;
		history->eye	= origin;
	}
	if ( arena && !freeFlight ) {
		axis = SeatFocusAxisJK3MP( target, origin, axis[ 0 ] );
	} else if ( history ) {
		const idVec3 ray = target - origin;
		axis			 = ( ray.LengthSqr( ) < 1.0f ? axis[ 0 ] : ray ).ToAngles( ).ToMat3( );
	}
	if ( history ) {
		history->lateral = axis[ 1 ] * lateral;
		origin += history->lateral;
	} else if ( arena && !freeFlight ) {
		origin += axis[ 1 ] * lateral;
	}
}

jkxMount::~jkxMount( ) {
	ReleaseReplicaMP( );
	StopExhaust( );
}

void jkxMount::StopExhaust( ) {
	burnerPulses.Clear( );
	nextBurner	  = 0;
	pendingBurner = -1;
	ClearExhaustMesh( );
}

void jkxMount::EmitBurner( int bolt, const idVec3 &origin, const idMat3 &axis ) {
	// FX_CreateEffect samples the endpoints once. The random interpolation
	// flag then chooses a fraction of that interval on every update.
	const idVec3  sizes	  = spawnArgs.GetVector( "burnerSize" );
	const idVec3  lengths = spawnArgs.GetVector( "burnerLength" );
	idRandom	  random( gameLocal.time ^ entityNumber ^ ( bolt << 8 ) );
	burnerPulse_t pulse;
	pulse.birth		= gameLocal.time;
	pulse.bolt		= bolt;
	pulse.radiusEnd = sizes.x + random.RandomFloat( ) * ( sizes.y - sizes.x );
	pulse.lengthEnd = lengths.y + random.RandomFloat( ) * ( lengths.z - lengths.y );
	pulse.origin	= origin;
	pulse.axis		= axis;
	burnerPulses.Append( pulse );
}

void jkxMount::ClearExhaustMesh( ) {
	if ( exhaustHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( exhaustHandle );
		exhaustHandle = -1;
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "exhaust %d %s off\n", gameLocal.time, GetName( ) );
		}
	}
	if ( exhaustModel ) {
		renderModelManager->FreeModel( exhaustModel );
		exhaustModel = NULL;
	}
}

bool jkxMount::VehiclePulse( const char *tag, const char *effect, bool surface, idVec3 *point, idVec3 *normal,
							 const idDict *weapon ) {
	idVec3 base;
	idVec3 first;
	idVec3 second;
	if ( !TagPoint( tag, base ) || !TagPoint( va( "%sVertex0", tag ), first ) ||
		 !TagPoint( va( "%sVertex1", tag ), second ) ) {
		return false;
	}
	// FxSystem uses the tag's Y axis for the direction of emission.
	idMat3 axis;
	axis[ 1 ] = first - base;
	if ( !axis[ 1 ].Normalize( ) ) {
		return false;
	}
	axis[ 0 ] = second - first;
	axis[ 0 ] -= axis[ 1 ] * ( axis[ 1 ] * axis[ 0 ] );
	if ( !axis[ 0 ].Normalize( ) ) {
		return false;
	}
	axis[ 2 ] = axis[ 0 ].Cross( axis[ 1 ] );
	// CG_CreateSurfaceSmoke uses the original tag's positive Z, without
	// the axis exchange performed by the bolted effect scheduler.
	const idMat3 direction = surface ? ( -axis[ 2 ] * renderEntity.axis ).ToMat3( ) : axis * renderEntity.axis;
	const idVec3 position  = renderEntity.origin + base * renderEntity.axis;
	if ( point ) {
		*point = position;
	}
	if ( normal ) {
		*normal = direction[ 0 ];
	}
	if ( weapon ) {
		// EVENT_PLAYEFFECT transmits the posed local offset and axis. A
		// joint-only event would lose the weighted GLM tag's offset.
		PlayEffect( gameLocal.GetEffect( *weapon, effect ), position, direction, false, vec3_origin, true, false );
	} else if ( surface ) {
		// CG_CreateSurfaceSmoke and detached fragments stay in world space.
		gameLocal.PlayEffect( spawnArgs, effect, position, direction );
	} else {
		// Bolted fighter exhaust and SP armor and turbo pulses follow the
		// hull between scheduler ticks. The next pulse samples the tag again.
		PlayEffect( gameLocal.GetEffect( spawnArgs, effect ), position, direction, false, vec3_origin, false, false );
	}
	return true;
}

void jkxMount::UpdateSpeederEffectsJK3SP( ) {
	if ( IsHidden( ) || vfl.dead || spawnArgs.GetBool( "vehDestroyed" ) ) {
		return;
	}
	const int now = gameLocal.time;
	if ( spawnArgs.FindKey( "fx_armorLow" ) &&
		 jkx::SpeederSmokeJK3SP( spawnArgs.GetBool( "vehArmorLow" ), health, healthMax ) ) {
		spawnArgs.SetBool( "vehArmorLow", true );
		// CG_BoltedEffects retries on the next frame when the coin toss fails.
		const int next = spawnArgs.GetInt( "vehNextSmoke" );
		if ( next <= now && jkx::VehicleSmokeDueJK3SP( now, next, gameLocal.random.RandomInt( 2 ) ) ) {
			spawnArgs.SetInt( "vehNextSmoke", now + 50 );
			VehiclePulse( "driver", "fx_armorLow" );
		}
	}
	// The fire loop starts at zero armor even on a driverless wreck. It
	// coexists with smoke until DeathUpdate removes the hull.
	if ( health <= 0 && spawnArgs.FindKey( "fx_armorGone" ) &&
		 jkx::VehicleLoopDueJK3SP( now, spawnArgs.GetInt( "vehNextFire" ) ) ) {
		spawnArgs.SetInt( "vehNextFire", now + spawnArgs.GetInt( "armorGoneDelay" ) );
		VehiclePulse( "driver", "fx_armorGone" );
	}
	if ( now < turboTime && spawnArgs.FindKey( "fx_turboStart" ) && spawnArgs.FindKey( "fx_vehTurbo" ) &&
		 jkx::VehicleLoopDueJK3SP( now, spawnArgs.GetInt( "vehNextTurbo" ) ) ) {
		spawnArgs.SetInt( "vehNextTurbo", now + spawnArgs.GetInt( "vehTurboDelay" ) );
		for ( int i = 1; i <= 4; ++i ) {
			const idStr tag = va( "exhaust%d", i );
			if ( !VehiclePulse( tag, "fx_vehTurbo" ) ) {
				break;
			}
		}
	}
}

// SpeederNPC::Update gates both bolts on longitudinal input, including reverse.
// Render handles are transient. The seat command rebuilds them after load.
void jkxMount::UpdateExhaust( ) {
	const int delay = spawnArgs.GetInt( "burnerDelay" );
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	idPlayer  *viewer		= gameLocal.GetLocalPlayer( );
	const bool academyArena = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
	if ( academyArena ) {
		if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
			StopExhaust( );
			return;
		}
		UpdateEffectsJK3MP( );
	}
	if ( delay <= 0 ) {
		return;
	}
	if ( IsHidden( ) ) {
		StopExhaust( );
		return;
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		UpdateSpeederEffectsJK3SP( );
		const bool active = HasDrivers( ) && health > 0 && !vfl.scripted && !IsFrozen( ) && IsMovementEnabled( ) &&
							GetPosition( 0 )->mInputCmd.forwardmove;
		if ( jkx::BurnerBirthJK3SP( gameLocal.time, delay, active, nextBurner, pendingBurner ) ) {
			for ( int i = 1; i <= 4 && spawnArgs.FindKey( va( "exhaust%dBone0", i ) ); ++i ) {
				EmitBurner( i, vec3_origin, mat3_identity );
			}
		}
	}
	// ships/burner uses FxTemplate's default life, independent of repeatDelay.
	for ( int i = burnerPulses.Num( ) - 1; i >= 0; --i ) {
		if ( !jkx::CylinderVisible( gameLocal.time - burnerPulses[ i ].birth, 50 ) ) {
			burnerPulses.RemoveIndex( i );
		}
	}
	if ( !burnerPulses.Num( ) ) {
		ClearExhaustMesh( );
		return;
	}
	const idMaterial *shader = declManager->FindMaterial( spawnArgs.GetString( "mtr_exhaust" ), false );
	if ( !shader ) {
		return;
	}
	if ( !exhaustModel ) {
		exhaustModel = renderModelManager->AllocModel( );
	}
	exhaustModel->InitEmpty( "_vehicle_exhaust" );
	const idVec3	sizes	= spawnArgs.GetVector( "burnerSize" );
	const idVec3	lengths = spawnArgs.GetVector( "burnerLength" );
	const idVec3	rgb		= spawnArgs.GetVector( "burnerRGB" );
	const idVec3	end		= spawnArgs.GetVector( "burnerEndRGB" );
	const renderView_t *view		 = viewer ? viewer->GetRenderView( ) : NULL;
	const float			nearCull	 = academyArena ? cvarSystem->GetCVarFloat( "fx_nearCull" ) : 0.0f;
	const int			maxSides	 = jkx::ThermalSides( gameLocal.isMultiplayer, 0.0f, 90.0f );
	const int			bolts		 = burnerPulses.Num( );
	int					visibleBolts = 0;
	srfTriangles_t *tris  = exhaustModel->AllocSurfaceTriangles( bolts * ( maxSides + 1 ) * 2, bolts * maxSides * 6 );
	tris->numVerts		  = 0;
	tris->numIndexes	  = 0;
	tris->bounds.Clear( );
	tris->tangentsCalculated = true;
	for ( int n = 0; n < bolts; ++n ) {
		const burnerPulse_t &pulse = burnerPulses[ n ];
		const int			 i	   = pulse.bolt;
		idVec3				 base, side, axis;
		if ( academyArena ) {
			// CG_VehicleEffects emits a free pulse at the speeder's old port.
			// Keep it stationary while the local mesh follows the hull.
			const idMat3 inverse = renderEntity.axis.Transpose( );
			base				 = ( pulse.origin - renderEntity.origin ) * inverse;
			axis				 = pulse.axis[ 0 ] * inverse;
			side				 = pulse.axis[ 1 ] * inverse;
		} else {
			idVec3 first, second;
			if ( !TagPoint( va( "exhaust%d", i ), base ) || !TagPoint( va( "exhaust%dVertex0", i ), first ) ||
				 !TagPoint( va( "exhaust%dVertex1", i ), second ) ) {
				continue;
			}
			// FxSystem's bolt axis zero is the GLM tag's positive Y axis.
			side = first - base;
			side.Normalize( );
			axis = second - first;
			axis -= side * ( side * axis );
			axis.Normalize( );
		}
		idRandom random( gameLocal.time ^ entityNumber ^ ( i << 8 ) ^ int( pulse.birth * 127u ) );
		const float radius = 1.0f + random.RandomFloat( ) * ( pulse.radiusEnd - 1.0f );
		const float length = lengths.x + random.RandomFloat( ) * ( pulse.lengthEnd - lengths.x );
		// Constant gain from the fl_blue2orange shader wave at phase 0.6.
		const idVec3 tint  = ( rgb + ( end - rgb ) * random.RandomFloat( ) ) * 0.524f;
		const idVec3 origin = renderEntity.origin + base * renderEntity.axis;
		if ( view && academyArena ) {
			const idVec3 delta = origin - view->vieworg;
			if ( !jkx::CylinderInView( academyArena, delta * view->viewaxis[ 0 ], delta.LengthSqr( ), nearCull ) ) {
				continue;
			}
		}
		const idVec3 center = origin + ( axis * renderEntity.axis ) * ( 0.5f * length );
		const int	 sides =
			view ? jkx::ThermalSides( gameLocal.isMultiplayer, ( center - view->vieworg ).Length( ), view->fov_x )
				 : maxSides;
		++visibleBolts;
		const int	 start = tris->numVerts;
		for ( int j = 0; j <= sides; ++j ) {
			const float	 u		= float( j ) / sides;
			const idVec3 radial = j == sides ? side : idRotation( vec3_origin, axis, u * 360.0f ) * side;
			for ( int k = 0; k < 2; ++k ) {
				idDrawVert &v = tris->verts[ tris->numVerts++ ];
				v.Clear( );
				const jkx::cylinderRim_t rim = jkx::CylinderRim( k != 0, length, radius, sizes.z );
				v.xyz						 = base + axis * rim.offset + radial * rim.radius;
				v.st.Set( u, rim.t );
				v.SetColor( PackColor( idVec4( tint.x, tint.y, tint.z, 1 ) ) );
				tris->bounds.AddPoint( v.xyz );
			}
			if ( j < sides ) {
				const int offsets[] = { 0, 1, 2, 2, 1, 3 };
				for ( int offset : offsets ) {
					tris->indexes[ tris->numIndexes++ ] = start + j * 2 + offset;
				}
			}
		}
	}
	modelSurface_t surface = { };
	surface.shader		   = shader;
	surface.geometry	   = tris;
	exhaustModel->AddSurface( surface );
	if ( !tris->numVerts ) {
		ClearExhaustMesh( );
		return;
	}
	renderEntity_t effect = { };
	effect.entityNum	  = entityNumber;
	effect.origin		  = renderEntity.origin;
	effect.axis			  = renderEntity.axis;
	effect.bounds		  = tris->bounds.Expand( 1 );
	effect.hModel		  = exhaustModel;
	effect.forceUpdate	  = true;
	effect.noShadow		  = true;
	if ( exhaustHandle == -1 ) {
		exhaustHandle = gameRenderWorld->AddEntityDef( &effect );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "exhaust %d %s on bolts=%d start=%s tip=%s\n", gameLocal.time, GetName( ), visibleBolts,
							  tris->verts[ 0 ].xyz.ToString( 1 ), tris->verts[ 1 ].xyz.ToString( 1 ) );
		}
	} else {
		gameRenderWorld->UpdateEntityDef( exhaustHandle, &effect );
	}
}

void jkxMount::Think( ) {
	if ( gameLocal.isMultiplayer ) {
		if ( gameLocal.isClient ) {
			ClientPredictionThink( );
			return;
		}
		CheckPilotMP( );
	}
	if ( health > 0 && spawnArgs.FindKey( "vehiclePilotCheck" ) ) {
		idEntityPtr<idEntity> owner( this );
		CheckPilotTimeoutJK3( );
		if ( !owner.GetEntity( ) ) {
			return;
		}
	}
	// Keep Q4's seat and physics tick without accumulating a second root delta.
	const idVec3 start = physicsObj.GetOrigin( );
	rvVehicle::Think( );
	if ( gameLocal.isServer && gameLocal.isMultiplayer ) {
		SendGaugesJK3MP( -1 );
	}
	// SP PMove measures the distance actually travelled. A slide can change
	// the final velocity after the vehicle has already covered part of the step.
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && gameLocal.GetMSec( ) > 0 ) {
		resultSpeed = ( physicsObj.GetOrigin( ) - start ).Length( ) / MS2SEC( gameLocal.GetMSec( ) );
		if ( resultSpeed > 5.0f && spawnArgs.GetFloat( "veh_hoverHeight" ) > 0 ) {
			spawnArgs.SetInt( "lastSlideMove", gameLocal.time );
		}
	}
	UpdateExhaust( );
	const int frames = spawnArgs.GetInt( "ramFrames" );
	if ( frames && spawnArgs.GetBool( "ramTurn" ) && !IsFrozen( ) && !vfl.scripted && IsMovementEnabled( ) ) {
		spawnArgs.SetInt( "ramFrames", frames + ( frames < 0 ? 1 : -1 ) );
	}
}

bool jkxMount::FootPoint( bool left, idVec3 &world ) {
	idVec3 point;
	if ( !TagPoint( left ? "l_foot" : "r_foot", point ) ) {
		return false;
	}
	world = renderEntity.origin + point * renderEntity.axis;
	return true;
}

bool jkxMount::TagPoint( const char *prefix, idVec3 &point ) {
	point = vec3_origin;
	for ( int i = 0; i < 4; ++i ) {
		const char *bone = spawnArgs.GetString( va( "%sBone%d", prefix, i ) );
		if ( !bone[ 0 ] ) {
			return i > 0;
		}
		idVec3				origin;
		idMat3				axis;
		const jointHandle_t joint = animator.GetJointHandle( bone );
		if ( joint == INVALID_JOINT || !animator.GetJointTransform( joint, gameLocal.time, origin, axis ) ) {
			return false;
		}
		point += ( origin + spawnArgs.GetVector( va( "%sPoint%d", prefix, i ) ) * axis ) *
				 spawnArgs.GetFloat( va( "%sWeight%d", prefix, i ) );
	}
	return true;
}

// AnimateRiders selects the attack side. FireWeapon follows the active pose
// until its final frame, even when the player reverses strafe during the shot.
static void RiderBlasterPose( idPlayer &player, const idMat3 &axis, bool animal, const char *pose, int rightMove,
							  bool attack, bool trace ) {
	idAnimator	&animator = *player.GetAnimator( );
	idAnimBlend *current  = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const char	*prefix	  = animal ? "BOTH_VT_" : "BOTH_VS_";
	const char	*active	  = current->AnimFullName( );
	int			 side	  = 0;
	idActor		*enemy	  = jkx::PlayerLookEnemy( player );
	idVec3		 toEnemy  = vec3_origin;
	if ( enemy ) {
		toEnemy = enemy->GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetOrigin( );
		toEnemy.Normalize( );
	}
	if ( active && current->GetEndTime( ) > gameLocal.time && !idStr::Icmpn( active, prefix, 8 ) &&
		 ( !idStr::Icmp( active + 8, "ATL_G" ) || !idStr::Icmp( active + 8, "ATR_G" ) ||
		   !idStr::Icmp( active + 8, "ATF_G" ) ) ) {
		side = active[ 10 ] == 'L' ? -1 : ( active[ 10 ] == 'R' ? 1 : 0 );
	} else {
		side				  = jkx::RiderAimSideJK3( rightMove, -( toEnemy * axis[ 1 ] ) );
		const char *suffix	  = side < 0 ? "ATL_G" : ( side > 0 ? "ATR_G" : "ATF_G" );
		const bool	turbo	  = !idStr::Icmp( pose + 8, "TURBO" );
		const bool	looking	  = !animal && !idStr::Icmpn( pose + 8, "LOOK", 4 );
		const bool	airborne  = !animal && !idStr::Icmp( pose + 8, "AIR" );
		const bool	landing	  = !animal && !attack && !idStr::Icmp( pose + 8, "LAND" );
		const bool	finishing = active && !attack && !looking && !turbo && !airborne &&
								current->GetEndTime( ) > gameLocal.time && !idStr::Icmp( active, "BOTH_VS_LAND_G" );
		const idStr name	  = attack			   ? va( "%s%s", prefix, suffix )
								: turbo || looking ? pose
								: animal		   ? "BOTH_VT_IDLE_G"
												   : va( "%s_G", pose );
		const int	clip = animator.GetAnim( name );
		if ( clip && !finishing && ( attack || current->AnimNum( ) != clip ) ) {
			animator.ClearAllAnims( gameLocal.time, 0 );
			if ( attack || landing ) {
				animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 100 );
			} else {
				const int blend = jkx::RiderPoseBlendJK3SP( looking, turbo, airborne );
				animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, blend );
			}
		}
	}
	idVec3 direction = side ? axis[ 1 ] * float( -side ) : axis[ 0 ];
	if ( attack && enemy && gameLocal.time >= player.weapon->GetNextAttackTime( ) &&
		 player.weapon->AmmoAvailable( ) != 0 ) {
		if ( toEnemy * direction > 0.75f && !gameLocal.random.RandomInt( 3 ) ) {
			direction = toEnemy;
		} else {
			for ( int i = 0; i < 3; ++i ) {
				direction[ i ] += gameLocal.random.CRandomFloat( ) * 0.1f;
			}
			direction.Normalize( );
		}
	}
	if ( player.weapon->RiderBlasterJK3( direction, attack ) && trace ) {
		gameLocal.Printf( "riderBlaster %d pose=%s side=%d ammo=%d\n", gameLocal.time,
						  animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( ), side,
						  player.weapon->AmmoAvailable( ) );
	}
}

bool jkxMount::UpdateDriverOffset( rvVehiclePosition &seat ) {
	idVec3 point;
	if ( !seat.fl.driverVisible || seat.mDriverJoint == INVALID_JOINT || !TagPoint( "driver", point ) ) {
		return false;
	}
	// Both rider and mount use native foot origins. Their 24-unit lifts
	// cancel for the driver tag, unlike a world-space muzzle or exhaust.
	seat.mDriverOffset = point;
	return true;
}

void jkxMount::AttachRiders( ) {
	rvVehiclePosition *seat	  = GetPosition( 0 );
	idActor			  *driver = seat->GetDriver( );
	if ( !driver || !UpdateDriverOffset( *seat ) || gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return;
	}
	const bool	animal	= !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
	const bool	crash	= spawnArgs.GetBool( "vehCrashing" );
	if ( crash ) {
		spawnArgs.Delete( "vehCrashing" );
	}
	const bool	looking = !gameLocal.isMultiplayer && seat->fl.inputValid &&
						  !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) &&
						  ( seat->mInputCmd.buttons & BUTTON_USE );
	const char *look	= jkx::SpeederLookJK3SP( looking, looking ? seat->mInputCmd.rightmove : 0, false );
	const char *pose	= animal ? "BOTH_VT_IDLE1" : "BOTH_VS_IDLE";
	if ( gameLocal.isMultiplayer ) {
		pose = jkx::RiderPoseJK3MP( animal, speed, spawnArgs.GetFloat( "veh_speedMax" ) );
	} else if ( look ) {
		pose = look;
	} else if ( gameLocal.time < turboTime && ( !animal || speed > 0 ) ) {
		pose = animal ? "BOTH_VT_TURBO" : "BOTH_VS_TURBO";
	} else if ( !animal && spawnArgs.GetBool( "vehFlying" ) ) {
		pose = "BOTH_VS_AIR";
	} else if ( !animal && crash ) {
		pose = "BOTH_VS_LAND";
	} else if ( !animal && idMath::Fabs( viewAngles.roll ) >= 20.0f ) {
		pose = viewAngles.roll < 0 ? "BOTH_VS_LEANL" : "BOTH_VS_LEANR";
	}
	if ( gameLocal.isMultiplayer && driver->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( driver )->RiderWeaponJK3MP( *this, animal, pose, seat->mInputCmd ) ) {
		return;
	}
	if ( !gameLocal.isMultiplayer && driver->IsType( idPlayer::Type ) && driver->GetGameTitle( ) == jkx::GAME_JK3 &&
		 spawnArgs.GetInt( "veh_numHands" ) == 2 && health > 0 && driver->health > 0 ) {
		idPlayer		&player = *static_cast<idPlayer *>( driver );
		const usercmd_t &input = seat->mInputCmd;
		// Keep the old seat state when loading a save from before WP_NONE.
		if ( !spawnArgs.FindKey( "riderWeapon" ) ) {
			spawnArgs.SetInt( "riderWeapon", spawnArgs.GetBool( "riderSaber" ) ? 1 : 0 );
		}
		const int  selected = spawnArgs.GetInt( "riderWeapon" );
		const int  slot		= selected ? jkxWeaponFire::RetailWeaponSlotSP( player, selected ) : -1;
		const bool active = spawnArgs.GetBool( "riderSaber" );
		if ( active && ( selected != 1 || !player.spawnArgs.GetBool( "saber_active", "1" ) ) ) {
			if ( jkxWeaponSaber *saber = RiderSaber( driver ) ) {
				saber->EndRiderAttack( );
			}
			spawnArgs.Delete( "riderSaber" );
		}
		if ( selected && slot >= 0 && player.GetCurrentWeapon( ) != slot &&
			 ( !player.weapon || gameLocal.time >= player.weapon->GetNextAttackTime( ) ) ) {
			player.SetWeapon( slot );
			if ( player.weapon ) {
				player.weapon->Hide( );
			}
		}
		const bool attack = !spawnArgs.GetBool( "riderSwitching" ) && IsShootingEnabled( ) &&
							player.WeaponIsEnabled( ) && !gameLocal.inCinematic && ( input.buttons & BUTTON_ATTACK ) &&
							!( input.buttons & BUTTON_ZOOM );
		if ( selected == 1 && player.spawnArgs.GetBool( "saber_active", "1" ) ) {
			jkxWeaponSaber *saber = RiderSaber( driver );
			const bool		boostRight = animal && speed > 0.0f && gameLocal.time < turboTime;
			idActor		   *enemy = attack && !boostRight && !input.rightmove ? jkx::PlayerLookEnemy( player ) : NULL;
			const float		enemyRight =
				enemy ? ( player.GetPhysics( )->GetOrigin( ) - enemy->GetPhysics( )->GetOrigin( ) ) * viewAxis[ 1 ]
					  : 0.0f;
			const int side = jkx::RiderSaberSideJK3SP( boostRight, input.rightmove, enemy != NULL, enemyRight );
			if ( saber && saber->RiderAttack( animal, pose, attack, side, spawnArgs.GetBool( "trace_vehicle" ) ) ) {
				if ( !active ) {
					spawnArgs.SetBool( "riderSaber", true );
				}
				return;
			}
			if ( look ) {
				pose = jkx::SpeederLookJK3SP( true, input.rightmove, true );
			}
		} else if ( selected == 3 && slot == player.GetCurrentWeapon( ) && player.weapon ) {
			player.weapon->ShowWorldModel( );
			const bool boostRight = animal && speed > 0.0f && gameLocal.time < turboTime;
			RiderBlasterPose( player, viewAxis, animal, pose, boostRight ? 1 : input.rightmove, attack,
							  spawnArgs.GetBool( "trace_vehicle" ) );
			return;
		} else if ( jkx::WeaponFromRetail( selected, true ) == jkx::weapon_t::WP_THERMAL &&
					slot == player.GetCurrentWeapon( ) && player.weapon &&
					player.weapon->IsType( jkxWeaponThermal::Type ) ) {
			const bool enabled = !spawnArgs.GetBool( "riderSwitching" ) && IsShootingEnabled( ) &&
								 player.WeaponIsEnabled( ) && !gameLocal.inCinematic;
			player.weapon->ShowWorldModel( );
			static_cast<jkxWeaponThermal *>( player.weapon )
				->RiderTriggerJK3SP( viewAxis, enabled, attack, ( input.buttons & BUTTON_ZOOM ) != 0 );
		} else if ( !selected && player.weapon && player.weapon->GetWorldModel( ) &&
					!player.weapon->GetWorldModel( )->IsHidden( ) ) {
			player.weapon->Hide( );
		}
	}
	idAnimator *rider = driver->GetAnimator( );
	if ( !animal && !idStr::Icmp( pose, "BOTH_VS_LAND" ) ) {
		const int land = rider->GetAnim( pose );
		if ( land ) {
			rider->ClearAllAnims( gameLocal.time, 0 );
			rider->PlayAnim( ANIMCHANNEL_ALL, land, gameLocal.time, 100 );
			const int end = rider->CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( );
			spawnArgs.SetInt( "riderLanding", end );
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "rider %d %s pose=BOTH_VS_LAND clip=%d end=%d\n", gameLocal.time, GetName( ), land,
								  end );
			}
		}
	}
	if ( !animal && !look && !spawnArgs.GetBool( "vehFlying" ) && gameLocal.time >= turboTime &&
		 gameLocal.time < spawnArgs.GetInt( "riderLanding" ) ) {
		return;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "pilotPoseUntil" ) && driver->IsType( jkxNPC::Type ) ) {
		return;
	}
	const int side = driver->spawnArgs.GetInt( "pilotSide" );
	if ( side && !animal && driver->IsType( jkxNPC::Type ) ) {
		const int until = driver->spawnArgs.GetInt( "pilotShotUntil" );
		if ( gameLocal.time < until ) {
			const char *attack = side < 0 ? "BOTH_VS_ATL_G" : "BOTH_VS_ATR_G";
			const int	anim   = rider->GetAnim( attack );
			if ( anim ) {
				if ( spawnArgs.GetInt( "pilotShotPose" ) != until ) {
					spawnArgs.SetInt( "pilotShotPose", until );
					rider->ClearAllAnims( gameLocal.time, 0 );
					rider->PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
					spawnArgs.SetInt( "pilotPoseUntil", rider->CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( ) );
					if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
						gameLocal.Printf( "pilotPose %d %s %s clip=%d\n", gameLocal.time, GetName( ), attack, anim );
					}
				}
				return;
			}
		}
		if ( !idStr::Icmp( pose, "BOTH_VS_IDLE" ) ) {
			pose = "BOTH_VS_IDLE_G";
		}
	}
	if ( !gameLocal.isMultiplayer && animal ) {
		pose = jkx::AnimalRiderGaitJK3( speed, spawnArgs.GetFloat( "veh_speedMax" ),
										!( seat->mInputCmd.buttons & BUTTON_RUN ), gameLocal.time < turboTime );
	}
	const int	clip  = rider->GetAnim( pose );
	if ( clip && rider->CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ) {
		const int blend =
			gameLocal.isMultiplayer
				? RiderBlendJK3MP( *rider, pose )
				: jkx::RiderPoseBlendJK3SP( look != NULL, gameLocal.time < turboTime && ( !animal || speed > 0 ),
											!animal && spawnArgs.GetBool( "vehFlying" ) );
		rider->ClearAllAnims( gameLocal.time, blend );
		rider->CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, blend );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "rider %d %s pose=%s clip=%d\n", gameLocal.time, GetName( ), pose,
							  rider->CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) );
		}
	}
}

#include "../jk3sp/vehicle/Animal.inl"
#include "../jk3sp/vehicle/Transfer.inl"

void jkxMount::RunPostPhysics( ) {
	rvVehicleAnimated::RunPostPhysics( );
	if ( spawnArgs.GetBool( "trace_vehicle" ) && GetNumPositions( ) &&
		 gameLocal.time / 250 != ( gameLocal.time - gameLocal.GetMSec( ) ) / 250 ) {
		const rvVehiclePosition *seat = GetPosition( 0 );
		if ( seat->fl.driverVisible && seat->GetDriver( ) && gameLocal.time >= spawnArgs.GetInt( "boardingUntil" ) ) {
			// Compare both transforms after the bind team has moved.
			const renderEntity_t &body	= *seat->GetDriver( )->GetRenderEntity( );
			const idVec3		  local = ( body.origin - renderEntity.origin ) * renderEntity.axis.Transpose( );
			gameLocal.Printf( "riderPose %d %s yaw=%.1f delta=%.1f seatError=%.2f\n", gameLocal.time, GetName( ),
							  renderEntity.axis[ 0 ].ToYaw( ),
							  idMath::AngleDelta( body.axis[ 0 ].ToYaw( ), renderEntity.axis[ 0 ].ToYaw( ) ),
							  ( local - seat->mDriverOffset ).Length( ) );
		}
	}
	if ( gameLocal.isMultiplayer ) {
		FinishHoverJK3MP( );
	} else {
		FinishWaterJK3SP( );
	}
}

void jkxMount::RunPrePhysics( ) {
	rvVehicleAnimated::RunPrePhysics( );
	// Fighters test their oriented hull in FlyFighter. Other vehicles still
	// receive direct brush contacts, but never the boundary's fighter scan.
	if ( gameLocal.isServer && gameLocal.isMultiplayer && health > 0 && !Fighter( ) ) {
		TouchFlightVolumesJK3MP( );
		if ( health <= 0 ) {
			return;
		}
	}
	if ( !gameLocal.isClient && health > 0 && !spawnArgs.GetBool( "legacy_walker" ) &&
		 !spawnArgs.GetBool( "inactive" ) ) {
		RechargeShields( );
		RechargeWeapons( );
	}
	approachVelocity		= physicsObj.GetLinearVelocity( );
	rvVehiclePosition *seat = GetPosition( 0 );
	if ( health <= 0 && Fighter( ) && EventIsPosted( &EV_MountDeathUpdate ) ) {
		seat->mInputCmd.upmove = 0;
		FlyFighter( *seat );
		if ( seat->IsOccupied( ) ) {
			AttachRiders( );
		}
		return;
	}
	if ( spawnArgs.GetBool( "autonomous" ) && health > 0 && !vfl.scripted && !IsFrozen( ) && IsMovementEnabled( ) ) {
		ATSTAttack( );
		return;
	}
	// SP PM_AirMove retains a fixed wish velocity throughout a throw. Q4 owns collision and lift.
	const bool abandoned = spawnArgs.FindKey( "outOfControlVelocity" ) != NULL;
	const bool transfer =
		spawnArgs.FindKey( "boardingVelocity" ) && gameLocal.time < spawnArgs.GetInt( "boardingUntil" );
	if ( ( abandoned || transfer ) && !IsFrozen( ) && IsMovementEnabled( ) && !vfl.scripted ) {
		float	   lift	  = 0;
		int		   waterLevel = -1;
		const bool flying	  = !HoverSupport( spawnArgs.GetFloat( "veh_hoverHeight" ), lift, NULL, NULL, &waterLevel );
		MoveSpeeder( flying, lift, spawnArgs.GetVector( abandoned ? "outOfControlVelocity" : "boardingVelocity" ),
					 waterLevel, viewAxis );
		const bool spinning = abandoned && spawnArgs.GetBool( "vehSpinning" );
		if ( spinning ) {
			// PMove applies a fixed roll step while steering is disabled.
			viewAngles.roll = idMath::AngleNormalize180( viewAngles.roll - 25.0f );
			viewAxis		= viewAngles.ToMat3( );
		}
		if ( transfer || ( spinning && seat->IsOccupied( ) ) ) {
			seat->mInputCmd.upmove		= 0;
			seat->mInputCmd.forwardmove = 0;
			seat->mInputCmd.rightmove	= 0;
			seat->mInputCmd.buttons		= 0;
			seat->mInputAngles			= viewAngles;
			AttachRiders( );
		}
		return;
	}
	if ( !seat->IsOccupied( ) && health > 0 && !vfl.scripted && !IsFrozen( ) && IsMovementEnabled( ) &&
		 !spawnArgs.GetBool( "inactive" ) ) {
		if ( Fighter( ) ) {
			FlyFighter( *seat );
			return;
		}
		if ( gameLocal.isMultiplayer && ArenaGroundMount( ) ) {
			ProcessGroundJK3MP( *seat );
			return;
		}
		if ( !gameLocal.isMultiplayer && !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
			AnimalDefault( );
			return;
		}
	}
	if ( !seat->IsOccupied( ) || !seat->fl.inputValid || IsFrozen( ) || !IsMovementEnabled( ) || vfl.scripted ) {
		// The driver tag follows the posed mount even when ICARUS owns
		// movement. Leave the rider's animation under script control.
		if ( seat->IsOccupied( ) ) {
			UpdateDriverOffset( *seat );
		}
		if ( Fighter( ) ) {
			seat->mInputCmd.upmove = 0;
		}
		if ( !vfl.scripted ) {
			speed = 0.0f;
			physicsObj.SetDelta( vec3_origin );
			physicsObj.UseFlyMove( false );
		}
		return;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		seat->mInputCmd.upmove		= 0;
		seat->mInputCmd.forwardmove = 0;
		seat->mInputCmd.rightmove	= 0;
		seat->mInputCmd.buttons		= 0;
		seat->mInputAngles			= viewAngles;
		physicsObj.SetDelta( vec3_origin );
		if ( Fighter( ) ) {
			FlyFighter( *seat );
		}
		AttachRiders( );
		return;
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && health > 0 && !IsLocked( ) &&
		 !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) && UpdateAnimalRiderJK3SP( *seat ) ) {
		if ( seat->IsOccupied( ) ) {
			UpdateDriverOffset( *seat );
		}
		return;
	}
	// Academy walkers release on Use. Only visible riders can jump off here.
	if ( !gameLocal.isMultiplayer && !Fighter( ) && seat->fl.driverVisible && seat->mInputCmd.upmove > 0 &&
		 !IsLocked( ) && health > 0 ) {
		seat->mInputCmd.upmove = 0;
		idActor *driver		   = seat->GetDriver( );
		if ( driver && seat->mInputCmd.rightmove && driver->IsType( idPlayer::Type ) &&
			 JumpToEnemyVeh( *driver, seat->mInputCmd.rightmove ) ) {
			return;
		}
		if ( driver && ( !seat->mInputCmd.rightmove || speed < 10.0f ) ) {
			idVec3 launch = physicsObj.GetLinearVelocity( ) * 0.5f;
			launch.z += 225.0f;
			driver->ProcessEvent( &AI_PostExitVehicle, false );
			if ( !driver->IsInVehicle( ) ) {
				OnExit( );
				driver->GetPhysics( )->SetLinearVelocity( launch );
				if ( driver->IsType( idPlayer::Type ) ) {
					idAnimator &rider = *driver->GetAnimator( );
					const int	jump  = rider.GetAnim( "BOTH_JUMP1" );
					if ( jump ) {
						const int hold =
							jkx::CampaignAnimHold( rider.AnimLength( jump ), jkx::GetTimeScaleMod( *driver ) );
						driver->spawnArgs.Set( "jump_pose", "BOTH_JUMP1" );
						driver->spawnArgs.SetBool( "jump_legs_only", false );
						driver->spawnArgs.SetInt( "jump_pose_end", gameLocal.time + hold );
					}
					driver->spawnArgs.SetFloat( "jump_start_height", driver->GetPhysics( )->GetOrigin( ) *
																		 -driver->GetPhysics( )->GetGravityNormal( ) );
					driver->spawnArgs.SetBool( "jump_extend", true );
					const int			  index = driver->GetSoundEmitter( );
					const idSoundEmitter *voice =
						index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
					if ( !voice || !voice->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
						jkx::PlayForceCue( *driver, "snd_jump" );
					}
				}
				if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "jumpOff %d %s velocity=%s\n", gameLocal.time, GetName( ), launch.ToString( 1 ) );
				}
				return;
			}
		}
	}
	// Seat input bypasses EvaluateControls. Consume each edge once before
	// RunPostPhysics advances the sequence, including across saved games.
	const bool		 legacy = spawnArgs.GetBool( "legacy_walker" );
	const usercmd_t &input	= seat->mInputCmd;
	if ( ( legacy || spawnArgs.FindKey( "riderWeapon" ) ) && input.upmove <= 0 &&
		 ( ( input.flags ^ seat->mOldInputFlags ) & UCF_IMPULSE_SEQUENCE ) ) {
		idActor *driver = seat->GetDriver( );
		if ( driver && driver->IsType( idPlayer::Type ) ) {
			idPlayer *player = static_cast<idPlayer *>( driver );
			if ( input.impulse == IMPULSE_14 ) {
				player->NextWeapon( );
			} else if ( input.impulse == IMPULSE_15 ) {
				player->PrevWeapon( );
			} else if ( input.impulse >= IMPULSE_0 && input.impulse <= IMPULSE_12 ) {
				player->PerformImpulse( input.impulse );
			}
		} else if ( legacy && ( input.impulse == IMPULSE_14 || input.impulse == IMPULSE_15 ) ) {
			spawnArgs.SetBool( "sideGuns", !spawnArgs.GetBool( "sideGuns" ) );
		}
	}
	if ( legacy ) {
		DriveATST( input, seat->mInputAngles );
		UpdateDriverATST( *seat->GetDriver( ), seat->mInputCmd.buttons, seat->mInputAngles.ToForward( ) );
	} else {
		ProcessMoveCommandsJK3( *seat );
		if ( Fighter( ) ) {
			// Lift is consumed. Do not let the native seat queue a jump eject.
			seat->mInputCmd.upmove = 0;
		}
		AttachRiders( );
		UpdateWeapons( *seat );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) &&
		 gameLocal.time / 250 != ( gameLocal.time - gameLocal.GetMSec( ) ) / 250 ) {
		gameLocal.Printf( "drive %d %s speed=%.1f origin=%s turbo=%d anim=%d\n", gameLocal.time, GetName( ), speed,
						  physicsObj.GetOrigin( ).ToString( 1 ), turboTime,
						  animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) );
	}
}

// Follow the vehicle hull's ground corridor. Riders may use a much smaller
// navigation hull on foot. Only the horizontal heading feeds native physics.
bool jkxMount::RouteToGoal( const idVec3 &destination, idVec3 &waypoint ) {
	idAAS *aas = gameLocal.GetAAS( spawnArgs.GetString( "use_aas" ) );
	if ( !aas || !aas->IsValid( ) ) {
		return false;
	}
	idVec3		   origin = physicsObj.GetOrigin( );
	idVec3		   goal	  = destination;
	const idBounds search = idBounds( vec3_origin ).Expand( physicsObj.GetBounds( )[ 1 ].x );
	const int	   area	  = aas->PointReachableAreaNum( origin, search, AREA_REACHABLE_WALK );
	const int	   end	  = aas->PointReachableAreaNum( goal, search, AREA_REACHABLE_WALK );
	if ( !area || !end ) {
		return false;
	}
	aas->PushPointIntoAreaNum( area, origin );
	aas->PushPointIntoAreaNum( end, goal );
	aasPath_t path;
	if ( !aas->WalkPathToGoal( path, area, origin, end, goal, TFL_WALK | TFL_AIR ) || path.type != PATHTYPE_WALK ) {
		return false;
	}
	waypoint = path.moveGoal;
	if ( spawnArgs.GetBool( "trace_vehicle" ) && gameLocal.time >= spawnArgs.GetInt( "nextRouteTrace" ) ) {
		gameLocal.Printf( "vehicleRoute %d %s area=%d end=%d origin=%s via=%s\n", gameLocal.time, GetName( ), area, end,
						  physicsObj.GetOrigin( ).ToString( 1 ), waypoint.ToString( 1 ) );
		spawnArgs.SetInt( "nextRouteTrace", gameLocal.time + 200 );
	}
	return true;
}

void jkxMount::DriveATST( const usercmd_t &cmd, const idAngles &angles ) {
	const float oldYaw		   = viewAngles.yaw;
	viewAngles.yaw			   = angles.yaw;
	viewAxis				   = viewAngles.ToMat3( );
	const bool		   running = ( cmd.buttons & BUTTON_RUN ) != 0;
	const bool		   moving  = cmd.forwardmove != 0;
	const int		   start   = animator.GetAnim( "BOTH_RUN1START" );
	const idAnimBlend *legs	   = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const int		   current = legs->AnimNum( );
	const int		   run	   = animator.GetAnim( "BOTH_RUN1" );
	int				   clip	   = animator.GetAnim( "idle" );
	speed = moving ? spawnArgs.GetFloat( running ? "runSpeed" : "walkSpeed", "250" ) * cmd.forwardmove / 127.0f : 0.0f;
	if ( moving && running && cmd.forwardmove > 0 ) {
		if ( current != run && current != start ) {
			animator.PlayAnim( ANIMCHANNEL_ALL, start, gameLocal.time, 0 );
		}
		if ( current != run && legs->GetEndTime( ) > gameLocal.time ) {
			if ( legs->GetEndTime( ) - gameLocal.time > 100 ) {
				speed = 0.0f;
			}
			clip = start;
		} else {
			clip = run;
		}
	} else if ( moving ) {
		clip = animator.GetAnim( cmd.forwardmove < 0 ? "BOTH_WALKBACK1" : "BOTH_WALK1" );
	}
	jkx::WalkerLegsYawSP( animator, spawnArgs, oldYaw, viewAngles.yaw, approachVelocity, cmd.forwardmove < 0, clip );
	if ( clip && clip != start && clip != current ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 80 );
	}
	physicsObj.SetDelta( viewAxis[ 0 ] * speed * MS2SEC( gameLocal.GetMSec( ) ) );
}

// Impact pulses are world effects at the source vehicle origin, not
// attachments to a moving hull. The arena uses one server broadcast.
static void VehicleImpactEffectJK3( jkxMount &ride, const idVec3 &direction ) {
	if ( !*ride.spawnArgs.GetString( "fx_impact" ) || direction == vec3_zero ) {
		return;
	}
	gameLocal.PlayEffect( ride.spawnArgs, "fx_impact", ride.VehicleOrigin( ), direction.ToMat3( ), false, vec3_origin,
						  gameLocal.isMultiplayer );
}

#include "../jk3sp/vehicle/Speeder.inl"
#include "../jk3mp/vehicle/Impact.inl"

bool jkxMount::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "ignore_pain" ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer && ConfiguredWalker( ) ) {
		if ( !jkx::WalkerPainJK3MP( walkerSaberHit, damage ) ) {
			return false;
		}
		// NPC_ATST_Pain plays G_ATSTCheckPain before generic pain debounce.
		// Unlike campaign AT-STs, the arena walker does not lose its side guns.
		if ( gameLocal.isServer ) {
			const char *key = gameLocal.random.RandomInt( 2 ) ? "snd_damaged1" : "snd_damaged2";
			if ( *spawnArgs.GetString( key ) ) {
				StartSound( key, SND_CHANNEL_ITEM, 0, true, NULL );
			}
		}
	}
	return rvVehicleAnimated::Pain( inflictor, attacker, damage, dir, location );
}

bool jkxMount::Collide( const trace_t &collision, const idVec3 &velocity ) {
	if ( spawnArgs.GetBool( "legacy_walker" ) ) {
		return rvVehicleAnimated::Collide( collision, velocity );
	}
	if ( physicsObj.IsGroundProbe( ) ) {
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.SetInt( "vehLastGroundTime", gameLocal.time );
		}
		return false;
	}
	return gameLocal.isMultiplayer ? CollideJK3MP( collision, velocity ) : CollideJK3SP( collision, velocity );
}

bool jkxMount::HoverSupport( float hoverHeight, float &lift, idVec3 *normal, int *waterContact, int *waterLevel ) {
	const float	 timeModifier = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	const idVec3 start		  = physicsObj.GetOrigin( );
	trace_t		 ground;
	const bool		arena	 = gameLocal.isMultiplayer;
	const idBounds &bounds	 = physicsObj.GetBounds( );
	const float		buoyancy = spawnArgs.GetFloat( "veh_bouyancy" );
	const idVec3	bottom	 = start + idVec3( 0, 0, bounds[ 0 ].z );
	// PM_SetWaterLevel probes MINS_Z + 1, the midpoint and viewheight.
	// Swoops keep Raven's -24 origin offset even with a 32-unit hull.
	// The second PM_HoverTrace still uses the first probe's result.
	int water = 0;
	if ( arena ) {
		if ( waterLevel && *waterLevel >= 0 ) {
			water = *waterLevel;
		} else {
			water = jkx::FighterWaterLevelJK3( true, 0, [ & ]( int offset ) {
				const idVec3 point = bottom + idVec3( 0, 0, 24 + offset );
				return ( gameLocal.Contents( this, point, NULL, mat3_identity, MASK_WATER, this ) & MASK_WATER ) != 0;
			} );
			if ( waterLevel ) {
				*waterLevel = water;
			}
		}
	} else {
		water =
			gameLocal.Contents( this, bottom + idVec3( 0, 0, 1 ), NULL, mat3_identity, MASK_WATER, this ) & MASK_WATER;
		if ( waterLevel ) {
			// NPC_ParseParms centers only fighters. A speeder's Raven origin
			// sits 24 above its foot plane, and standheight is relative to it.
			const float standHeight = bounds[ 1 ].z - bounds[ 0 ].z - 24;
			*waterLevel				= jkx::FighterWaterLevelJK3( false, standHeight, [ & ]( int offset ) {
				if ( offset == -23 ) {
					return water != 0;
				}
				const idVec3 point = bottom + idVec3( 0, 0, 24 + offset );
				return ( gameLocal.Contents( this, point, NULL, mat3_identity, MASK_WATER, this ) & MASK_WATER ) != 0;
			} );
		}
	}
	if ( waterContact ) {
		*waterContact = water ? 2 : 0;
	}
	if ( water ) {
		const float	 height	   = bounds[ 1 ].z - bounds[ 0 ].z;
		const idVec3 top	   = bottom + idVec3( 0, 0, height );
		const bool	 submerged =
			!arena && ( gameLocal.Contents( this, top, NULL, mat3_identity, water, this ) & water ) != 0;
		// MP uses the discrete immersion level and stays in air movement.
		// Campaign PM_HoverTrace instead uses depth and supports a partly dry hull.
		float depth = submerged ? height + 4 : height;
		if ( arena ) {
			depth = water;
		} else if ( !submerged ) {
			depth = gameLocal.LiquidBoundaryBetween( bottom + idVec3( 0, 0, 1 ), top, water, this ).z - bottom.z;
		}
		if ( !arena ) {
			waterDepthSP = depth;
		}
		lift = jkx::WaterLiftJK3( buoyancy, height, hoverHeight, depth ) * timeModifier;
		if ( normal ) {
			*normal = idVec3( 0, 0, 1 );
		}
		const bool airborne = arena || submerged;
		spawnArgs.SetBool( "vehFlying", airborne );
		return !airborne;
	}
	const float distance = arena ? hoverHeight : hoverHeight * 3.0f;
	const int	mask	 = buoyancy >= 2.0f ? MASK_SOLID | CONTENTS_WATER : MASK_SOLID;
	gameLocal.TraceBounds( this, ground, start, start - idVec3( 0, 0, distance ), physicsObj.GetBounds( ), mask, this );
	bool flying =
		ground.fraction >= ( arena ? 1.0f : 0.3f ) || ground.c.normal.z < spawnArgs.GetFloat( "veh_maxSlope" );
	if ( waterContact ) {
		*waterContact = ground.fraction < 1.0f && ( ground.c.contents & MASK_WATER ) ? 1 : 0;
	}
	if ( arena && ground.fraction < 1.0f ) {
		// PM_HoverTrace tests each lateral component separately.

		const float slope = Max( idMath::Fabs( ground.c.normal.x ), idMath::Fabs( ground.c.normal.y ) );
		if ( slope > 0.5f ) {
			idVec3 velocity = physicsObj.GetLinearVelocity( );
			velocity.z		= -300.0f * slope;
			physicsObj.SetLinearVelocity( velocity );
			flying = true;
		}
	}
	if ( spawnArgs.GetBool( "vehFlying" ) != flying ) {
		spawnArgs.SetBool( "vehFlying", flying );
	}
	if ( !flying ) {
		if ( normal ) {
			*normal = ground.c.normal;
		}
		lift = jkx::HoverLiftJK3( arena, ground.fraction ) * spawnArgs.GetFloat( "veh_hoverStrength" ) * timeModifier;
	}
	return !flying;
}

// Log the accepted command after the family-specific limits, before
// collision. Replayed commands may have several samples at the same tick.
static void TraceGroundCommandJK3MP( const jkxMount &ride, const rvVehiclePosition &seat, float speed, float yaw ) {
	if ( !seat.IsOccupied( ) || !ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
		return;
	}
	gameLocal.Printf( "JKX_GROUND actor=%d pilot=%d time=%d until=%d forward=%d fire=%d speed=%.4f yaw=%.4f\n",
					  ride.entityNumber, seat.GetDriver( )->entityNumber, gameLocal.time,
					  ride.spawnArgs.GetInt( "electrifyTime" ), int( seat.mInputCmd.forwardmove ),
					  int( ( seat.mInputCmd.buttons & BUTTON_ATTACK ) != 0 ), speed, yaw );
}

#include "../jk3mp/vehicle/Walker.inl"
#include "../jk3mp/vehicle/Ground.inl"

bool jkxMount::LandedWaterJumpJK3( const idVec3 &velocity ) const {
	trace_t		  trace;
	const idVec3 &start = physicsObj.GetOrigin( );
	gameLocal.TraceBounds( this, trace, start, start - idVec3( 0, 0, 0.25f ), physicsObj.GetBounds( ),
						   physicsObj.GetClipMask( ), this );
	// SP PM_GroundTrace excludes vehicles from the upwards kickoff check.
	if ( !gameLocal.isMultiplayer ) {
		return physicsObj.GetGravity( ).z < 0 && trace.fraction < 1 &&
			   trace.c.normal.z >= spawnArgs.GetFloat( "veh_maxSlope" );
	}
	return trace.fraction < 1 && jkx::WaterJumpLandJK3MP( velocity.z, velocity * trace.c.normal, trace.c.normal.z,
														  spawnArgs.GetFloat( "veh_maxSlope" ) );
}

void jkxMount::StepWaterJumpJK3( idVec3 velocity ) {
	// PM_SlideMove uses midpoint velocity for displacement and restores
	// its gravity-adjusted input under pm_time. PM_WaterJumpMove then
	// subtracts gravity once more, before the next support trace.
	const float fall  = physicsObj.GetGravity( ).z * MS2SEC( gameLocal.GetMSec( ) );
	waterJumpVelocity = velocity;
	waterJumpVelocity.z += 2 * fall;
	velocity.z += 0.5f * fall;
	approachVelocity = velocity;
	physicsObj.UseFlyMove( true );
	physicsObj.SetLinearVelocity( velocity );
}

void jkxMount::MoveSpeeder( bool flying, float lift, const idVec3 &wishVelocity, int waterLevel,
							const idMat3 &commandAxis ) {
	const float seconds = MS2SEC( gameLocal.GetMSec( ) );
	const bool	arena	 = gameLocal.isMultiplayer;
	const bool		 swimming = waterLevel > 1;
	const usercmd_t *command  = NULL;
	if ( swimming ) {
		const rvVehiclePosition &seat = *GetPosition( 0 );
		if ( seat.IsOccupied( ) && ( arena || ( !spawnArgs.FindKey( "outOfControlVelocity" ) &&
												gameLocal.time >= spawnArgs.GetInt( "boardingUntil" ) ) ) ) {
			command = &seat.mInputCmd;
		}
	}
	if ( !arena ) {
		wetStepSP	 = waterLevel > 0;
		waterStartSP = physicsObj.GetOrigin( );
		if ( ( swimming || spawnArgs.FindKey( "vehWaterJumpUntil" ) ) &&
			 WaterJumpJK3SP( waterLevel, lift, command, commandAxis[ 0 ] ) ) {
			return;
		}
	}
	physicsObj.UseFlyMove( !flying || swimming );
	// Q4 integrates the resulting velocity and resolves gravity and impacts.
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	if ( !flying && !swimming ) {
		// Q4 hoverpad damping projected onto this vertical support trace.
		velocity.z *= Max( 0.0f, 1.0f - spawnArgs.GetFloat( "dampen", "10" ) * seconds );
	}
	velocity.z += lift;
	const float magnitude = velocity.Length( );
	if ( magnitude < 1 ) {
		// Allow sinking even when lateral drift stops.
		velocity.x = velocity.y = 0;
	} else {
		velocity *= jkx::SpeederFrictionJK3( arena, flying, magnitude, spawnArgs.GetFloat( "veh_friction" ), seconds,
											 waterLevel, gameLocal.time < spawnArgs.GetInt( "vehKnockbackUntil" ) );
	}
	const bool braking = !arena && !swimming && spawnArgs.GetBool( "slideBraking" );
	if ( braking ) {
		velocity *= 0.8f;
	}
	if ( !arena && !swimming ) {
		velocity.z = Min( velocity.z, 1000.0f );
	}
	if ( swimming ) {
		// SP includes upmove in PM_CmdScale. MP adds it after scaling the horizontal axes.
		const float		forward	 = command ? command->forwardmove : 0;
		const float		right	 = command ? command->rightmove : 0;
		const float		up		 = command ? command->upmove : 0;
		const float		vertical = arena ? 0.0f : up;
		const float		peak   = Max( idMath::Fabs( vertical ), Max( idMath::Fabs( forward ), idMath::Fabs( right ) ) );
		const idBounds &bounds = physicsObj.GetBounds( );
		const float		clearance = bounds[ 1 ].z - bounds[ 0 ].z - waterDepthSP;
		idVec3			direction( 0, 0, -60 );
		if ( peak && speed ) {
			const float scale =
				speed * peak / ( 127.0f * idMath::Sqrt( forward * forward + right * right + vertical * vertical ) );
			direction = ( commandAxis[ 0 ] * forward - commandAxis[ 1 ] * right ) * scale;
			direction.z += up * scale;
			if ( !arena ) {
				direction.z = jkx::SwimVerticalJK3SP( clearance, direction.z );
			}
		}
		const float wish = jkx::SpeederSwimLimitJK3( direction.Normalize( ), speed );
		velocity += direction * ( arena ? jkx::HoverAccelerationJK3( true, velocity * direction, wish, 4.0f, seconds )
										: jkx::SwimAccelerationJK3SP( velocity * direction, wish, seconds ) );
		if ( !arena && clearance > 0 ) {
			trace_t ground;
			gameLocal.TraceBounds( this, ground, waterStartSP, waterStartSP - idVec3( 0, 0, 0.25f ), bounds,
								   physicsObj.GetClipMask( ), this );
			if ( ground.fraction < 1 && velocity * ground.c.normal < 0 ) {
				const float length = velocity.Length( );
				velocity.ProjectOntoPlane( ground.c.normal, 1.001f );
				velocity.Normalize( );
				velocity *= length;
			}
		}
	} else if ( arena || ( !flying && !braking ) ) {
		idVec3		direction = wishVelocity;
		const float wish	  = direction.Normalize( );
		const float traction  = spawnArgs.GetFloat( arena ? "veh_traction" : "veh_acceleration" );
		velocity += direction * jkx::HoverAccelerationJK3( arena, velocity * direction, wish,
														   flying ? traction : traction * 0.5f, seconds );
	}
	// PM_VehicleImpact samples the velocity entering the slide, after
	// this command's hover lift, friction and acceleration.
	if ( arena ) {
		approachVelocity = velocity;
	}
	physicsObj.SetLinearVelocity( velocity );
}

#include "../jk3sp/vehicle/Fighter.inl"
#include "../jk3mp/vehicle/Fighter.inl"
#include "../jk3/vehicle/FighterPose.inl"
#include "../jk3mp/vehicle/Hyperspace.inl"
#include "../jk3/vehicle/Flight.inl"

void jkxMount::ProcessMoveCommandsJK3( const rvVehiclePosition &seat ) {
	if ( Fighter( ) ) {
		FlyFighter( seat );
		return;
	}
	if ( ConfiguredWalker( ) ) {
		if ( gameLocal.isMultiplayer ) {
			ProcessWalkerJK3MP( seat );
		} else {
			const usercmd_t &input	  = seat.mInputCmd;
			const float		 seconds  = MS2SEC( gameLocal.GetMSec( ) );
			const float		 modifier = seconds * 60.0f;
			const float		 maximum  = spawnArgs.GetFloat( "veh_speedMax" );
			const bool		 walking  = !( input.buttons & BUTTON_RUN );
			if ( seat.GetDriver( )->IsType( idPlayer::Type ) ) {
				viewAngles.yaw	 = seat.mInputAngles.yaw;
				viewAngles.pitch = seat.mInputAngles.pitch;
			} else {
				viewAngles.yaw +=
					jkx::WalkerTurnJK3SP( speed, spawnArgs.GetBool( "veh_turnWhenStopped" ),
										  spawnArgs.GetFloat( "veh_turningSpeed" ), modifier, input.rightmove );
			}
			viewAxis = viewAngles.ToMat3( );
			speed	 = jkx::WalkerSpeedJK3SP(
				speed, input.forwardmove, spawnArgs.GetFloat( "veh_acceleration" ) * modifier,
				spawnArgs.GetFloat( "veh_decelIdle" ) * modifier, spawnArgs.GetFloat( "veh_speedIdle" ),
				spawnArgs.GetFloat( "veh_speedMin" ), maximum, walking );
			// SP aims the model in pitch, but PM_VehicleMove builds a flat wish direction.
			physicsObj.UseFlyMove( false );
			physicsObj.SetDelta( idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * speed * seconds );
			jkx::WalkerGaitJK3( animator, speed, maximum, walking, true );
		}
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		if ( ArenaGroundMount( ) ) {
			ProcessGroundJK3MP( seat );
		}
		return;
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		ProcessAnimalJK3SP( seat );
		return;
	}
	const usercmd_t &cmd		  = seat.mInputCmd;
	const float		 seconds	  = MS2SEC( gameLocal.GetMSec( ) );
	const float		 timeModifier = seconds * 60.0f;
	const float		 turboSpeed	  = spawnArgs.GetFloat( "veh_turboSpeed" );
	const int		 duration	  = spawnArgs.GetInt( "veh_turboDuration" );
	const float		 hoverHeight  = spawnArgs.GetFloat( "veh_hoverHeight" );
	const bool		 speeder	  = hoverHeight > 0.0f;
	float			 lift		  = 0.0f;
	idVec3			 normal		  = vec3_origin;
	int				 waterLevel	  = -1;
	const bool		 flying		  = speeder && !HoverSupport( hoverHeight, lift, &normal, NULL, &waterLevel );
	const float prevSpeed = speed;
	if ( ( cmd.buttons & BUTTON_ZOOM ) &&
		 jkx::VehicleTurboReadyJK3( gameLocal.time, turboTime, spawnArgs.GetInt( "veh_turboRecharge" ), duration,
									turboSpeed ) ) {
		PlayMountSound( *this, "snd_soundTurbo", SND_CHANNEL_ITEM );
		if ( speeder && spawnArgs.FindKey( "fx_turboStart" ) ) {
			for ( int i = 1; i <= 4; ++i ) {
				idVec3 port;
				if ( !TagPoint( va( "exhaust%d", i ), port ) ) {
					break;
				}
				const idVec3 origin = renderEntity.origin + port * renderEntity.axis;
				PlayEffect( "fx_turboStart", origin, renderEntity.axis );
				if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "turboPort %d %s %d origin=%s\n", gameLocal.time, GetName( ), i,
									  origin.ToString( 1 ) );
				}
			}
			PlayMountSound( *this, "snd_turboStart", SND_CHANNEL_BODY );
		}
		turboTime = gameLocal.time + duration;
		speed	  = turboSpeed;
	}
	if ( speeder ) {
		ProcessSpeederCommands( seat, normal, flying, lift, timeModifier, prevSpeed, waterLevel );
	} else {
		// Swoop_cin has no hover pads. Leave collision and gravity with the ground controller.
		speed = jkx::VehicleSpeedJK3( speed, cmd.forwardmove, spawnArgs.GetFloat( "veh_acceleration" ) * timeModifier,
									  spawnArgs.GetFloat( "veh_decelIdle" ) * timeModifier,
									  spawnArgs.GetFloat( "veh_speedIdle" ), spawnArgs.GetFloat( "veh_speedMin" ),
									  gameLocal.time < turboTime ? turboSpeed : spawnArgs.GetFloat( "veh_speedMax" ) );
		viewAngles.yaw = seat.mInputAngles.yaw;
		viewAxis	   = viewAngles.ToMat3( );
		physicsObj.UseFlyMove( false );
		physicsObj.SetDelta( viewAxis[ 0 ] * speed * seconds );
	}
}

#include "../jk3mp/Disintegration.h"
#include "../jk3mp/vehicle/Shield.inl"

void jkxMount::SendDisintegrationJK3MP( const idVec3 &point ) {
	static_assert( EVENT_HULL_DISINTEGRATE < 256 );
	jkx::SendDisintegrationJK3MP( *this, EVENT_HULL_DISINTEGRATE, point );
}
#include "Damage.inl"

void jkxMount::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( selectingDeathDelay || vfl.dead || EventIsPosted( &EV_MountDeathUpdate ) ) {
		return;
	}
	fl.takedamage = false;
	health		  = 0;
	if ( spawnArgs.GetBool( "legacy_walker" ) || !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		Event_DeathUpdate( inflictor, attacker, damage, dir, location );
		return;
	}
	if ( !gameLocal.isMultiplayer && Fighter( ) ) {
		fl.takedamage = spawnArgs.GetInt( "vehFighterHealth" ) > 0;
	}
	// Campaign armor failure rolls once. Arena uses the profile unless
	// a catastrophic fighter impact has already forced immediate destruction.
	const int delay = gameLocal.isMultiplayer ? ( Fighter( ) && spawnArgs.GetInt( "vehLastImpactDmg" ) > 500 ? -1 : 0 )
											  : 4000 + gameLocal.random.RandomInt( 1501 );
	StartDeathDelay( delay, inflictor, attacker, damage, dir, location );
}

void jkxMount::Event_DeathUpdate( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir,
								  int location ) {
	if ( vfl.dead || spawnArgs.GetBool( "vehDestroyed" ) ) {
		return;
	}
	spawnArgs.SetBool( "vehDestroyed", true );
	// Sample the dying shell before a target can move it or eject its
	// pilot. CLASS_ATST uses the actor's current angles, never the camera.
	const bool				   walker = !gameLocal.isMultiplayer && spawnArgs.GetBool( "legacy_walker" );
	const jkx::walkerDeathSP_t walkerBlast =
		walker ? jkx::WalkerDeathSP( spawnArgs.GetBool( "autonomous" ), HasDrivers( ) ) : jkx::walkerDeathSP_t{ };
	const idVec3 walkerFoot = physicsObj.GetOrigin( );
	const idVec3 walkerLeft = viewAxis[ 1 ];
	if ( !gameLocal.isMultiplayer && *spawnArgs.GetString( "vehicle_death_function" ) ) {
		idEntityPtr<idEntity> owner( this );
		jkx::BreakableBehavior( *this, "vehicle_death_function" );
		if ( !owner.GetEntity( ) ) {
			return;
		}
	}
	const char *target = spawnArgs.GetString( "vehicle_death_target" );
	if ( *target && !gameLocal.isClient ) {
		idEntityPtr<idEntity> owner( this );
		ActivateNamedTargets( target, GetName( ), this );
		if ( !owner.GetEntity( ) ) {
			return;
		}
	}
	idEntity *credit =
		gameLocal.isMultiplayer ? static_cast<idEntity *>( gameLocal.world ) : gameLocal.GetLocalPlayer( );
	// player_die credits immediate vehicle kills before EjectAll. A forced
	// short crash timer does not change the profile's explosionDelay.
	const int  delay	 = spawnArgs.GetInt( "veh_explosionDelay" );
	const bool immediate = gameLocal.isServer && gameLocal.isMultiplayer &&
						   jkx::ImmediateCrewDeathJK3MP( delay, spawnArgs.GetBool( "veh_hideRider" ), false );
	if ( immediate || ( gameLocal.isServer && !delay && spawnArgs.FindKey( "vehicleDroid" ) ) ) {
		credit = ShipCrewKillerJK3MP( *this, attacker );
	}
	if ( gameLocal.isServer && spawnArgs.FindKey( "vehicleDroid" ) ) {
		const bool destroy = jkx::ImmediateCrewDeathJK3MP( delay, false, true );
		ReleaseDroidJK3MP( destroy || spawnArgs.GetBool( "veh_killRiderOnDeath" ), false, credit );
	}
	fl.takedamage = false;
	health		  = 0;
	StopSound( SND_CHANNEL_BODY3, false );
	if ( !spawnArgs.GetBool( "legacy_walker" ) ) {
		// Destruction must finish the exit before rvVehicle::Killed visits the seat.
		const bool campaign = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
		for ( int i = GetNumPositions( ) - 1; i >= 0; --i ) {
			idActor *driver = GetPosition( i )->GetDriver( );
			if ( !driver ) {
				continue;
			}
			if ( campaign && i == 0 ) {
				// DeathUpdate suppresses ragdoll on the current pilot only.
				driver->spawnArgs.SetInt( "noRagTime", -1 );
				spawnArgs.Delete( "boardingUntil" );
				spawnArgs.Delete( "boardingVelocity" );
			}
			OnExit( );
			driver->CancelEvents( &AI_PostExitVehicle );
			driver->ProcessEvent( &AI_PostExitVehicle, true );
			// Raven's EjectAll rider suicide is QAGAME-only. Campaign
			// occupants remain exposed to the ordinary blast below.
			// If forced exit failed, native destruction still owns that seat.
			if ( !GetPosition( i )->IsOccupied( ) &&
				 jkx::KillEjectedRiderJK3( gameLocal.isMultiplayer, immediate,
										   spawnArgs.GetBool( "veh_killRiderOnDeath" ) ) ) {
				driver->StopSound( SND_CHANNEL_VOICE, false );
				driver->Damage( credit, credit, vec3_origin, "damage_mount_suicide", 1.0f, INVALID_JOINT );
			}
			if ( campaign && i == 0 ) {
				if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "mountEject %d %s health=%d noRagTime=%d\n", gameLocal.time, GetName( ),
									  driver->health, driver->spawnArgs.GetInt( "noRagTime" ) );
				}
				EjectOldPilotJK3SP( );
			}
		}
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s destroyed occupied=%d\n", gameLocal.time, GetName( ), HasDrivers( ) );
	}
	if ( walker ) {
		const idVec3 center = walkerFoot + idVec3( 0, 0, walkerBlast.HeightFromFoot( ) );
		for ( int i = 0; i < walkerBlast.count; ++i ) {
			const idVec3 point = center + walkerLeft * walkerBlast.LeftOffset( i );
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "walkerDeath %d %s burst=%d/%d origin=%s\n", gameLocal.time, GetName( ), i + 1,
								  walkerBlast.count, point.ToString( 2 ) );
			}
			gameLocal.PlayEffect( spawnArgs, "fx_walker_death", point, idVec3( 0, 0, 1 ).ToMat3( ) );
		}
	} else if ( !gameLocal.isClient && spawnArgs.FindKey( "fx_vehicleExplosion" ) ) {
		// OpenJK corrects Raven's zero DeathUpdate forward vector to -Y
		// in SP. The arena sends Euler angles (-90, 0, 0) for up.
		const idVec3 forward = gameLocal.isMultiplayer ? idVec3( 0, 0, 1 ) : idVec3( 0, -1, 0 );
		gameLocal.PlayEffect( spawnArgs, "fx_vehicleExplosion", physicsObj.GetOrigin( ), forward.ToMat3( ), false,
							  vec3_origin, gameLocal.isMultiplayer );
	}
	// Eject and settle objectives immediately, retaining only the animal
	// model for the same disintegration interval as an infantry victim.
	const bool dissolve = sniperDamage && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
						  !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) &&
						  spawnArgs.GetBool( "remove_on_death", "1" );
	if ( dissolve ) {
		spawnArgs.SetBool( "remove_on_death", false );
	}
	rvVehicleAnimated::Killed( inflictor ? inflictor : this, attacker ? attacker : this, damage, dir, location );
	if ( dissolve ) {
		spawnArgs.SetBool( "remove_on_death", true );
		PostEventMS( &EV_Remove, 1500 );
	}
	const char *burst = spawnArgs.GetString( "def_vehicleExplosion" );
	if ( *burst && !spawnArgs.GetBool( "legacy_walker" ) &&
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		// DeathUpdate projects the hull toward the floor. Start four units below
		// the origin so the blast point stays just off the ground.
		const idVec3 origin = physicsObj.GetOrigin( );
		idBounds	 bounds = physicsObj.GetBounds( );
		const idVec3 bottom = origin + idVec3( 0, 0, bounds[ 0 ].z - 32 );
		bounds[ 0 ].z		= -4;
		trace_t ground;
		gameLocal.TraceBounds( this, ground, origin, bottom, bounds, CONTENTS_SOLID, this );
		gameLocal.ExplosionDamage( *this, credit, this, burst, ground.endpos );
	}
}

void jkxMount::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( speed );
	savefile->WriteInt( turboTime );
}

void jkxMount::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( speed );
	savefile->ReadInt( turboTime );
	// idPlayer::Restore starts a new impulse sequence. Keeping the old seat
	// edge would interpret the first neutral command as a weapon selection.
	if ( !gameLocal.isMultiplayer ) {
		for ( int i = 0; i < GetNumPositions( ); ++i ) {
			rvVehiclePosition *seat	  = GetPosition( i );
			const idActor	  *driver = seat->GetDriver( );
			if ( driver && driver->IsType( idPlayer::Type ) ) {
				seat->mOldInputFlags &= ~UCF_IMPULSE_SEQUENCE;
				seat->mOldInputCmd.flags &= ~UCF_IMPULSE_SEQUENCE;
				seat->mInputCmd.flags &= ~UCF_IMPULSE_SEQUENCE;
			}
		}
	}
}

#include "../jk3/vehicle/Ordnance.inl"

void jkxMount::UpdateWeapons( const rvVehiclePosition &seat ) {
	idActor	  *pilot = seat.GetDriver( );
	const bool arena = gameLocal.isMultiplayer;
	if ( gameLocal.isClient || !pilot || pilot->health <= 0 || !IsShootingEnabled( ) ||
		 spawnArgs.GetInt( "vehRemovedSurfaces" ) ||
		 ( arena && gameLocal.mpGame.GetGameState( ) && gameLocal.mpGame.GetGameState( )->WeaponsLocked( ) ) ||
		 ( !arena && ( spawnArgs.GetInt( "riderWeapon" ) || spawnArgs.GetBool( "riderSaber" ) ||
					   spawnArgs.GetBool( "riderSwitching" ) ) ) ||
		 ( arena && ( ( Fighter( ) && !jkx::FighterWingsOpenJK3( spawnArgs.GetInt( "fighterPose" ) ) ) ||
					  ( ConfiguredWalker( ) && spawnArgs.GetInt( "electrifyTime" ) > gameLocal.time ) ) ) ) {
		spawnArgs.Delete( "chargingBank" );
		spawnArgs.Delete( "rocketTarget" );
		return;
	}
	const int buttons = seat.mInputCmd.buttons;
	const int charged = spawnArgs.GetInt( "chargingBank" );
	const int slot	  = charged ? charged : ( buttons & BUTTON_ZOOM ) ? 2 : ( buttons & BUTTON_ATTACK ) ? 1 : 0;
	if ( arena ) {
		weaponTimeMP = jkx::VehicleWeaponTimeJK3MP( weaponTimeMP, gameLocal.GetMSec( ) );
		if ( weaponTimeMP > 0 ) {
			return;
		}
	}
	if ( !slot ) {
		weaponTimeMP = 0;
		return;
	}
	const idStr weapon = spawnArgs.GetString( va( "veh_weap%d", slot ) );
	if ( weapon.IsEmpty( ) ) {
		return;
	}
	const idDict *info = gameLocal.FindEntityDefDict( va( "jk3_vehicle_weapon_%s", weapon.c_str( ) ), false );
	if ( !info ) {
		return;
	}
	const int ammo =
		spawnArgs.GetInt( va( "rounds%d", slot ), spawnArgs.GetString( va( "veh_weap%dAmmoMax", slot ), "0" ) );
	if ( arena && info->GetFloat( "veh_homing" ) > 0 ) {
		if ( ( buttons & ( slot == 1 ? BUTTON_ATTACK : BUTTON_ZOOM ) ) && ammo >= info->GetInt( "veh_ammoPerShot" ) ) {
			spawnArgs.SetInt( "chargingBank", slot );
			TrackMissileJK3MP( *pilot );
			return;
		}
		spawnArgs.Delete( "chargingBank" );
	}
	if ( arena ) {
		const bool speeder	= !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" );
		const bool pilotGun = !pilot->IsType( jkxMultiplayerPlayer::Type ) ||
							  static_cast<jkxMultiplayerPlayer *>( pilot )->SpeederGunJK3MP( );
		if ( !jkx::CheapWeaponFireJK3MP( weaponTimeMP, slot, speeder, pilotGun ) ) {
			return;
		}
	}
	FireVehicleWeapon( seat, slot, weapon, ammo );
}

void jkxMount::FireVehicleWeapon( const rvVehiclePosition &seat, int slot, const char *weapon, int ammo ) {
	const idDict *info = gameLocal.FindEntityDefDict( va( "jk3_vehicle_weapon_%s", weapon ), false );
	if ( !info ) {
		return;
	}
	const int cost	= info->GetInt( "veh_ammoPerShot" );
	const int delay = spawnArgs.GetInt( va( "veh_weap%dDelay", slot ) );
	const int link	= spawnArgs.GetInt( va( "veh_weap%dLink", slot ) );
	int		  bank	= 0;
	int		  ready = 0;
	for ( int i = 0; i < 12; ++i ) {
		if ( idStr::Icmp( weapon, spawnArgs.GetString( va( "veh_weapMuzzle%d", i + 1 ) ) ) ) {
			continue;
		}
		bank |= 1 << i;
		if ( spawnArgs.FindKey( va( "muzzle%dBone0", i + 1 ) ) &&
			 gameLocal.time > spawnArgs.GetInt( va( "gunReady%d", i + 1 ) ) ) {
			ready |= 1 << i;
		}
	}
	const bool				   arena = gameLocal.isMultiplayer;
	const idStr				   next	 = va( "nextMuzzle%d", slot );
	if ( arena && jkx::VehicleAmmoWarningJK3MP(
					  bank, ready, spawnArgs.GetInt( next ),
					  link == 2 || ( link == 1 && spawnArgs.GetBool( va( "weaponLinked%d", slot ) ) ), ammo, cost ) ) {
		// CG_EntityEvent does not restart a warning on the same bank.
		if ( spawnArgs.GetInt( "ammoWarning" ) != slot || spawnArgs.GetInt( "ammoWarningUntil" ) < gameLocal.time ||
			 spawnArgs.GetInt( "ammoWarningPilot" ) != pilotSpawnId ||
			 spawnArgs.GetInt( "ammoWarningLife" ) != pilotLife ) {
			spawnArgs.SetInt( "ammoWarning", slot );
			spawnArgs.SetInt( "ammoWarningUntil", gameLocal.time + 500 );
			spawnArgs.SetInt( "ammoWarningPilot", pilotSpawnId );
			spawnArgs.SetInt( "ammoWarningLife", pilotLife );
		}
	}
	const jkx::vehicleVolley_t volley =
		arena ? jkx::VehicleVolleyJK3MP( bank, ready, spawnArgs.GetInt( next ), delay, link,
										 spawnArgs.GetBool( va( "weaponLinked%d", slot ) ), ammo, cost )
			  : jkx::VehicleVolleyJK3SP( ready, delay, link );
	if ( !volley.fire ) {
		return;
	}
	idActor *pilot = seat.GetDriver( );
	// Raven d71d53e8 scales all campaign shots owned by player zero.
	// OpenJK c9ab00e8 later narrowed the exception to speeders.
	const bool	  scaled	 = !arena && pilot->entityNumber == 0;
	const idStr	  name		 = va( scaled ? "mount_player_%s" : "mount_%s", weapon );
	const idDict *definition = gameLocal.FindEntityDefDict( name, false );
	if ( !definition ) {
		return;
	}
	idVec3 starts[ 12 ];
	idVec3 directions[ 12 ];
	idVec3 barrels[ 12 ];
	for ( int i = 0; i < 12; ++i ) {
		if ( !( volley.fire & ( 1 << i ) ) ) {
			continue;
		}
		if ( !VehicleMuzzle( *definition, i + 1, starts[ i ], directions[ i ] ) ) {
			return;
		}
		barrels[ i ]	   = directions[ i ];
		const bool correct = spawnArgs.GetBool( va( "veh_weap%dAim", slot ) );
		if ( arena ) {
			VehicleAimJK3MP( *pilot, correct, starts[ i ], directions[ i ] );
		} else if ( correct ) {
			VehicleAimJK3SP( *pilot, starts[ i ], directions[ i ] );
		}
	}
	const jkx::muzzleTrace_t trace = arena ? jkx::muzzleTrace_t::FromOrigin : jkx::muzzleTrace_t::AtMuzzleHeight;
	const idBounds bounds = arena ? idBounds( definition->GetVector( "mins" ), definition->GetVector( "maxs" ) )
								  : idBounds( vec3_origin ).Expand( jkx::MuzzleRadius( trace ) );
	int						 launched = 0;
	for ( int i = 0; i < 12; ++i ) {
		if ( volley.wait & ( 1 << i ) ) {
			spawnArgs.SetInt( va( "gunReady%d", i + 1 ), gameLocal.time + volley.delay );
		}
		if ( !( volley.fire & ( 1 << i ) ) || ammo < cost ) {
			continue;
		}
		const idVec3 launch = jkxBoltProjectile::TraceSetStartBounds( *this, starts[ i ], trace, bounds );
		if ( !LaunchVehicleShot( pilot, *definition, i + 1, launch, directions[ i ] ) ) {
			continue;
		}
		++launched;
		// The flash uses the original barrel even when aim or a wall
		// changed the projectile. Only the arena bolts it to the vehicle.
		if ( *definition->GetString( "fx_vehicle_muzzle" ) ) {
			if ( arena ) {
				const idStr tag = va( "muzzle%d", i + 1 );
				VehiclePulse( tag, "fx_vehicle_muzzle", false, NULL, NULL, definition );
			} else {
				gameLocal.PlayEffect( *definition, "fx_vehicle_muzzle", starts[ i ], barrels[ i ].ToMat3( ) );
			}
		}
		ammo -= cost;
		spawnArgs.SetInt( va( "rounds%d", slot ), ammo );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "vehicleShot %d %s %s muzzle=%d ammo=%d origin=%s\n", gameLocal.time, GetName( ),
							  name.c_str( ), i + 1, ammo, launch.ToString( 1 ) );
		}
	}
	if ( arena && jkx::ConsumeVehicleLockJK3MP( info->GetFloat( "veh_homing" ) > 0, launched ) ) {
		spawnArgs.Delete( "rocketTarget" );
		spawnArgs.Delete( "rocketLockTime" );
		spawnArgs.Delete( "rocketTargetTime" );
		spawnArgs.Delete( "rocketLockFrozen" );
	}
	if ( arena && ( volley.fire & ( volley.fire - 1 ) ) == 0 ) {
		spawnArgs.SetInt( next, volley.wait );
	}
}

bool jkxMount::LaunchShot( idEntity *owner, int index, const char *name, const idVec3 &direction, const idVec3 *target,
						   idVec3 &muzzle ) {
	const idDict *definition = gameLocal.FindEntityDefDict( name, false );
	idVec3		  forward	 = direction;
	if ( !definition || !VehicleMuzzle( *definition, index, muzzle, forward ) ) {
		return false;
	}
	if ( target ) {
		forward = *target - muzzle;
		if ( !forward.Normalize( ) ) {
			return false;
		}
	}
	return LaunchVehicleShot( owner, *definition, index, muzzle, forward );
}

bool jkxMount::VehicleMuzzle( const idDict &definition, int index, idVec3 &muzzle, idVec3 &forward ) {
	idVec3 offset;

	if ( !IsShootingEnabled( ) || !TagPoint( va( "muzzle%d", index ), offset ) ) {
		return false;
	}
	// WP_CalcVehMuzzle levels ground mounts. The campaign instead uses
	// CG_Player's interpolated axis and horizontal velocity prediction.
	const idMat3 axis = gameLocal.isMultiplayer && ( ArenaGroundMount( ) || ConfiguredWalker( ) )
							? idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )
							: viewAxis;
	muzzle			  = VehicleOrigin( ) + offset * axis;
	if ( spawnArgs.GetBool( "legacy_walker" ) ) {
		trace_t		   trace;
		const idBounds bounds( definition.GetVector( "mins" ), definition.GetVector( "maxs" ) );
		gameLocal.TraceBounds( this, trace, physicsObj.GetAbsBounds( ).GetCenter( ), muzzle, bounds, MASK_SOLID, this );
		return trace.fraction >= 1.0f;
	}
	if ( !gameLocal.isMultiplayer ) {
		const idVec3 velocity = physicsObj.GetLinearVelocity( );
		muzzle.x += jkx::MuzzleAdvanceJK3SP( velocity.x );
		muzzle.y += jkx::MuzzleAdvanceJK3SP( velocity.y );
	}
	// Academy CG_Player uses the bolt's negative Y axis. Pose the two other tag vertices too.
	idVec3 first;
	idVec3 second;
	if ( !TagPoint( va( "muzzle%dVertex0", index ), first ) || !TagPoint( va( "muzzle%dVertex1", index ), second ) ) {
		return false;
	}
	idVec3 side = first - offset;
	if ( !side.Normalize( ) ) {
		return false;
	}
	forward = first - second;
	forward -= side * ( side * forward );
	if ( !forward.Normalize( ) ) {
		return false;
	}
	forward *= axis;
	return true;
}

bool jkxMount::LaunchVehicleShot( idEntity *owner, const idDict &definition, int index, const idVec3 &muzzle,
								  const idVec3 &forward ) {
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( definition, &entity ) || !entity || !entity->IsType( idProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *shot = static_cast<idProjectile *>( entity );
	if ( spawnArgs.GetBool( "legacy_walker" ) ) {
		jkx::BindWalkerShotSP( *shot, GetGameTitle( ), index );
	}
	shot->Create( owner, muzzle, forward, this, owner );
	shot->Launch( muzzle, forward, vec3_origin );
	// WP_FireVehicleWeapon sets EF_RADAROBJECT for stationary mines and
	// successfully guided shots only. Ordinary unguided rockets stay off.
	const bool arenaShot = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( arenaShot && definition.FindKey( "veh_lifetime" ) ) {
		shot->radarVehicleJK3MP = gameLocal.GetSpawnId( this );
	}
	if ( spawnArgs.GetBool( "legacy_walker" ) && *definition.GetString( "fx_vehicle_muzzle" ) ) {
		gameLocal.PlayEffect( definition, "fx_vehicle_muzzle", muzzle, forward.ToMat3( ) );
	}
	if ( !spawnArgs.GetBool( "legacy_walker" ) && !definition.FindKey( "veh_lifetime" ) &&
		 definition.GetInt( "health" ) > 0 ) {
		shot->health		= definition.GetInt( "health" );
		shot->fl.takedamage = true;
		shot->GetPhysics( )->SetContents( shot->GetPhysics( )->GetContents( ) | MASK_SHOT_BOUNDINGBOX |
										  CONTENTS_PROJECTILE );
	}
	if ( definition.GetFloat( "veh_homing" ) && shot->IsType( idGuidedProjectile::Type ) ) {
		idGuidedProjectile *guided = static_cast<idGuidedProjectile *>( shot );
		guided->CancelGuide( );
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( spawnArgs.GetInt( "rocketTarget" ) );
		idEntity *locked = ref.GetEntity( );
		if ( arenaShot && locked && locked->health > 0 && locked != owner && locked->IsType( idActor::Type ) &&
			 locked->GetInstance( ) == GetInstance( ) &&
			 jkx::VehicleLockReadyJK3( gameLocal.time - spawnArgs.GetInt( "rocketLockTime" ),
									   definition.GetInt( "veh_lockOnTime" ) ) &&
			 !HullTeammateJK3MP( spawnArgs, *static_cast<idActor *>( locked ) ) ) {
			guided->GuideTo( locked );
			shot->radarVehicleJK3MP = gameLocal.GetSpawnId( this );
			// The server only publishes otherEntityNum for a vehicle lock.
			if ( locked->IsType( jkxMount::Type ) ) {
				shot->radarTargetJK3MP = gameLocal.GetSpawnId( locked );
			}
		}
	}
	return true;
}

#include "../sp/vehicle/Walker.inl"
