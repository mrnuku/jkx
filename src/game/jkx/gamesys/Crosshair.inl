#include "../mp/PosedTrace.h"
#include "../jk3mp/SnapshotCull.h"

static idCVar cg_dynamicCrosshair( "cg_dynamicCrosshair", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								   "Aim the Academy multiplayer crosshair from the muzzle" );
static idCVar cg_dynamicCrosshairPrecision( "cg_dynamicCrosshairPrecision", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
											"Test the Academy multiplayer muzzle ray against posed models" );

static idCVar cg_crosshairHealth( "cg_crosshairHealth", "0", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								  "Color the multiplayer reticle by the viewed player's health and shields" );
static idCVar cg_drawCrosshair( "cg_drawCrosshair", "1", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
								"JK2 projected reticle, 0 off or 1 through 10", 0, 10 );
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

// Match the projected reticle of Raven's JK2 CG_DrawCrosshair / CG_ScanForCrosshairEntity.
// Source reference 85f58467344d3ccbc6e2501a9af573ff4488a898, code/cgame/cg_draw.cpp.
static bool WorldCoordToScreenCoordFloat( const renderView_t &view, const idVec3 &worldCoord, idVec2 &screen ) {
	const idVec3 trans	 = worldCoord - view.vieworg;
	const float	 forward = trans * view.viewaxis[ 0 ];
	if ( !( forward > 0.01f && forward <= 65536.0f && view.fov_x > 0.0f && view.fov_x < 179.0f && view.fov_y > 0.0f &&
			view.fov_y < 179.0f ) ) {
		return false;
	}
	const float x = -( trans * view.viewaxis[ 1 ] ) / ( forward * idMath::Tan( DEG2RAD( view.fov_x ) * 0.5f ) );
	const float y = -( trans * view.viewaxis[ 2 ] ) / ( forward * idMath::Tan( DEG2RAD( view.fov_y ) * 0.5f ) );
	if ( !( x >= -1.0f && x <= 1.0f && y >= -1.0f && y <= 1.0f ) ) {
		return false;
	}
	screen.Set( ( 1.0f + x ) * ( SCREEN_WIDTH * 0.5f ), ( 1.0f + y ) * ( SCREEN_HEIGHT * 0.5f ) );
	return true;
}

static const idMaterial *ReticleMaterial( ) {
	const idDict *definitions = ReticleDef( );
	if ( definitions == NULL ) {
		return NULL;
	}
	const int	variant = cg_drawCrosshair.GetInteger( ) % 10;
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
	if ( cg_drawCrosshair.GetInteger( ) == 0 || health <= 0 || disableHud || !g_showHud.GetBool( ) || spectating ||
		 influenceActive != INFLUENCE_NONE || objectiveSystemOpen || gameDebug.IsHudActive( DBGHUD_ANY ) ||
		 GuiActive( ) || privateCameraView || gameLocal.GetCamera( ) || gameLocal.inCinematic || IsVRHandAiming( ) ||
		 weaponWheelBlend > 0.01f ||
		 ( !seated && ( vehicleController.IsDriving( ) || zoomed || !weapon || !weaponEnabled || hiddenWeapon ) ) ) {
		return;
	}
	const idMaterial *material = ReticleMaterial( );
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
	bool			confirmPose		 = false;
	if ( outcastGun ) {
		mask = MASK_SHOT_BOUNDINGBOX;
		if ( cg_dynamicCrosshair.GetBool( ) ) {
			// Both arena guns sight between the barrels with the same downward limit.
			// Outcast keeps its own trace length and ignores the player only.
			gunner->EmplacedSightMP( view, start, direction );
		} else {
			start	  = view.vieworg;
			direction = view.viewaxis[ 0 ];
			range	  = 131072;
		}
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
	trace_t			hit;
	if ( confirmPose ) {
		clip->TracePointFiltered( hit, start, start + direction * range, mask, passEntity, secondPassEntity,
								  ConfirmReticleHitJK3MP );
	} else {
		clip->Translation( hit, start, start + direction * range, NULL, mat3_identity, mask, passEntity,
						   secondPassEntity );
	}
	const idEntity *target = NULL;
	if ( hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < MAX_GENTITIES ) {
		target = gameLocal.GetTraceEntity( hit );
	}
	// Ceiling turrets use a body clip model. Limit the trace to the first opaque hit.
	if ( !seated && hit.fraction > 0.0f ) {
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
	if ( hit.fraction > 0.0f ) {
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
	idVec2 screen;
	if ( ( arena || outcastGun ) && !cg_dynamicCrosshair.GetBool( ) ) {
		screen.Set( SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f );
	} else if ( !WorldCoordToScreenCoordFloat( view, hit.endpos, screen ) ) {
		return;
	}
	idVec4 color = colorWhite;
	if ( target != NULL && target->health > 0 ) {
		if ( jkxClassicHud::MultiplayerActive( ) && target->IsType( jkxMultiplayerPlayer::Type ) ) {
			const jkxMultiplayerPlayer &other = *static_cast<const jkxMultiplayerPlayer *>( target );
			const jkxHudState			viewed( other );
			if ( !viewed.concealed && !other.spectating ) {
				color =
					gameLocal.IsTeamGame( ) && other.team == team ? idVec4( 0, 1, 0, 1 ) : idVec4( 1, .15f, .12f, 1 );
				const bool oldViewport = renderSystem->GetUseUIViewportFor2D( );
				renderSystem->SetUseUIViewportFor2D( false );
				jkxClassicMatchHud::Text( gameLocal.userInfo[ other.entityNumber ].GetString( "ui_name" ), screen.x,
										  screen.y + 23, 200, color );
				renderSystem->SetUseUIViewportFor2D( oldViewport );
			}
		} else if ( target->IsType( jkxTripMine::Type ) ) {
			color.Set( 1.0f, 0.0f, 0.0f, 1.0f );
		} else if ( idStr::Icmp( target->GetEntityDefName( ), "ceiling_turret" ) == 0 ) {
			if ( target->spawnArgs.GetInt( "turret_protected_team", "1" ) == team ) {
				color.Set( 0.0f, 1.0f, 0.0f, 1.0f );
			} else {
				color.Set( 1.0f, 0.1f, 0.1f, 1.0f );
			}
		} else if ( target->IsType( idAI::Type ) ) {
			const idActor *actor = static_cast<const idActor *>( target );
			if ( actor->team == team ) {
				color.Set( 0.0f, 1.0f, 0.0f, 1.0f );
			} else if ( actor->team != AITEAM_NEUTRAL ) {
				color.Set( 1.0f, 0.1f, 0.1f, 1.0f );
			}
		}
	}
	if ( ( arena || gunner ) && cg_crosshairHealth.GetBool( ) ) {
		color = jkxClassicMatchHud::ColorForHealth( health, inventory.armor );
	}
	const int screenWidth  = renderSystem->GetScreenWidth( );
	const int screenHeight = renderSystem->GetScreenHeight( );
	if ( screenWidth <= 0 || screenHeight <= 0 ) {
		return;
	}
	const jkxMultiplayerPlayer *viewed = arena ? arena : gunner;
	const float					height = cg_crosshairSize.GetFloat( ) * ( viewed ? viewed->PickupScaleMP( ) : 1.0f );
	const float width =
		height * ( float( SCREEN_WIDTH ) * float( screenHeight ) ) / ( float( SCREEN_HEIGHT ) * float( screenWidth ) );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( color );
	renderSystem->DrawStretchPic( screen.x - width * 0.5f, screen.y - height * 0.5f, width, height, 0, 0, 1, 1,
								  material );
	if ( target && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		jkxClassicMatchHud::DrawHealthBar( *this, *target, screen, height );
	}
	if ( arena ) {
		jkxClassicMatchHud::DrawActionTimer( *arena );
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
