// Copyright (C) 2026 JKX
#pragma once
#include "Speech.h"
#include "../gamesys/Face.h"

namespace jkx {
// CG_AddHeadBob samples the voice independently of facial animation.
// A masked humanoid can nod even if its model has no animated mouth.
inline bool AddHeadBobSP( idActor &actor, idAngles &look ) {
	idDict		   &args	= actor.spawnArgs;
	const int		index	= actor.GetSoundEmitter( );
	idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	const bool		playing = emitter && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE );
	if ( !playing && !args.FindKey( "headBobAngles" ) ) {
		return false;
	}
	float peak = 0.0f;
	if ( playing ) {
		emitter->AmplitudeHistory( SND_CHANNEL_VOICE, &peak, 1 );
	}
	const int volume = SpeechVolumeSP( playing, FaceTalkLevel( peak ) );
	const int rise	 = volume - args.GetInt( "lastVoiceVolume" );
	idAngles  angles = args.GetAngles( "headBobAngles", "0 0 0" );
	if ( !volume && idVec3( angles.pitch, angles.yaw, angles.roll ).LengthSqr( ) < 1.0f ) {
		args.Delete( "lastVoiceVolume" );
		args.Delete( "headBobAngles" );
		args.Delete( "targetHeadBobAngles" );
		return false;
	}
	idAngles target = args.GetAngles( "targetHeadBobAngles", "0 0 0" );
	// Keep cosmetic draws off the combat stream and preserve them in saves.
	idRandom random( args.GetInt( "headBobSeed", "-1" ) );
	if ( !args.FindKey( "headBobSeed" ) ) {
		random.SetSeed( gameLocal.time ^ actor.entityNumber );
	}
	for ( int i = 0; i < 3; ++i ) {
		target[ i ] = SpeechTargetSP( target[ i ], volume, rise, rise > 2 ? random.CRandomFloat( ) : 0.0f );
		angles[ i ] = SpeechStepSP( angles[ i ], target[ i ], gameLocal.msec );
		look[ i ]	= idMath::AngleNormalize180( look[ i ] + angles[ i ] );
	}
	if ( rise > 2 ) {
		args.SetInt( "headBobSeed", random.GetSeed( ) );
	}
	args.SetInt( "lastVoiceVolume", volume );
	args.SetAngles( "targetHeadBobAngles", target );
	args.SetAngles( "headBobAngles", angles );
	return true;
}
} // namespace jkx
