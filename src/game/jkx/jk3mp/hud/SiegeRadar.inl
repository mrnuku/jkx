// Copyright (C) 2026 JKX
#include "Radar.h"
#include "../../../Projectile.h"
#include "../../gamesys/Projection.h"
#include "../../jk3/vehicle/Volley.h"
#include "../../entity/PeriodicMover.h"
#include "../../common/gamesys/WorldSound.h"
#include "../SiegeTarget.h"
#include "../../hud/ClassicHud.h"
#include "../../weapon/SaberBlade.h"

static idCVar cg_drawRadar( "cg_drawRadar", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							"Show Academy team and vehicle radar" );

static float SiegeRadarAlphaJK3MP( int time ) {
	const float ramp = 0.9f * ( time % 200 ) / 200.0f;
	return ( time / 200 ) & 1 ? 0.1f + ramp : 1.0f - ramp;
}

static idVec3 RadarVehicleOriginJK3MP( const jkxMount &mount ) {
	// CG_DrawRadar uses the same vehicle origin as brackets. The converted
	// mount instead stands on the foot plane, below that trajectory.
	idVec3 origin = mount.GetPhysics( )->GetOrigin( );
	origin.z	  = jkx::VehicleOriginHeightJK3( origin.z );
	return origin;
}

static const idPlayer *RadarPilotJK3MP( const jkxMount &mount ) {
	const idActor *pilot = mount.GetNumPositions( ) ? mount.GetPosition( 0 )->GetDriver( ) : NULL;
	return pilot && pilot->IsType( idPlayer::Type ) && mount.OwnsSeatMP( *pilot )
			   ? static_cast<const idPlayer *>( pilot )
			   : NULL;
}

static idVec4 RadarVehicleColorJK3MP( const idPlayer &view, const jkxMount &mount ) {
	const idPlayer *pilot = RadarPilotJK3MP( mount );
	if ( !pilot ) {
		return colorWhite;
	}
	return !gameLocal.IsTeamGame( ) || pilot->team == view.team ? colorGreen : colorRed;
}

static void PresentRadarJK3MP( idUserInterface &doc, bool brackets ) {
	doc.SetStateBool( "vehicleView", brackets );
	doc.StateChanged( gameLocal.realClientTime );
	doc.Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( false );
}

static void DrawVehicleBracketsJK3MP( idPlayer &view ) {
	rvVehicle *ride = view.GetVehicleController( ).GetVehicle( );
	if ( !ride || !ride->IsType( jkxMount::Type ) || !static_cast<jkxMount *>( ride )->Fighter( ) ) {
		return;
	}
	const renderView_t *camera = view.GetRenderView( );
	idClip			   *clip   = gameLocal.GetEntityClipWorld( &view );
	idUserInterface	   *doc	   = jkx::StatusDocument( jkx::STATUS_RADAR );
	if ( !doc || !camera || camera->fov_x <= 0 || camera->fov_y <= 0 || !clip ) {
		return;
	}
	const int  lock	 = ride->spawnArgs.GetInt( "rocketTarget", "-1" );
	const int  aim	 = view.spawnArgs.GetInt( "arenaAimView", "-1" ) == gameLocal.GetSpawnId( &view ) &&
							   view.spawnArgs.GetInt( "arenaAimTime", "-1" ) == gameLocal.time
						   ? view.spawnArgs.GetInt( "arenaAim", "-1" )
						   : -1;
	const bool teams = gameLocal.IsTeamGame( );
	const int  side	 = !teams ? 0 : view.team == TEAM_MARINE ? 1 : view.team == TEAM_STROGG ? 2 : 0;
	// SV_QsortEntityNumbers establishes slot order before CG_AddBracketedEnt.
	// A replacement in a reused slot keeps that priority.
	int visible = 0;
	int count	= 0;
	for ( int slot = MAX_CLIENTS; slot < ENTITYNUM_MAX_NORMAL && count < jkx::bracketCapacityJK3MP; ++slot ) {
		idEntity *ent = gameLocal.entities[ slot ];
		if ( !ent || ent == ride || !ent->IsType( jkxMount::Type ) || ent->GetInstance( ) != view.GetInstance( ) ||
			 ent->IsHidden( ) || ent->fl.networkStale ) {
			continue;
		}
		++count;
		const jkxMount &mount  = *static_cast<const jkxMount *>( ent );
		const idVec3	origin = RadarVehicleOriginJK3MP( mount );
		const idVec3	delta  = origin - camera->vieworg;
		idVec2			screen;
		if ( !jkx::WorldCoordToScreenCoordFloat( *camera, origin, screen, true ) ) {
			continue;
		}
		const float		distance = delta.Length( );
		const idPlayer *pilot	 = RadarPilotJK3MP( mount );
		// TrackMissileJK3MP accepts both the hull and its exposed pilot.
		const bool targeted = jkx::BracketTargetJK3MP( gameLocal.GetSpawnId( ent ),
													   pilot ? gameLocal.GetSpawnId( pilot ) : -1, lock, aim );
		// Near or occluded vehicles only get brackets while targeted.
		trace_t trace;
		if ( !jkx::BracketRangeJK3MP( targeted, distance ) ||
			 ( !targeted && clip->TracePoint( trace, camera->vieworg, origin, MASK_OPAQUE, ride ) ) ) {
			continue;
		}
		const float radius	 = mount.spawnArgs.GetFloat( "veh_g2radius" );
		const float size	 = jkx::BracketSizeJK3MP( distance, radius > 0 ? radius : 64 );
		const int	relation = jkx::BracketSideJK3MP( pilot != NULL, !teams || ( pilot && pilot->team == view.team ),
													  mount.spawnArgs.GetInt( "teamowner" ), side );
		doc->SetStateFloat( va( "bracket%d.x", visible ), screen.x );
		doc->SetStateFloat( va( "bracket%d.y", visible ), screen.y );
		doc->SetStateFloat( va( "bracket%d.size", visible ), size );
		doc->SetStateInt( va( "bracket%d.side", visible ), relation );
		++visible;
	}
	if ( visible ) {
		doc->SetStateInt( "brackets", visible );
		PresentRadarJK3MP( *doc, true );
	}
}

static void BindRadarContactJK3MP( idUserInterface &doc, int &contacts, const char *icon, const idVec4 &color,
								   float distance, const idVec3 &delta, const idMat3 &axes, float size ) {
	// CG_AddRadarEnt reserves MAX_CLIENTS + 16 slots. Keep evaluating alarms
	// independently of the visible contact list.
	if ( contacts >= 32 + 16 ) {
		return;
	}
	doc.SetStateString( va( "contact%d.icon", contacts ), idStr( "q4-decl/" ) + icon );
	doc.SetStateFloat( va( "contact%d.x", contacts ), -distance * ( delta * axes[ 1 ] ) );
	doc.SetStateFloat( va( "contact%d.y", contacts ), -distance * ( delta * axes[ 0 ] ) );
	doc.SetStateFloat( va( "contact%d.size", contacts ), size );
	for ( int i = 0; i < 4; ++i ) {
		doc.SetStateFloat( va( "contact%d.%c", contacts, "rgba"[ i ] ), color[ i ] );
	}
	++contacts;
}

static idStr RadarMaterialJK3MP( const char *path ) {
	idStr icon = path;
	icon.ToLower( );
	icon.StripFileExtension( );
	if ( !icon.StripLeadingOnce( "gfx/menus/radar/" ) && !icon.StripLeadingOnce( "gfx/mp/siegeicons/" ) ) {
		return "";
	}
	return "jk3/hud/radar/" + icon;
}

struct asteroidSampleJK3MP_t {
	const jkxPeriodicMover &rock;
	idVec3					origin;
	idVec3					velocity;
	float					radius;

	float operator( )( int elapsed ) const {
		const idVec3 predicted = origin + velocity * MS2SEC( elapsed );
		const int	 time	   = gameLocal.time + Min( elapsed, idMath::INT_MAX - Max( gameLocal.time, 0 ) );
		return ( predicted - rock.RadarOriginJK3MP( time ) ).Length( ) - radius;
	}
};

static bool AsteroidRadarJK3MP( const jkxPeriodicMover &rock, const jkxMount &ride, idPlayer &view, float radius,
								float distance, const idVec3 &direction, idVec4 &color ) {
	if ( !jkx::AsteroidInRangeJK3MP( distance, radius ) ) {
		return false;
	}
	const float surface = Max( distance - radius, 0.0f );
	// Raven projects the vehicle straight ahead at its commanded speed,
	// independently of lateral drift and the player's camera heading.
	const asteroidSampleJK3MP_t sample = { rock, RadarVehicleOriginJK3MP( ride ), ride.GetAxis( )[ 0 ] * ride.Speed( ),
										   radius };
	if ( !jkx::AsteroidDangerJK3MP( surface, sample ) ) {
		return false;
	}
	const int	interval = jkx::AsteroidAlarmJK3MP( surface );
	const float shade	 = interval == 1000 ? 0.7f : interval == 400 ? 0.85f : 1.0f;
	color.Set( shade, shade, shade, 1 );
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->IsType( jkxMultiplayerPlayer::Type ) && view.GetRenderView( ) ) {
		int &deadline = static_cast<jkxMultiplayerPlayer *>( local )->impactSoundDebounceTime;
		if ( deadline < gameLocal.time ) {
			deadline = gameLocal.time + Min( interval, idMath::INT_MAX - Max( gameLocal.time, 0 ) );
			const idVec3 point =
				view.GetRenderView( )->vieworg + direction * ( 500.0f * ( surface / jkx::asteroidRangeJK3MP ) );
			jkx::SoundAtSpot( point, declManager->FindSound( "jk3/vehicles/common/impactalarm", false ) );
		}
	}
	return true;
}

static float MissileRadarSizeJK3MP( idPlayer &view, const idVec3 &direction, float distance ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || !local->IsType( jkxMultiplayerPlayer::Type ) || !view.GetRenderView( ) ) {
		return 3;
	}
	int							  &deadline = static_cast<jkxMultiplayerPlayer *>( local )->radarLockSoundDebounceTime;
	const jkx::missileAlarmJK3MP_t alarm	= jkx::MissileAlarmJK3MP( true, deadline, gameLocal.time, distance );
	if ( !alarm.sound ) {
		return 3;
	}
	deadline = gameLocal.time + Min( alarm.delay, idMath::INT_MAX - Max( gameLocal.time, 0 ) );
	const idVec3 point =
		view.GetRenderView( )->vieworg + direction * ( 500.0f * Min( distance / jkx::missileRangeJK3MP, 1.0f ) );
	jkx::SoundAtSpot( point, declManager->FindSound( va( "jk3/vehicles/common/lockalarm%d", alarm.sound ), false ) );
	return 3.0f * alarm.sound;
}

static float DrawSiegeRadarJK3MP( idPlayer &view, float scale, float top, bool covered ) {
	const bool teams = gameLocal.IsTeamGame( );
	if ( !cg_drawRadar.GetBool( ) || view.spectating || view.health <= 0 ||
		 ( !teams && !view.GetVehicleController( ).GetVehicle( ) ) ) {
		return 0;
	}
	const char		 *background = "jk3/hud/radar/radar";
	const idMaterial *arrow		 = declManager->FindMaterial( "jk3/hud/radar/arrow_w", false );
	if ( !arrow || !declManager->FindMaterial( background, false ) ) {
		return 0;
	}
	const float		 configured = gameLocal.world ? gameLocal.world->spawnArgs.GetFloat( "radarrange" ) : 0;
	const float		 range		= configured != 0 ? configured : 2500;
	const idMat3	 axes		= idAngles( 0, view.viewAngles.yaw, 0 ).ToMat3( );
	const idVec3	 origin		= jkx::OutcastActorOrigin( view );
	const bool		 siege		= jkx::SiegeJK3MP( );
	// Impact and missile alerts still use the snapshot while scores cover the radar.
	idUserInterface *doc		= covered ? nullptr : jkx::StatusDocument( jkx::STATUS_RADAR );
	int				 contacts	= 0;
	int				 mates		= 0;
	const rvVehicle *ride		= view.GetVehicleController( ).GetVehicle( );
	const jkxMount	*mountView	= ride && ride->IsType( jkxMount::Type ) ? static_cast<const jkxMount *>( ride ) : NULL;
	// CG_DrawRadar reverses the sorted snapshot. The first dangerous rock
	// owns the shared impact alarm, and players cover objective icons.
	for ( int i = ENTITYNUM_MAX_NORMAL - 1; i >= MAX_CLIENTS; --i ) {
		idEntity *ent = gameLocal.entities[ i ];
		if ( !ent || ent->GetInstance( ) != view.GetInstance( ) || ent->fl.networkStale ) {
			continue;
		}
		idVec4	   color = colorWhite;
		idStr	   icon;
		const bool vehicle	= ent->IsType( jkxMount::Type );
		const bool missile	= ent->IsType( idProjectile::Type );
		bool	   targeted = false;
		if ( mountView && ent->IsType( jkxPeriodicMover::Type ) ) {
			const jkxPeriodicMover &rock   = *static_cast<const jkxPeriodicMover *>( ent );
			const float				radius = rock.RadarRadiusJK3MP( );
			if ( radius > 0 ) {
				idVec3 delta	   = rock.RadarOriginJK3MP( gameLocal.time ) - origin;
				delta.z			   = 0;
				const float actual = delta.Normalize( );
				if ( AsteroidRadarJK3MP( rock, *mountView, view, radius, actual, delta, color ) ) {
					const float size	 = jkx::AsteroidIconJK3MP( radius );
					const float distance = Min( actual / jkx::asteroidRangeJK3MP, 1.0f ) * 60.0f;
					if ( doc ) {
						BindRadarContactJK3MP( *doc, contacts, "jk3/hud/radar/asteroid", color, distance, delta, axes,
											   size );
					}
				}
			}
			continue;
		}
		if ( vehicle ) {
			const jkxMount &mount = *static_cast<const jkxMount *>( ent );
			if ( mount.IsHidden( ) || mount.Speed( ) <= 0 ) {
				continue;
			}
			icon  = RadarMaterialJK3MP( mount.spawnArgs.GetString( "veh_radarIcon" ) );
			color = RadarVehicleColorJK3MP( view, mount );
		} else if ( missile ) {
			const idProjectile	 &shot = *static_cast<const idProjectile *>( ent );
			idEntityPtr<jkxMount> owner;
			if ( !shot.OnRadarJK3MP( ) || !owner.SetSpawnId( shot.radarVehicleJK3MP ) ) {
				continue;
			}
			const jkxMount *source = owner.GetEntity( );
			if ( !source || source->fl.networkStale || source->GetInstance( ) != view.GetInstance( ) ) {
				continue;
			}
			color	 = RadarVehicleColorJK3MP( view, *source );
			icon	 = "jk3/hud/radar/rocket";
			targeted = mountView && shot.radarTargetJK3MP == gameLocal.GetSpawnId( mountView );
		} else if ( siege && ent->IsType( jkxSiegeTarget::Type ) ) {
			const jkxSiegeTarget &goal = *static_cast<const jkxSiegeTarget *>( ent );
			if ( !goal.OnRadar( ) ) {
				continue;
			}
			icon = RadarMaterialJK3MP( goal.spawnArgs.GetString( "radar_icon" ) );
			if ( icon.IsEmpty( ) ) {
				icon		   = "jk3/hud/radar/goalitem";
				const int side = goal.spawnArgs.GetInt( "side" );
				if ( side ) {
					color = ( side == 1 ? TEAM_MARINE : TEAM_STROGG ) == view.team ? colorRed : colorGreen;
				}
			}
		} else if ( siege && ent->IsType( jkxSiegeItem::Type ) ) {
			const jkxSiegeItem &item = *static_cast<const jkxSiegeItem *>( ent );
			if ( !item.OnRadar( ) ) {
				continue;
			}
			icon = item.spawnArgs.GetString( "icon" );
			if ( icon.IsEmpty( ) ) {
				icon = item.spawnArgs.GetString( "mtr_goalitem", "jk3/hud/radar/goalitem" );
			}
			if ( item.Pulsing( ) ) {
				color.w = SiegeRadarAlphaJK3MP( gameLocal.time );
			}
		} else {
			continue;
		}
		if ( icon.IsEmpty( ) || !declManager->FindMaterial( icon, false ) ) {
			continue;
		}
		idVec3		delta	 = ( vehicle ? RadarVehicleOriginJK3MP( *static_cast<const jkxMount *>( ent ) )
										 : ent->GetPhysics( )->GetOrigin( ) ) -
							   origin;
		const float height	 = jkx::RadarScaleJK3MP( delta.z, false, vehicle );
		delta.z				 = 0;
		const float actual	 = delta.Normalize( );
		const float base	 = targeted ? MissileRadarSizeJK3MP( view, delta, actual ) : missile ? 3.0f : 9.0f;
		const float size	 = base * height;
		const float distance = jkx::RadarDistanceJK3MP( actual, range, true );
		if ( doc ) {
			BindRadarContactJK3MP( *doc, contacts, icon, color, distance, delta, axes, size );
		}
	}
	if ( !doc ) {
		return 0;
	}
	for ( int i = Min( gameLocal.numClients, MAX_CLIENTS ) - 1; teams && i >= 0; --i ) {
		idEntity *ent = gameLocal.entities[ i ];
		if ( !ent || ent == &view || ent->fl.networkStale || ent->GetInstance( ) != view.GetInstance( ) ||
			 !ent->IsType( idPlayer::Type ) ) {
			continue;
		}
		const idPlayer &mate = *static_cast<const idPlayer *>( ent );
		if ( mate.spectating || mate.team != view.team || mate.IsHidden( ) ) {
			continue;
		}
		idVec3		delta	 = jkx::OutcastActorOrigin( mate ) - origin;
		const float height	 = jkx::RadarScaleJK3MP( delta.z, true, false );
		delta.z				 = 0;
		const float distance = jkx::RadarDistanceJK3MP( delta.Normalize( ), range, false );
		if ( distance < 0 ) {
			continue;
		}
		const float pulse = jkx::RadarVoiceJK3MP( mate.spawnArgs.GetInt( "vChatTime" ), gameLocal.time );
		doc->SetStateFloat( va( "mate%d.x", mates ), -distance * ( delta * axes[ 1 ] ) );
		doc->SetStateFloat( va( "mate%d.y", mates ), -distance * ( delta * axes[ 0 ] ) );
		doc->SetStateFloat( va( "mate%d.height", mates ), height );
		doc->SetStateFloat( va( "mate%d.pulse", mates ), pulse );
		doc->SetStateFloat( va( "mate%d.yaw", mates ), view.viewAngles.yaw - mate.viewAngles.yaw );
		++mates;
	}
	doc->SetStateInt( "contacts", contacts );
	doc->SetStateInt( "mates", mates );
	doc->SetStateFloat( "radarTop", top / scale );
	PresentRadarJK3MP( *doc, false );
	return top + 120 * scale;
}
