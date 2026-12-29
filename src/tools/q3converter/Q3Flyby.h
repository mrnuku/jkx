// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"
#include "Q3Roff.h"

namespace q3converter {
// Each tube has four lines with one flare apiece. The later charge
// levels add an independently rotating flare at the center.
constexpr bool RunnerTubeStage( int count, int index, bool line ) {
	return ( count == 8 || count == 9 ) && index >= 0 && index < count && line == ( index < 8 && !( index & 1 ) );
}

// A flesh burst calls one graph. The directed spark explosion calls
// one or two smoke graphs and independently selects each child.
constexpr bool RunnerSparkCount( float low, float high, int children ) {
	return low == 1 && high == children && ( children == 1 || children == 2 );
}

// Each SEG_EFFECT can schedule two independent random calls. Even bursts
// have fixed deadlines instead, so emit one segment per scheduled birth.
constexpr int RunnerCallSegments( float low, float high, bool even ) {
	if ( !even ) {
		return low >= 0 && low <= 2 && high >= 0 && high <= 2 ? 1 : 0;
	}
	return low == high && low >= 1 && low <= 32 && int( low ) == low ? int( low ) : 0;
}

// CFxScheduler distributes across the delay span starting at zero.
constexpr float RunnerCallDelay( float low, float high, int index, int count ) {
	return index * ( ( high < low ? low - high : high - low ) / count );
}

// The number of FxRunner calls and the number of child choices are
// independent. Saber blocks roll two calls to the same smoke graph,
// whereas Academy's scenery hit chooses one of two smoke graphs.
constexpr bool SaberRunnerCount( float low, float high, int children, bool block, bool cut ) {
	return low == 1 && high == ( block ? 2 : 1 ) && children == ( cut ? 2 : 1 ) && !( block && cut );
}

// Ion and huge explosions both start and end on the same pair of
// sequences. Ion drops the second glow and adds a separate sound.
constexpr bool RunnerBlastStage( bool smallBlast, bool ion, int index, bool light, bool shake, bool sound,
								 bool decal ) {
	if ( index < 0 || index >= ( smallBlast ? 6 : 9 ) || ( smallBlast && ion ) ) {
		return false;
	}
	const int flash = smallBlast || ion ? 2 : 3;
	return light == ( index == flash ) && shake == ( index == flash + 2 ) &&
		   sound == ( !smallBlast && ( index == 6 || ( ion && index == 5 ) ) ) &&
		   decal == ( !smallBlast && index == 7 );
}

constexpr bool RunnerMineStage( int index, bool light, bool shake, bool sound, bool tail, bool physics, bool decal,
								bool shaderTime ) {
	return index >= 0 && index < 9 && light == ( index == 1 ) && shake == ( index == 2 ) && sound == ( index == 3 ) &&
		   tail == ( index == 5 ) && physics == ( index == 2 || index == 6 ) && decal == ( index == 7 ) &&
		   shaderTime == ( index == 8 );
}

// A sheet occupies seven images. Both explosion graphs select the
// first declared material at slot zero, but ships reverse Wedge's order.
constexpr bool RunnerRocketSheet( int slot, bool rocketFirst ) {
	return slot >= 0 && slot < 14 && ( slot < 7 ) == rocketFirst;
}

constexpr bool RunnerDripShape( bool steam, int index, bool sound, bool tail, bool oriented, bool physics ) {
	return index >= 0 && index < ( steam ? 2 : 3 ) && sound == ( !steam && index == 1 ) &&
		   tail == ( steam && index == 1 ) && oriented == ( index == 2 ) && physics == ( !steam && index == 0 );
}

// Thruster spray redirects velocity around its cylinder. The outer
// water wake only offsets the origin and retains the impact normal.
constexpr bool RunnerSplashShape( int count, int index, bool oriented, bool cylinder, bool radial ) {
	if ( index < 0 || index >= count || ( count != 1 && count != 2 && count != 4 ) ) {
		return false;
	}
	return oriented == ( index % 2 != 0 ) && cylinder == ( count == 1 || index == 3 ) && radial == ( count == 1 );
}

// shaders/explosions.shader holds exp1a_6 four times. Frame 7 switches
// to rocketa_8, shared by the Academy probe and the Outcast meteor.
constexpr int RunnerAlphaSheetSlot( int frame ) {
	return frame < 0 || frame > 7 ? -1 : frame < 3 ? frame : frame == 7 ? 4 : 3;
}

enum flybyKind_t {
	FLYBY_NONE,
	FLYBY_FIGHTER,
	FLYBY_BOMBER,
	FLYBY_ESCORT
};

// ravenEmitter uses a fixed native trace cube. Reject asymmetric or
// randomized boxes instead of silently tracing a different volume.
constexpr bool RunnerTraceCube( const float ( &mins )[ 6 ], const float ( &maxs )[ 6 ] ) {
	const float half = maxs[ 0 ];
	for ( int i = 0; i < 6; ++i ) {
		if ( mins[ i ] != -half || maxs[ i ] != half ) {
			return false;
		}
	}
	return half > 0 && half <= 128;
}

// FxScheduler transforms velocity and acceleration independently. The
// combined world-motion domain can represent absoluteVel alone only
// when the relative acceleration is zero. Gravity is applied separately.
constexpr bool RunnerWorldVelocity( bool absoluteAccel, const float ( &acceleration )[ 6 ] ) {
	if ( !absoluteAccel ) {
		for ( float value : acceleration ) {
			if ( value != 0 ) {
				return false;
			}
		}
	}
	return true;
}

// One sound slot can represent a silent or audible pulse. Repeated
// simultaneous voices require independent channels.
constexpr bool RunnerSoundPulse( float low, float high ) {
	return low >= 0 && low <= 1 && high >= 0 && high <= 1;
}

// Two simultaneous CHAN_AUTO plays require two BSE sound segments and two
// shader identities. The mixer rejects a second start of the same shader
// on one emitter in the same frame, even on a different channel.
constexpr int RunnerSoundVoices( float low, float high ) {
	return RunnerSoundPulse( low, high ) ? 1 : low == 2 && high == 2 ? 2 : 0;
}

// FxScheduler's evenDistribution uses the delay span without the start
// offset, and truncates to integer milliseconds.
constexpr int RunnerVoiceDelay( float low, float high, int voice, int voices ) {
	return static_cast<int>( ( high < low ? low - high : high - low ) * voice / voices );
}

// A ranged delay belongs to the individual voice. Only evenDistribution
// resolves it at conversion time, since its offset depends on the voice index.
struct runnerVoiceRange_t {
	float low;
	float high;
};

constexpr runnerVoiceRange_t RunnerVoiceRange( float low, float high, bool even, int voice, int voices ) {
	if ( !even ) {
		return { low, high };
	}
	const float delay = voices > 0 ? float( RunnerVoiceDelay( low, high, voice, voices ) ) : 0.0f;
	return { delay, delay };
}

// snd_dma's SOUND_FULLVOLUME changes in Outcast MP. Only the two
// campaign schedulers dispatch FX_SND_LESS_ATTENUATION.
constexpr int RunnerFullVolume( bool academy, bool multiplayer, bool less ) {
	if ( multiplayer ) {
		return academy ? 256 : 80;
	}
	return less ? ( academy ? 5 : 8 ) * 256 : 256;
}

// S_AddLoopSounds spatializes each source before merging samples.
// Preserve the SOUND_ATTENUATE endpoints in Q4 world units. The native
// mixer still owns occlusion, panning and the curve between the endpoints.
constexpr int RavenSilentDistance( int full ) {
	return full + 1250;
}

inline idStr RavenSoundRange( bool academy, bool multiplayer, bool less = false, bool loop = false ) {
	const int full = RunnerFullVolume( academy, multiplayer, less );
	char	  text[ 96 ];
	idStr::snPrintf( text, sizeof( text ), "%sminDistance %d\nmaxDistance %d\n", loop ? "looping\n" : "", full,
					 RavenSilentDistance( full ) );
	return text;
}

inline idStr RavenLoopSound( bool academy, bool multiplayer, bool less = false ) {
	return RavenSoundRange( academy, multiplayer, less, true );
}

inline bool FighterTrain( const entityView_t &entities, int i ) {
	// SP_func_train installs the fighter as modelindex2 on the TIE flag,
	// independently of the model2 string. The train still owns the route.
	const entityString_t *type = entities.Find( i, "classname" );
	bool				  found;
	float				  flags = 0;
	return type && entities.Equal( *type, "func_train" ) && entities.Scalar( i, "spawnflags", flags, found ) && found &&
		   flags >= 0 && flags < 2147483648.0f && ( int( flags ) & 2048 );
}

inline flybyKind_t FlybyKind( const entityView_t &entities, int i, bool academy ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type || !entities.Equal( *type, "misc_model_breakable" ) ) {
		return FLYBY_NONE;
	}
	// Neither static displays, detention models nor func_train model2
	// attachments enter SP_misc_model_breakable's ship dispatch.
	const entityString_t *model = entities.Find( i, "model" );
	if ( model && entities.Equal( *model, "models/map_objects/ships/tie_fighter.md3" ) ) {
		return FLYBY_FIGHTER;
	}
	// The escort shares the east and west ROFFs but never enters
	// TieFighterThink. Keep unrelated displays and destructible props
	// with their original breakable owner.
	if ( !academy && model && entities.Equal( *model, "models/map_objects/ships/x_wing.md3" ) ) {
		const entityString_t *alias = entities.Find( i, "script_targetname" );
		bool				  found;
		float				  health = 0;
		float				  flags	 = 0;
		if ( alias && entities.Equal( *alias, "x_wing2" ) && entities.Scalar( i, "health", health, found ) &&
			 health == 0 && entities.Scalar( i, "spawnflags", flags, found ) && flags == 0 ) {
			return FLYBY_ESCORT;
		}
	}
	return academy && model && entities.Equal( *model, "models/map_objects/ships/tie_bomber.md3" ) ? FLYBY_BOMBER
																								   : FLYBY_NONE;
}

inline bool FlightReceiver( const entityView_t &entities, int i, bool academy, flybyKind_t kind,
							const flightBinding_t &flight ) {
	const entityString_t *alias = entities.Find( i, "script_targetname" );
	return alias && kind != FLYBY_NONE && academy == flight.academy && ( kind == FLYBY_BOMBER ) == flight.bomber &&
		   ( kind == FLYBY_ESCORT ) == flight.escort && entities.Equal( *alias, flight.alias );
}
}
