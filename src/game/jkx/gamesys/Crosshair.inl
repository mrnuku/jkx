// Copyright (C) 2026 JKX
#include "../jk3mp/PosedTrace.h"
#include "../mp/ArenaChat.h"
#include "../jk3/vehicle/Volley.h"
#include "../jk3mp/SnapshotCull.h"
#include "../mp/DuelContact.h"
#include "../mp/hud/Pickup.h"
#include "TargetMP.h"
#include "Projection.h"
#include "../entity/TriggerPolicy.h"

static idCVar cg_crosshairForceHint( "cg_crosshairForceHint", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
									 "Highlight Force interactions in the campaign" );
static idCVar cg_crosshairIdentifyTarget( "cg_crosshairIdentifyTarget", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
										  "Identify campaign targets by reticle color" );
static idCVar cg_drawCrosshairNames( "cg_drawCrosshairNames", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
									 "Identify players under the reticle" );
static idCVar cg_crosshairX( "cg_crosshairX", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER, "Fixed reticle X offset" );
static idCVar cg_crosshairY( "cg_crosshairY", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER, "Fixed reticle Y offset" );

static idCVar cg_dynamicCrosshair( "cg_dynamicCrosshair", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								   "Project the reticle from the shot ray (always enabled in Academy campaign)" );
static idCVar cg_dynamicCrosshairPrecision( "cg_dynamicCrosshairPrecision", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
											"Test the Academy multiplayer muzzle ray against posed models" );

static idCVar cg_crosshairHealth( "cg_crosshairHealth", "0", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								  "Color the multiplayer reticle by the viewed player's health and shields" );
static idCVar cg_drawCrosshair( "cg_drawCrosshair", "1", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
								"Reticle, 0 off, 1 through 10 in Outcast or any positive value in Academy", 0, 10 );
static idCVar cg_crosshairSize( "cg_crosshairSize", "24", CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE,
								"JK2 reticle size in 480-high screen units", 8, 96 );
static idCVar cg_crosshairDebug( "cg_crosshairDebug", "0", CVAR_GAME | CVAR_BOOL,
								 "record JK2 reticle ray and projection on the player" );

static const idDict *ReticleDef( ) {
	if ( !IsJK2ForceWorld( ) && !jkxClassicHud::MultiplayerActive( ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( "jk2_crosshairs", false );
}

static const idMaterial *ReticleMaterial( ) {
	const idDict *definitions = ReticleDef( );
	if ( definitions == NULL ) {
		return NULL;
	}
	const bool academy =
		gameLocal.CampaignTitle( ) == jkx::GAME_JK3 || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( jkxClassicHud::ClassicHudActive( ) && g_crosshairCustom.GetBool( ) ) {
		// Respect only a material chosen from the Classic picker. A stock
		// profile may still name one of the unrelated Q4 weapon sights.
		for ( const idKeyValue *entry = definitions->MatchPrefix( "crosshair_" ); entry;
			  entry					  = definitions->MatchPrefix( "crosshair_", entry ) ) {
			if ( !entry->GetValue( ).Icmp( g_crosshairCustomFile.GetString( ) ) ) {
				return declManager->FindMaterial( entry->GetValue( ), false );
			}
		}
	}
	const int	variant = jkx::CrosshairIndex( academy, cg_drawCrosshair.GetInteger( ) );
	const char *name	= definitions->GetString( va( "crosshair_%d", variant ) );
	return *name ? declManager->FindMaterial( name, false ) : NULL;
}

static bool ConfirmReticleHitJK3MP( idEntity &entity, const idVec3 &start, const idVec3 &end ) {
	const bool					actor	= entity.IsType( idActor::Type );
	const int					handle	= entity.GetModelDefHandle( );
	const jkx::reticleContact_t contact = jkx::ReticleContactJK3MP( actor, entity.fl.networkStale, handle >= 0 );
	if ( contact != jkx::reticleContact_t::ConfirmPose ) {
		return contact == jkx::reticleContact_t::Hull;
	}
	// CG_ClipMoveToEntities keeps the hull fraction. The skeletal trace
	// can veto that hit, even when another body overlaps the same ray.
	modelTrace_t pose;
	return gameRenderWorld->ModelTrace( pose, handle, start, end, 0.0f );
}

static bool UseHintJK3SP( idPlayer &player );

// CanUseInfrontOfPartOfLevel tests contact with a USE_BUTTON volume
// even when there is no solid control under the crosshair. Do not fire
// the trigger, or hide the hint merely because activation is delayed.
static bool TriggerUseHintJK3SP( idPlayer &player ) {
	idClipModel	  *models[ MAX_GENTITIES ];
	const idBounds bounds = player.GetPhysics( )->GetAbsBounds( );
	const int count = gameLocal.ClipModelsTouchingBounds( &player, bounds, CONTENTS_TRIGGER, models, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *trigger = models[ i ]->GetEntity( );
		if ( !trigger || !trigger->IsType( idTrigger_Multi::Type ) ) {
			continue;
		}
		const idDict &args = trigger->spawnArgs;
		if ( !args.GetBool( "require_use" ) || args.GetBool( "aim_use_replaced" ) || args.GetBool( "inactive" ) ||
			 args.GetBool( "trigger_retired" ) || args.GetBool( "noTouch" ) || args.GetBool( "noClient" ) ||
			 args.GetBool( "onlyVehicle" ) || !jkx::TriggerActorSP( *trigger, player ) ) {
			continue;
		}
		// Native campaign TouchTriggers also admits bounds overlap for
		// non-damaging player triggers when the precise clip test misses.
		if ( !bounds.IntersectsBounds( models[ i ]->GetAbsBounds( ) ) &&
			 !player.GetPhysics( )->ClipContents( models[ i ] ) ) {
			continue;
		}
		if ( args.GetBool( "facing" ) && !jkx::TriggerFacingSP( *trigger, player ) ) {
			continue;
		}
		const char *target = args.GetString( "source_target" );
		// Raven's G_IsTriggerUsable excludes these authored destinations
		// from the hint only. Their activation behavior remains unchanged.
		if ( !*target ? *args.GetString( "function" ) != '\0'
					  : idStr::Icmp( target, "n" ) && idStr::Icmp( target, "neveropen" ) &&
							idStr::Icmp( target, "run_gran_drop" ) && idStr::Icmp( target, "speaker" ) &&
							idStr::Icmp( target, "locked" ) ) {
			return true;
		}
	}
	return false;
}

static bool ForceMoverHint( const idEntity &entity, int &flags ) {
	flags = entity.spawnArgs.GetInt( "source_spawnflags" );
	if ( entity.IsType( idDoor::Type ) ) {
		return ( flags & 2 ) || entity.spawnArgs.GetBool( "force_activate" );
	}
	return ( flags & 3 ) && !idStr::Icmp( entity.spawnArgs.GetString( "source_classname" ), "func_static" );
}

static bool ForceTargetSP( idPlayer &player, const idVec3 &eye, const idVec3 &forward, trace_t &trace ) {
	// CG_ScanForCrosshairEntity looks from the eyes before it tries the muzzle.
	// A scripted mind trick gets the full ray. Movers use the learned throw radius.
	gameLocal.TracePoint( &player, trace, eye, eye + forward * 2048.0f,
						  MASK_OPAQUE | MASK_SHOT_BOUNDINGBOX | CONTENTS_ITEMCLIP, &player );
	const idEntity *entity = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( !entity || entity->IsHidden( ) ) {
		return false;
	}
	if ( entity->IsType( idActor::Type ) ) {
		return player.spawnArgs.GetInt( "force_mindtrick_level" ) && entity->health > 0 &&
			   *entity->spawnArgs.GetString( "mindtrick_function" );
	}
	int flags;
	if ( !ForceMoverHint( *entity, flags ) ) {
		return false;
	}
	const int rank =
		jkx::ForceHintRank( entity->IsType( idDoor::Type ), flags, player.spawnArgs.GetInt( "force_push_level" ),
							player.spawnArgs.GetInt( "force_pull_level" ) );
	return rank > 0 && trace.fraction * 2048.0f <= jk2::ThrowRadius( Min( rank, 3 ) );
}

#include "../mp/hud/Overlay.h"

// CG_ScanForCrosshairEntity checks the snapshot client being followed.
// The local spectator's own trick bit can differ from that client's.
static bool ReticleConcealedMP( const idPlayer &view, const jkxMultiplayerPlayer &target ) {
	const jkx::predictionState_t &state = target.ForceGlowStateMP( );
	return target.Cloaked( ) || target.fl.networkStale ||
		   ( jkx::TrickActiveMP( state.trickUntil, gameLocal.time ) &&
			 ( state.trickTargets & jkx::MindTrickBit( view.entityNumber ) ) != 0 );
}

static void PaintReticle( idUserInterface &status ) {
	renderSystem->SetColor( colorWhite );
	status.StateChanged( gameLocal.realClientTime );
	status.Redraw( gameLocal.realClientTime );
}

void idPlayer::DrawReticle( const renderView_t &view ) {
	if ( !IsJK2ForceWorld( ) && !jkxClassicHud::MultiplayerActive( ) ) {
		return;
	}
	const bool debug = cg_crosshairDebug.GetBool( );
	if ( debug ) {
		spawnArgs.SetBool( "crosshair_visible", false );
	}
	rvVehicle	*vehicle = vehicleController.GetVehicle( );
	jkxEmplaced *mounted =
		vehicle != NULL && vehicle->IsType( jkxEmplaced::Type ) ? static_cast<jkxEmplaced *>( vehicle ) : NULL;
	jkxMount  *ride	  = vehicle && vehicle->IsType( jkxMount::Type ) && jkxClassicHud::ClassicHudActive( )
							? static_cast<jkxMount *>( vehicle )
							: NULL;
	jkxMultiplayerPlayer *arena =
		gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && IsType( jkxMultiplayerPlayer::Type )
			? static_cast<jkxMultiplayerPlayer *>( this )
			: NULL;
	jkxMultiplayerPlayer *gunner =
		gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP && IsType( jkxMultiplayerPlayer::Type )
			? static_cast<jkxMultiplayerPlayer *>( this )
			: NULL;
	const bool outcastGun = gunner && gunner->UsingEmplaced( );
	const bool seated	  = outcastGun || mounted || ride || ( arena && arena->OperatingGun( ) );
	const jkxMultiplayerPlayer *viewed	   = arena ? arena : gunner;
	const bool					observing  = viewed && spectating;
	const bool					scoped	   = viewed && jkx::ArenaScopeMP( viewed->ForceGlowStateMP( ).usingBinoculars,
																		  viewed->ForceGlowStateMP( ).scope.active );
	if ( ( !observing && ( health <= 0 || spectating ) ) || disableHud || !g_showHud.GetBool( ) ||
		 influenceActive != INFLUENCE_NONE || objectiveSystemOpen || gameDebug.IsHudActive( DBGHUD_ANY ) ||
		 GuiActive( ) || gameLocal.GetCamera( ) || gameLocal.inCinematic || IsVRHandAiming( ) ||
		 weaponWheelBlend > 0.01f ) {
		return;
	}
	const bool academySP = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	// CG_UseIcon is independent of weapon zoom and cg_drawCrosshair.
	if ( academySP && jkxClassicHud::ClassicHudActive( ) && UseHintJK3SP( *this ) ) {
		jkxClassicHud::QueueUseHint( );
	}
	if ( privateCameraView || cg_drawCrosshair.GetInteger( ) == 0 || ( arena && arena->FallingToDeath( ) ) ||
		 ( gunner && gunner->FallingToDeath( ) ) ||
		 ( !observing && !seated &&
		   ( vehicleController.IsDriving( ) || ( zoomed && !scoped ) || !weapon || !weaponEnabled ||
			 hiddenWeapon ) ) ) {
		return;
	}
	// CG_DrawCrosshair gives the occupied Academy vehicle first choice.
	// An unarmed profile or a missing image keeps the player's sight.
	const idMaterial *material = nullptr;
	if ( arena && ride ) {
		const char *image = ride->spawnArgs.GetString( "veh_crosshairShader" );
		if ( *image ) {
			material = declManager->FindMaterial( va( "jk3/%s", image ), false );
		}
	}
	if ( !material ) {
		material = ReticleMaterial( );
	}
	if ( material == NULL ) {
		return;
	}
	idClip *clip = gameLocal.GetEntityClipWorld( this );
	if ( clip == NULL ) {
		return;
	}
	idVec3	   start;
	idVec3	   direction;
	const idEntity *passEntity		 = this;
	const idEntity *secondPassEntity = NULL;
	int				mask			 = MASK_SHOT_RENDERMODEL;
	float			range			 = 4096.0f;
	bool			fighterCamera	 = false;
	bool			confirmPose		 = false;
	const bool		projected		 = !observing && ( academySP || cg_dynamicCrosshair.GetBool( ) );
	trace_t			hit;
	const bool		forceTrace =
		!gameLocal.isMultiplayer && ForceTargetSP( *this, GetEyePosition( ), viewAngles.ToForward( ), hit );
	if ( forceTrace ) {
		start	  = GetEyePosition( );
		direction = viewAngles.ToForward( );
	} else if ( !projected && ( !arena || observing ) ) {
		start	  = view.vieworg;
		direction = view.viewaxis[ 0 ];
		if ( gunner || observing ) {
			mask  = MASK_SHOT_BOUNDINGBOX;
			range = 131072;
		}
	} else if ( outcastGun ) {
		mask = MASK_SHOT_BOUNDINGBOX;
		gunner->EmplacedSightMP( view, start, direction );
	} else if ( arena ) {
		const bool	dynamic		 = cg_dynamicCrosshair.GetBool( );
		const float distanceCull = gameLocal.world ? gameLocal.world->spawnArgs.GetFloat( "distanceCull", "6000" )
												   : jkx::DEFAULT_DISTANCE_CULL;
		const jkx::crosshairTrace_t scan =
			jkx::CrosshairTraceJK3MP( dynamic, cg_dynamicCrosshairPrecision.GetBool( ), distanceCull );
		confirmPose = scan.posed;
		mask		= MASK_SHOT_BOUNDINGBOX;
		range = scan.range;
		if ( !dynamic ) {
			start	  = view.vieworg;
			direction = view.viewaxis[ 0 ];
		} else if ( ride && ride->spawnArgs.GetBool( "veh_hideRider" ) ) {
			// Visible riders still use their own weapon. Hidden riders aim along
			// the vehicle, independently of camera pitch and the last input tick.
			ride->VehicleSightJK3MP( start, direction );
			passEntity		 = ride;
			secondPassEntity = this;
			fighterCamera	 = jkx::FighterCameraRayJK3MP( ride->Fighter( ), range );
		} else if ( !arena->CrosshairRayJK3MP( view, start, direction, passEntity ) ) {
			return;
		} else if ( passEntity != this ) {
			secondPassEntity = this;
		}
	} else {
		const bool hasShotRay = ride	  ? ride->GetNominalShotRay( start, direction )
								: mounted ? mounted->GetNominalShotRay( start, direction )
										  : weapon->GetNominalShotRay( start, direction );
		if ( !hasShotRay ) {
			return;
		}
		if ( seated ) {
			mask			 = MASK_SHOT_BOUNDINGBOX;
			passEntity		 = vehicle;
			secondPassEntity = this;
		}
	}
	if ( confirmPose ) {
		clip->TracePointFiltered( hit, start, start + direction * range, mask, passEntity, secondPassEntity,
								  ConfirmReticleHitJK3MP );
		if ( fighterCamera ) {
			// CG_ScanForCrosshairEntity corrects near targets on huge maps.
			// Aim at the full ray endpoint, not the first obstruction.
			idVec3 ray = start + direction * range - view.vieworg;
			if ( ray.Normalize( ) ) {
				trace_t extra;
				clip->TracePointFiltered( extra, view.vieworg, view.vieworg + ray * jkx::crosshairAccuracyJK3MP, mask,
										  passEntity, secondPassEntity, ConfirmReticleHitJK3MP );
				if ( jkx::CameraHitJK3MP( extra.fraction, ( start - view.vieworg ).Length( ),
										  ride->spawnArgs.GetFloat( "veh_length" ), hit.fraction * range ) ) {
					hit = extra;
				}
			}
		}
	} else if ( !forceTrace ) {
		clip->Translation( hit, start, start + direction * range, NULL, mat3_identity, mask, passEntity,
						   secondPassEntity );
	}
	const idEntity *target = NULL;
	if ( hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < MAX_GENTITIES ) {
		target = gameLocal.GetTraceEntity( hit );
	}
	// Ceiling turrets use a body clip model. Limit the trace to the first opaque hit.
	if ( !forceTrace && !seated && hit.fraction > 0.0f ) {
		trace_t bodyHit;
		clip->Translation( bodyHit, start, hit.endpos, NULL, mat3_identity, CONTENTS_BODY, passEntity,
						   secondPassEntity );
		if ( bodyHit.fraction < 1.0f && bodyHit.c.entityNum >= 0 && bodyHit.c.entityNum < MAX_GENTITIES ) {
			const idEntity *body = gameLocal.GetTraceEntity( bodyHit );
			if ( body != NULL && body->health > 0 && idStr::Icmp( body->GetEntityDefName( ), "ceiling_turret" ) == 0 ) {
				hit	   = bodyHit;
				target = body;
			}
		}
	}
	// Fixed mines use projectile clipping. Keep other projectile hits out of the aim trace.
	if ( !forceTrace && hit.fraction > 0.0f ) {
		trace_t mineHit;
		clip->Translation( mineHit, start, hit.endpos, NULL, mat3_identity, CONTENTS_PROJECTILECLIP, passEntity,
						   secondPassEntity );
		if ( mineHit.fraction < 1.0f && mineHit.c.entityNum >= 0 && mineHit.c.entityNum < MAX_GENTITIES ) {
			const idEntity *mine = gameLocal.GetTraceEntity( mineHit );
			if ( mine != NULL && mine->IsType( jkxTripMine::Type ) && mine->CanTakeDamage( ) && mine->health > 0 ) {
				hit	   = mineHit;
				target = mine;
			}
		}
	}
	if ( !gameLocal.isMultiplayer && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_ROCKET_LAUNCHER ) {
		spawnArgs.SetInt( "rocketCrosshairId", target ? gameLocal.GetSpawnId( target ) : 0 );
		spawnArgs.SetInt( "rocketCrosshairFrame", gameLocal.framenum );
	}
	idVec2 screen;
	if ( !projected ) {
		screen.Set( SCREEN_WIDTH * 0.5f + cg_crosshairX.GetInteger( ),
					SCREEN_HEIGHT * 0.5f + cg_crosshairY.GetInteger( ) );
	} else if ( !jkx::WorldCoordToScreenCoordFloat( view, hit.endpos, screen, arena != NULL ) ) {
		return;
	}
	// CG_ScanForCrosshairEntity refreshes the command target even with
	// names hidden. A miss replaces it too, except inside Outcast fog.
	idPlayer  *viewer = ( arena || gunner ) ? gameLocal.GetLocalPlayer( ) : NULL;
	const bool activeView =
		viewer && jkx::ChatViewSlotMP( viewer->entityNumber, viewer->spectating, viewer->spectator ) == entityNumber;
	// CG_ScanForCrosshairEntity promotes a vehicle's pilot before both
	// crosshair tint and name selection. Keep the hull as the bar target.
	const idEntity *subject = target;
	if ( arena && target && target->IsType( jkxMount::Type ) ) {
		const jkxMount &mount = static_cast<const jkxMount &>( *target );
		const idActor  *pilot = mount.GetNumPositions( ) ? mount.GetPosition( 0 )->GetDriver( ) : NULL;
		subject				  = pilot && mount.OwnsSeatMP( *pilot ) ? pilot : NULL;
	}
	const jkxMultiplayerPlayer *aimPlayer = subject && subject->IsType( jkxMultiplayerPlayer::Type )
												? static_cast<const jkxMultiplayerPlayer *>( subject )
												: NULL;
	if ( activeView ) {
		idDict	 &aimState = viewer->spawnArgs;
		const int viewId   = gameLocal.GetSpawnId( this );
		if ( aimState.GetInt( "arenaAimView", "-1" ) != viewId ) {
			// A fog hit can preserve a name, but never across camera handoffs.
			aimState.Delete( "arenaAim" );
			aimState.SetInt( "arenaAimView", viewId );
		}
		const jkxMultiplayerPlayer *other = aimPlayer;
		if ( other && ReticleConcealedMP( *this, *other ) ) {
			if ( aimState.GetInt( "arenaAim", "-1" ) == gameLocal.GetSpawnId( other ) ) {
				aimState.Delete( "arenaAim" );
			}
		} else if ( arena || !( clip->PointContents( hit.endpos ) & CONTENTS_FOG ) ) {
			if ( other && !other->spectating ) {
				aimState.SetInt( "arenaAim", gameLocal.GetSpawnId( other ) );
				aimState.SetInt( "arenaAimTime", gameLocal.time );
			} else {
				aimState.Delete( "arenaAim" );
			}
		}
	}
	if ( observing ) {
		// CG_DrawCrosshair( NULL, 0 ) never colors a spectator's fixed
		// sight from the scan used to identify players.
		target = NULL;
	}
	int		   moverFlags;
	const bool moverHint = arena && target && !cg_crosshairHealth.GetBool( ) &&
						   jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER &&
						   ForceMoverHint( *target, moverFlags ) && !target->spawnArgs.GetBool( "locked" );
	const bool hint		 = forceTrace && cg_crosshairForceHint.GetBool( );
	idVec4	   color	 = colorWhite;
	if ( hint || moverHint ) {
		color.Set( .2f, .5f, 1, 1 );
	} else if ( target && ( arena || gunner || ( cg_crosshairIdentifyTarget.GetBool( ) ) ) ) {
		if ( jkxClassicHud::MultiplayerActive( ) && aimPlayer ) {
			const jkxMultiplayerPlayer &other = *aimPlayer;
			if ( other.health > 0 && !other.spectating && !ReticleConcealedMP( *this, other ) ) {
				const bool ally = ( gameLocal.IsTeamGame( ) && other.team == team ) ||
								  ( arena && rvDuelGameState::PowerDuel( ) && jkx::SameDuelRoleMP( *arena, other ) );
				color			= ally ? idVec4( 0, 1, 0, 1 ) : idVec4( 1, 0, 0, 1 );
				if ( jkx::DuelIsolatedMP( *this, other ) ) {
					color.Set( .4f, .4f, .4f, 1 );
				}
			} else {
				target = NULL;
			}
		} else if ( arena || gunner ) {
			// Arena objects require published targeting flags. Campaign
			// mines and AI team colors do not participate in this scan.
			jkxClassicMatchHud::ReticleColorMP( *this, *target, color );
		} else if ( target->IsType( jkxTripMine::Type ) ) {
			color.Set( 1.0f, 0.0f, 0.0f, 1.0f );
		} else if ( idStr::Icmp( target->GetEntityDefName( ), "ceiling_turret" ) == 0 ) {
			if ( target->spawnArgs.GetInt( "turret_protected_team", "1" ) == team ) {
				color.Set( 0.0f, 1.0f, 0.0f, 1.0f );
			} else {
				color.Set( 1.0f, 0.0f, 0.0f, 1.0f );
			}
		} else if ( target->IsType( idAI::Type ) ) {
			const idActor *actor = static_cast<const idActor *>( target );
			if ( academySP &&
				 ( actor->spawnArgs.GetBool( "cloaked" ) || actor->spawnArgs.GetBool( "saboteurCloaked" ) ) ) {
				color = colorWhite;
			} else if ( academySP && !idStr::Icmp( spawnArgs.GetString( "npc_team" ), "free" ) ) {
				color.Set( 1.0f, 0.1f, 0.1f, 1 );
			} else if ( actor->team == team ) {
				color.Set( 0.0f, 1.0f, 0.0f, 1.0f );
			} else if ( actor->team != AITEAM_NEUTRAL ) {
				color.Set( 1.0f, 0.1f, 0.1f, 1.0f );
			}
		} else if ( academySP && target->spawnArgs.GetInt( "redCrosshair" ) ) {
			color = colorRed;
		} else {
			const idVec4 tint = target->spawnArgs.GetVec4( "startRGBA", "0 0 0 0" );
			// Raven treats black as unspecified so the sight remains readable.
			// Only the RGB channels participate, even for translucent objects.
			if ( tint.x || tint.y || tint.z ) {
				color.Set( tint.x, tint.y, tint.z, 1.0f );
			}
		}
	}
	idUserInterface *status = jkx::StatusDocument( jkx::STATUS_TARGET );
	if ( !status ) {
		return;
	}
	status->SetStateInt( "runs", 0 );
	status->SetStateString( "reticle", "" );
	status->SetStateString( "swirl", "" );
	status->SetStateFloat( "health", -1 );
	status->SetStateFloat( "ammo", -1 );
	status->SetStateFloat( "target", -1 );
	status->SetStateFloat( "timer", 0 );
	bool named = false;
	if ( activeView && cg_drawCrosshairNames.GetBool( ) ) {
		// In Outcast fog the previous client can persist. Use the same
		// guarded spawn ID as the aim commands and recheck concealment.
		const int						  time	= viewer->spawnArgs.GetInt( "arenaAimTime" );
		const float						  alpha = jkx::ReticleNameAlphaMP( gameLocal.time - time );
		idEntityPtr<jkxMultiplayerPlayer> aim;
		if ( time && alpha > 0 && aim.SetSpawnId( viewer->spawnArgs.GetInt( "arenaAim", "-1" ) ) && aim.GetEntity( ) ) {
			const jkxMultiplayerPlayer &other = *aim.GetEntity( );
			if ( !other.spectating && other.GetInstance( ) == GetInstance( ) && !ReticleConcealedMP( *this, other ) ) {
				const bool ally =
					( gameLocal.IsTeamGame( ) && other.team == team ) ||
					( arena && !observing && rvDuelGameState::PowerDuel( ) && jkx::SameDuelRoleMP( *arena, other ) );
				idVec4	   tint = ally ? colorGreen : colorRed;
				if ( gunner && gameLocal.IsTeamGame( ) ) {
					// Outcast labels use the absolute team color. The reticle
					// itself remains relative to the viewer.
					tint = other.team == TEAM_MARINE ? colorRed : colorBlue;
				}
				if ( jkx::DuelIsolatedMP( *this, other ) ) {
					tint = colorBlack;
				}
				tint.w	   = alpha;
				idStr name = gameLocal.userInfo[ other.entityNumber ].GetString( "ui_name" );
				if ( arena ) {
					name.RemoveColors( );
				}
				jkxClassicMatchHud::ReticleName( *status, name, tint );
				named = true;
			}
		}
	}
	// CG_DrawCrosshair suppresses modes 1 and 2 even without battery
	// power. Mode 3 amplifies light without obstructing the weapon sight.
	if ( scoped || ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "binoculars_active" ) ) ) {
		if ( named ) {
			const bool viewport = renderSystem->GetUseUIViewportFor2D( );
			renderSystem->SetUseUIViewportFor2D( false );
			PaintReticle( *status );
			renderSystem->SetUseUIViewportFor2D( viewport );
		}
		return;
	}
	if ( viewed && !observing && cg_crosshairHealth.GetBool( ) ) {
		color = jkxClassicMatchHud::ColorForHealth( health, inventory.armor );
	}
	const int screenWidth  = renderSystem->GetScreenWidth( );
	const int screenHeight = renderSystem->GetScreenHeight( );
	if ( screenWidth <= 0 || screenHeight <= 0 ) {
		return;
	}
	const float					pickup = viewed				  ? viewed->PickupScaleMP( )
										 : lastPickupTime > 0 ? jkx::PickupScaleMP( gameLocal.time - lastPickupTime )
															  : 1.0f;
	const float					height = jkx::ReticleHeight( cg_crosshairSize.GetFloat( ), pickup, arena && ride );
	const float width =
		height * ( float( SCREEN_WIDTH ) * float( screenHeight ) ) / ( float( SCREEN_HEIGHT ) * float( screenWidth ) );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	status->SetStateString( "reticle", va( "q4-decl/%s", material->GetName( ) ) );
	status->SetStateFloat( "x", screen.x );
	status->SetStateFloat( "y", screen.y );
	status->SetStateFloat( "width", width );
	status->SetStateFloat( "height", height );
	status->SetStateFloat( "R", color.x );
	status->SetStateFloat( "G", color.y );
	status->SetStateFloat( "B", color.z );
	status->SetStateFloat( "A", color.w );
	// Change direction at the current brightness, even when the pointer
	// leaves a switch halfway through the 300 ms fade-in.
	float glow = moverHint ? 0.5f : 0.0f;
	if ( !gameLocal.isMultiplayer ) {
		forceHintBlend	= jkx::ForceHintBlend( forceHintBlend, forceHintActive, gameLocal.time - forceHintTime );
		forceHintTime	= gameLocal.time;
		forceHintActive = hint;
		glow			= cg_crosshairForceHint.GetBool( ) ? forceHintBlend : 0.0f;
	}
	if ( glow > 0.0f ) {
		const idMaterial *swirl = declManager->FindMaterial(
			academySP || arena ? "jk3/classic/force_swirl" : "jk2/classic/force_swirl", false );
		if ( swirl ) {
			const float light = glow * ( .35f + .08f * idMath::Sin( gameLocal.time * .001f ) );
			status->SetStateFloat( "light", light );
			status->SetStateString( "swirl", va( "q4-decl/%s", swirl->GetName( ) ) );
		}
	}
	// CG_DrawCrosshair only sets crossEnt when the viewer-health tint is off.
	float offset = 0.f;
	if ( arena && !observing ) {
		if ( target && !cg_crosshairHealth.GetBool( ) ) {
			offset = jkxClassicMatchHud::DrawHealthBar( *status, *this, *target );
		}
		jkxClassicMatchHud::DrawActionTimer( *status, *arena );
	}
	PaintReticle( *status );
	if ( arena && !observing ) {
		renderSystem->SetUseUIViewportFor2D( false );
		jkxClassicMatchHud::DrawHackingJK3MP( *arena, screen, height, offset );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	if ( debug ) {
		if ( ride && ride->spawnArgs.GetBool( "trace_vehicle" ) &&
			 gameLocal.time / 250 != ( gameLocal.time - gameLocal.GetMSec( ) ) / 250 ) {
			gameLocal.Printf( "riderAim %d %s start=%s direction=%s hit=%s screen=%.1f %.1f\n", gameLocal.time,
							  ride->GetName( ), start.ToString( 1 ), direction.ToString( 2 ),
							  target ? target->GetName( ) : "-", screen.x, screen.y );
		}
		spawnArgs.SetBool( "crosshair_visible", true );
		spawnArgs.SetVector( "crosshair_hit", hit.endpos );
		spawnArgs.SetVector( "crosshair_screen", idVec3( screen.x, screen.y, 0.0f ) );
		spawnArgs.SetVector( "crosshair_ray", start );
		spawnArgs.SetVector( "crosshair_direction", direction );
		spawnArgs.SetVector( "crosshair_color", color.ToVec3( ) );
	}
}
