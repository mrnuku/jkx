#include "../../hud/ClassicHud.h"
#include "../../weapon/SaberBlade.h"

static idCVar cg_drawRadar( "cg_drawRadar", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							"Show Academy Siege objective items on the radar" );

static float SiegeRadarAlphaJK3MP( int time ) {
	const float ramp = 0.9f * ( time % 200 ) / 200.0f;
	return ( time / 200 ) & 1 ? 0.1f + ramp : 1.0f - ramp;
}

static float DrawSiegeRadarJK3MP( const idPlayer &view, float scale ) {
	if ( !cg_drawRadar.GetBool( ) || view.spectating || view.health <= 0 || !jkx::SiegeJK3MP( ) ) {
		return 0;
	}
	const float	 radius	 = 60.0f;
	const float	 configured = gameLocal.world ? gameLocal.world->spawnArgs.GetFloat( "radarrange", "2500" ) : 2500.0f;
	// CG_SpawnCGameEntFromVars only overrides the default for nonzero
	// values. CG_DrawRadar divides by that range to project onto the disc.
	const float	 range	 = configured != 0.0f ? configured : 2500.0f;
	const float	 centerX = SCREEN_WIDTH - radius;
	const float	 centerY = 15.0f / scale + 12.0f + radius;
	const idMat3 axes	 = idAngles( 0, view.viewAngles.yaw, 0 ).ToMat3( );
	const idVec3 origin	 = jkx::OutcastActorOrigin( view );
	const char	*arrow	 = NULL;
	for ( idEntity *ent = gameLocal.spawnedEntities.Prev( ); ent; ent = ent->spawnNode.Prev( ) ) {
		if ( !ent->IsType( jkxSiegeItem::Type ) || ent->GetInstance( ) != view.GetInstance( ) ||
			 ent->fl.networkStale ) {
			continue;
		}
		const jkxSiegeItem &item = *static_cast<const jkxSiegeItem *>( ent );
		if ( !arrow ) {
			const char *background = item.spawnArgs.GetString( "mtr_radar" );
			const char *player	   = item.spawnArgs.GetString( "mtr_arrow_w" );
			if ( !*background || !*player || !declManager->FindMaterial( background, false ) ||
				 !declManager->FindMaterial( player, false ) ) {
				continue;
			}
			arrow = player;
			renderSystem->SetColor4( 1, 1, 1, 0.6f );
			jkxClassicHud::ClassicPic( centerX - radius, centerY - radius, 2 * radius, 2 * radius, background, false,
									   false, true );
		}
		if ( !item.OnRadar( ) ) {
			continue;
		}
		const char *icon = item.spawnArgs.GetString( "icon" );
		if ( !*icon ) {
			icon = item.spawnArgs.GetString( "mtr_goalitem" );
		}
		if ( !*icon || !declManager->FindMaterial( icon, false ) ) {
			continue;
		}
		// CG_DrawRadar pins distant objectives at 80% of the radius.
		// The four-pixel offset stays fixed even as altitude scales the icon.
		idVec3		delta	 = item.GetPhysics( )->GetOrigin( ) - origin;
		const float size	 = 9.0f * ( 1.0f + idMath::ClampFloat( -0.5f, 0.5f, delta.z / 1024.0f ) );
		delta.z				 = 0;
		const float distance = Min( delta.Normalize( ), range * 0.8f ) * radius / range;
		const float x		 = centerX - 4.0f - distance * ( delta * axes[ 1 ] );
		const float y		 = centerY - 4.0f - distance * ( delta * axes[ 0 ] );
		renderSystem->SetColor4( 1, 1, 1, item.Pulsing( ) ? SiegeRadarAlphaJK3MP( gameLocal.time ) : 1.0f );
		jkxClassicHud::ClassicPic( x, y, size, size, icon, false, false, true );
	}
	if ( !arrow ) {
		return 0;
	}
	renderSystem->SetColor( colorWhite );
	const float size = 16.0f * radius / 128.0f;
	jkxClassicHud::ClassicPic( centerX - size * 0.5f, centerY - size * 0.5f, size, size, arrow, false, false, true );
	return 2 * radius * scale;
}
