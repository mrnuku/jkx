#include "../../../Game_local.h"
#include "../../entity/WeatherPolicy.h"
#include "Storm.h"

static int StormRandom( int minimum, int maximum ) {
	return jkx::StormRange( minimum, Max( maximum, minimum ), gameLocal.random.RandomInt( ) );
}

void idWorldspawn::StartStorms( ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3SP ) {
		return;
	}
	const idKeyValue *entry = NULL;
	while ( ( entry = spawnArgs.MatchPrefix( "weather_", entry ) ) != NULL ) {
		const char *suffix = entry->GetKey( ).c_str( ) + 8;
		if ( !idStr::IsNumeric( suffix ) ) {
			continue;
		}
		char name[ 64 ];
		int	 flags;
		int	 count;
		if ( sscanf( entry->GetValue( ), "%63s %d %d", name, &flags, &count ) != 3 ||
			 !jkx::WeatherClass( name, "fx_rain" ) ||
			 !jkx::WeatherPolicy( gameLocal.GameVariant( ), name, flags, count, 0, 1 ).lightning ) {
			continue;
		}
		// Native queued events save the due time, source index and pulse count.
		// Restore resumes that event rather than drawing a new startup delay.
		PostEventMS( &EV_RainThink, StormRandom( 4000, 8000 ), atoi( suffix ), Max( count, 0 ) );
	}
}

static void SetStormFog( idWorldspawn &world, int source, bool on ) {
	const char *name   = world.spawnArgs.GetString( "global_fog" );
	idEntity   *entity = *name ? gameLocal.FindEntity( name ) : NULL;
	if ( !entity || !entity->IsType( idLight::Type ) ) {
		return;
	}
	idLight *fog   = static_cast<idLight *>( entity );
	idVec3	 color = on ? world.spawnArgs.GetVector( va( "weather_%d_flashcolor", source ), "200 200 200" ) : vec3_zero;
	const char *original = "storm_saved_color";
	if ( color != vec3_zero ) {
		// R_SetTempGlobalFogColor remembers the first pre-flash color even
		// when consecutive 'on' frames or overlapping rain spawners repeat.
		if ( !world.spawnArgs.FindKey( original ) ) {
			idVec3 previous;
			fog->GetColor( previous );
			world.spawnArgs.Set( original, va( "%.9g %.9g %.9g", previous.x, previous.y, previous.z ) );
		}
		color *= 1.0f / 255.0f;
	} else if ( world.spawnArgs.GetVector( original, NULL, color ) ) {
		world.spawnArgs.Delete( original );
	} else {
		return;
	}
	fog->SetColor( color.x, color.y, color.z );
}

static void StormThunder( const idDict &args, idPlayer &player, const idVec3 &position, bool close ) {
	const char *key =
		close ? va( "snd_thunder_close%d", StormRandom( 1, 2 ) ) : va( "snd_thunder%d", StormRandom( 1, 4 ) );
	const char			*name  = args.GetString( key );
	const idSoundShader *sound = *name ? declManager->FindSound( name, false ) : NULL;
	if ( !sound ) {
		return;
	}
	if ( close ) {
		player.StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
	} else {
		idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
		if ( world ) {
			idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
			const soundShaderParms_t overrides = { };
			emitter->UpdateEmitter( position, 0, &overrides );
			emitter->StartSound( sound, SND_CHANNEL_ANY );
			emitter->Free( false );
		}
	}
}

static void StormLightning( idWorldspawn &world, const idVec3 &start, int source ) {
	// FxScheduler's org2fromTrace uses WORLD_SIZE, ignoring actors.
	const idVec3 down( 0, 0, -1 );
	trace_t		 trace = { };
	gameLocal.TracePoint( &world, trace, start, start + down * 131072.0f, CONTENTS_SOLID | CONTENTS_PROJECTILECLIP,
						  NULL );
	const idVec3 end = trace.fraction == 0 ? start : trace.endpos;
	// traceImpactFx runs even for the full-length trace. The effect's
	// own one-or-two count is presentation-only, outside the storm rolls.
	const idMat3 axis = trace.fraction < 1.0f && trace.c.normal != vec3_zero ? trace.c.normal.ToMat3( ) : mat3_identity;
	idRandom	 visual( gameLocal.time ^ source );
	const int	 count = 1 + ( visual.RandomFloat( ) >= 0.5f ? 1 : 0 );
	for ( int i = 0; i < count; ++i ) {
		gameLocal.PlayEffect( world.spawnArgs, "fx_lightning_impact", end, axis );
		gameLocal.PlayEffect( world.spawnArgs, "fx_huge_lightning", start, down.ToMat3( ), false, end );
	}
}

void idWorldspawn::Event_RainThink( int source, int count ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && count ) {
		const jkx::stormPulse_t pulse = jkx::StormPulse( --count );
		SetStormFog( *this, source, pulse.lit );
		const int delay = pulse.lit ? pulse.minimum : StormRandom( pulse.minimum, pulse.maximum );
		PostEventMS( &EV_RainThink, delay, source, count );
		return;
	}
	if ( player && jkx::PointOutside( player->GetPhysics( )->GetOrigin( ), weatherInitialized ) ) {
		const idVec3 origin	   = player->GetPhysics( )->GetOrigin( );
		idVec3		 direction = vec3_zero;
		direction.x			   = gameLocal.random.CRandomFloat( );
		direction.y			   = gameLocal.random.CRandomFloat( );
		const bool effect  = StormRandom( 1, spawnArgs.GetInt( va( "weather_%d_chanceeffect", source ), "4" ) ) == 1;
		const bool flicker = StormRandom( 1, spawnArgs.GetInt( va( "weather_%d_chanceflicker", source ), "2" ) ) == 1;
		const bool sound =
			effect || flicker || StormRandom( 1, spawnArgs.GetInt( va( "weather_%d_chancesound", source ), "3" ) ) == 1;
		if ( sound ) {
			StormThunder( spawnArgs, *player, origin + direction * 250.0f, effect );
		}
		if ( effect ) {
			idVec3 start = origin + direction * 400.0f;
			start.z += 600.0f + gameLocal.random.RandomFloat( ) * 400.0f;
			StormLightning( *this, start, source );
			// Raven's tentative strike delay is immediately overwritten by
			// the flicker decision, but consumes a random draw either way.
			StormRandom( 100, 200 );
		}
		if ( flicker ) {
			count = StormRandom( 1, 4 ) * 2;
			SetStormFog( *this, source, true );
			PostEventMS( &EV_RainThink, 50, source, count );
			return;
		}
	}
	const int delay = spawnArgs.GetInt( va( "weather_%d_flashdelay", source ), "12000" );
	PostEventMS( &EV_RainThink, StormRandom( 1000, delay ), source, count );
}
