// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "AmbientSet.h"
#include "../OutcastRandom.h"

namespace {
// Keep the level score on SND_CHANNEL_AMBIENT. These four channels belong
// to the listener's two general sets, even in a separate duel instance.
constexpr int AMBIENT_LOOP = SND_CHANNEL_CUSTOM + 1;
constexpr int AMBIENT_WAVE = AMBIENT_LOOP + 2;

struct generalDraw_t {
	idRandom &random;

	int operator( )( int low, int high ) {
		return low + jk2::RandomInteger( random, high - low + 1 );
	}
};

void SetAmbientVolume( idSoundEmitter &emitter, int channel, int volume ) {
	soundShaderParms_t parms = { };
	parms.volume			 = volume / 255.0f;
	emitter.ModifySound( channel, &parms );
}

void PlayAmbientSample( idSoundEmitter &emitter, int channel, const char *shader, int volume, bool loop ) {
	if ( !*shader || volume <= 0 ) {
		return;
	}
	const idSoundShader *sound = declManager->FindSound( shader, false );
	if ( !sound ) {
		return;
	}
	int flags = SSF_GLOBAL | SSF_NO_OCCLUSION;
	if ( gameLocal.isMultiplayer ) {
		flags |= SSF_MP_AMBIENT;
	}
	if ( loop ) {
		flags |= SSF_LOOPING;
	}
	emitter.StartSound( sound, channel, 0.0f, flags );
	SetAmbientVolume( emitter, channel, volume );
}
}

void jkxAmbientSet::track_t::Load( const idDict &args, const char *set ) {
	name				 = set;
	volume				 = -1;
	const idStr prefix	 = idStr( "ambient_" ) + name + "_";
	loop				 = args.GetString( prefix + "loop" );
	settings.count		 = jkx::LocalSetCount( args.GetInt( prefix + "count" ) );
	settings.timeStart	 = idMath::ClampInt( 0, 600, args.GetInt( prefix + "timeStart", "10" ) );
	settings.timeEnd	 = idMath::ClampInt( 0, 600, args.GetInt( prefix + "timeEnd", "25" ) );
	settings.volumeStart = idMath::ClampInt( 0, 255, args.GetInt( prefix + "volumeStart", "255" ) );
	settings.volumeEnd	 = idMath::ClampInt( 0, 255, args.GetInt( prefix + "volumeEnd", "255" ) );
}

void jkxAmbientSet::Present( idWorldspawn &world, idSoundEmitter &emitter, int slot, bool old, idRandom &random ) {
	track_t	 &track	  = tracks[ slot ];
	const int level	  = jkx::AmbientFadeVolume( gameLocal.time - fadeTime, old );
	const int channel = AMBIENT_LOOP + slot;
	if ( old && !level ) {
		emitter.StopSound( channel );
		track.name.Clear( );
		if ( !gameLocal.isMultiplayer ) {
			world.spawnArgs.Delete( "generalPrevious" );
		}
		return;
	}
	if ( !track.loop.IsEmpty( ) && level > 0 ) {
		// Native savegames restore live channels, but StopAllSounds can
		// leave the same emitter allocated with no playing loop.
		if ( !emitter.CurrentlyPlaying( channel ) ) {
			PlayAmbientSample( emitter, channel, track.loop, level, true );
		} else if ( track.volume != level ) {
			SetAmbientVolume( emitter, channel, level );
		}
	}
	track.volume = level;

	// AS_PlayAmbientSet keeps two timestamps by role, not by set name.
	// Changing the selection never swaps or resets those subwave clocks.
	const int					 role = old ? 1 : 0;
	generalDraw_t				 draw = { random };
	const jkx::localSoundFrame_t frame =
		jkx::PlayAmbientSet( track.settings, level, gameLocal.time, lastTime[ role ], draw );
	if ( frame.wave >= 0 ) {
		const char *sample = world.spawnArgs.GetString( va( "ambient_%s_wave%d", track.name.c_str( ), frame.wave ) );
		PlayAmbientSample( emitter, AMBIENT_WAVE + slot, sample, frame.waveVolume, false );
	}
	if ( lastTime[ role ] != frame.lastTime ) {
		lastTime[ role ] = frame.lastTime;
		if ( !gameLocal.isMultiplayer ) {
			world.spawnArgs.SetInt( old ? "generalPreviousTime" : "generalCurrentTime", frame.lastTime );
		}
	}
}

void jkxAmbientSet::Update( idWorldspawn &world, const char *name ) {
	if ( !gameLocal.isNewFrame || lastUpdate == gameLocal.time || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 ( gameLocal.isMultiplayer &&
		   ( gameLocal.gameTitle != jkx::GAME_JK3 || ( !gameLocal.isClient && !gameLocal.isListenServer ) ) ) ) {
		return;
	}
	lastUpdate				= gameLocal.time;
	idDict		   &args	= world.spawnArgs;
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, world.GetSoundEmitter( ) );
	if ( !name || !*name || !args.FindKey( va( "ambient_%s_count", name ) ) ) {
		// An unresolved name produces no loops this frame. Do not select
		// another ambient set in its place or advance the old clocks.
		if ( emitter ) {
			for ( int i = 0; i < 2; ++i ) {
				if ( emitter->CurrentlyPlaying( AMBIENT_LOOP + i ) ) {
					emitter->StopSound( AMBIENT_LOOP + i );
				}
			}
		}
		return;
	}
	if ( !emitter ) {
		world.refSound.referenceSoundHandle = soundSystem->AllocSoundEmitter( SOUNDWORLD_GAME );
		emitter								= soundSystem->EmitterForIndex( SOUNDWORLD_GAME, world.GetSoundEmitter( ) );
		if ( !emitter ) {
			return;
		}
	}
	if ( !initialized ) {
		initialized = true;
		if ( !gameLocal.isMultiplayer && args.FindKey( "generalCurrent" ) ) {
			primary		  = args.GetBool( "generalSlot" ) ? 1 : 0;
			fadeTime	  = args.GetInt( "generalFadeTime" );
			lastTime[ 0 ] = args.GetInt( "generalCurrentTime" );
			lastTime[ 1 ] = args.GetInt( "generalPreviousTime" );
			tracks[ primary ].Load( args, args.GetString( "generalCurrent" ) );
			tracks[ 1 - primary ].Load( args, args.GetString( "generalPrevious" ) );
		}
	}
	if ( tracks[ primary ].name.Icmp( name ) ) {
		// A third set interrupts the outgoing fade. The previously current
		// set starts fading from full volume even if it had only just begun.
		primary = 1 - primary;
		emitter->StopSound( AMBIENT_LOOP + primary );
		tracks[ primary ].Load( args, name );
		fadeTime = gameLocal.time;
		if ( !gameLocal.isMultiplayer ) {
			args.Set( "generalCurrent", tracks[ primary ].name );
			args.Set( "generalPrevious", tracks[ 1 - primary ].name );
			args.SetBool( "generalSlot", primary != 0 );
			args.SetInt( "generalFadeTime", fadeTime );
		}
	}
	// Derive the presentation stream from simulation time so a restored
	// frame makes the same choices without consuming gameplay randomness.
	idRandom random( gameLocal.time );
	random.RandomInt( );
	Present( world, *emitter, primary, false, random );
	if ( !tracks[ 1 - primary ].name.IsEmpty( ) ) {
		Present( world, *emitter, 1 - primary, true, random );
	}
}
