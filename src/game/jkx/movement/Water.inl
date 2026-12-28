// Copyright (C) 2026 JKX
#include "Water.h"

namespace jkx {
static void PlayWaterCue( idPlayer &player, gameVariant_t variant, waterCue_t cue, bool lava ) {
	const char *sound =
		va( "%s/movement/%s", player.GetGameTitle( ) == GAME_JK3 ? "jk3" : "jk2", WaterCue( cue, lava ) );
	if ( cue == waterCue_t::CLEAR ) {
		sound = player.spawnArgs.GetString( "snd_gasp", variant == gameVariant_t::JK2SP ? sound : "" );
	}
	if ( sound[ 0 ] ) {
		const idSoundShader *shader = declManager->FindSound( sound, false );
		if ( shader ) {
			player.StartSoundShader( shader, SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
}

static void PlayerWaterEvents( idPlayer &player, int before, int after, int contents, float yaw, bool ladder,
							   bool lowAir ) {
	const gameVariant_t variant = GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	const idPhysics	   *physics = player.GetPhysics( );
	const waterEvents_t events =
		WaterEvents( variant, before, after, ladder, physics->GetLinearVelocity( ).LengthSqr( ), lowAir );
	const bool lava		= variant == gameVariant_t::JK3SP && ( contents & CONTENTS_LAVA );
	const bool campaign = !gameLocal.isMultiplayer;
	idVec3	   origin	= physics->GetOrigin( );
	// Raven's movement origin sits 24 units above the bottom of the standing hull.
	origin.z += physics->GetBounds( )[ 0 ].z + 24.0f;
	if ( events.surface != waterCue_t::NONE ) {
		PlayWaterCue( player, variant, events.surface, lava );
		if ( campaign ) {
			AddAlertEvent( player, origin, 384.0f, alertLevel_t::SUSPICIOUS, alertType_t::SOUND );
			AddAlertEvent( player, origin, 512.0f, alertLevel_t::SUSPICIOUS, alertType_t::SIGHT );
		}
	}
	if ( events.impactSplash ) {
		trace_t	   trace;
		const bool outcast = variant == gameVariant_t::JK2SP;
		gameLocal.TracePoint( &player, trace, origin + idVec3( 0, 0, 10 ), origin - idVec3( 0, 0, 40 ),
							  outcast ? CONTENTS_WATER : MASK_WATER, &player );
		if ( trace.fraction < 1.0f ) {
			const char *effect = outcast ? "effects/jk2/movement/water_impact" : "effects/jk3/movement/water_impact";
			if ( !outcast && ( trace.c.contents & CONTENTS_LAVA ) ) {
				effect = "effects/jk3/movement/lava_splash";
			} else if ( !outcast && ( trace.c.contents & CONTENTS_SLIME ) ) {
				effect = "effects/jk3/movement/acid_splash";
			}
			const idMat3 facing = idAngles( 0, yaw, 0 ).ToMat3( );
			const idMat3 axis = campaign ? idMat3( facing[ 2 ], -facing[ 1 ], facing[ 0 ] ) : trace.c.normal.ToMat3( );
			gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, effect, false ), trace.endpos, axis, false,
								  vec3_origin, true );
		}
	}
	if ( events.head != waterCue_t::NONE ) {
		PlayWaterCue( player, variant, events.head, lava );
		if ( campaign ) {
			AddAlertEvent( player, origin, 256.0f, alertLevel_t::MINOR, alertType_t::SOUND );
			const alertLevel_t level =
				events.head == waterCue_t::UNDER ? alertLevel_t::MINOR : alertLevel_t::SUSPICIOUS;
			AddAlertEvent( player, origin, 384.0f, level, alertType_t::SIGHT );
		}
	}
}
}
