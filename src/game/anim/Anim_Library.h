// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_PlayerAnimEvents checks each current body part separately. Q4 disables
// ordinary commands on a synchronized copy, but that copy can still own the
// only upper or lower cue. Outgoing blends and prediction replay own neither.
struct frameCommandOwner_t {
	bool ordinary;
	bool upper;
	bool lower;
	bool footstep;
	bool sampledStart = false;

	constexpr bool Accepts( bool upperSound, bool lowerSound, bool step = false, bool hiddenActor = false ) const {
		if ( hiddenActor && ( upperSound || lowerSound ) ) {
			return false;
		}
		return upperSound ? upper : lowerSound ? lower : step ? footstep : ordinary;
	}
};

// At low gait rates several ticks can truncate to the same zero millisecond.
// CGG2_AnimEvents samples a changed frame only. A real loop through zero is
// still a new sample and must not be confused with the start of a clip.
constexpr bool RepeatedNpcStart( int previous, int start, int previousAnimTime ) {
	return previous > start && previousAnimTime == 0;
}

// Among JK actors, both Academy clients sample LOWEREVENTS for NPCs too.
// Outcast SP retains its native animation command ownership.
constexpr bool LowerFrameSteps( bool multiplayer, bool academy, bool player, bool npc ) {
	return ( multiplayer && player ) || ( academy && ( !multiplayer || npc ) );
}

constexpr frameCommandOwner_t FrameCommandOwner( bool ordinary, bool current, bool torso, bool legs,
												 bool lowerSteps = false, bool fading = false ) {
	// CG_RunLerpFrame and CG_PlayerAnimEvents sample the current legs. An
	// outgoing gait can still be audible after the player has stopped if
	// the blend uses Q4's ordinary command permission.
	const bool step = lowerSteps ? current && legs && !fading : ordinary;
	return { ordinary, current && torso, current && legs, step };
}

// CG_PlayerAnimSounds (Outcast) and CG_PlayerAnimEvents (Academy) recover
// missed cues only near a sampled frame. On wrap Raven checks the outgoing
// tail and the exact new frame. Converted clips already run in playback
// order, including reversed source ranges. A native -1 starts a fresh clip.
constexpr bool AnimationCueFrame( int from, int to, int key, bool looping ) {
	if ( from < 0 || key == to ) {
		return true;
	}
	if ( key <= from || ( to <= from && ( !looping || from - to <= 1 ) ) || ( to > from && key > to ) ) {
		return false;
	}
	return key - from <= 3 || ( to > key && to - key <= 3 );
}

// CG_PlayerAnimEvent supplies a fixed direction when an Academy event
// has no bolt. Client prediction replays must not spawn a second effect.
constexpr int CreatureEffectAxis( bool multiplayer, bool hasView, bool newFrame, bool hidden ) {
	return !hasView || !newFrame || hidden ? -1 : multiplayer ? 1 : 2;
}

// Only actor-resolved AEV_SOUNDCHAN commands emitted by the Academy importer.
// Zero is always, not never. Leave unrelated native snd_ keys alone.
inline int AnimationVoiceChance( const idStr *key ) {
	if ( key && !key->IcmpPrefix( "snd_jk3frame_0_" ) ) {
		return 0;
	}
	return key && !key->IcmpPrefix( "snd_jk3frame_30_" ) ? 30 : -1;
}

// A terminal sound is legal only on converted frame channels. Voice keys
// resolve on the actor, while fixed impacts and motors use imported banks.
inline bool TerminalAnimationSound( const idStr *key, const char *shader ) {
	return AnimationVoiceChance( key ) >= 0 ||
		   ( shader && ( !idStr::Icmpn( shader, "jk3/anim/", 9 ) || !idStr::Icmpn( shader, "jk2/anim/", 9 ) ) );
}

constexpr bool AnimationVoiceAdmitted( int chance, int draw ) {
	return chance == 0 || draw < chance;
}

// Kyle's multiplayer model inherits the SP clip library. Only the campaign
// can use its animsounds.cfg cues. CG_PlayerAnimSounds also skips the local
// first-person body while the weapon and movement events remain independent.
constexpr bool OutcastFrameSoundEnabled( bool outcast, bool multiplayer, bool firstPerson ) {
	return outcast && !multiplayer && !firstPerson;
}

// CG_PlayerAnimSounds stops at the first matching sound even if its
// probability roll fails. Torso and legs are sampled independently.
struct outcastFrameSounds_t {
	bool upper = false;
	bool lower = false;

	bool Match( bool torso, int key, int sample, bool recover ) {
		bool &matched = torso ? upper : lower;
		if ( matched || ( !recover && key != sample ) ) {
			return false;
		}
		matched = true;
		return true;
	}

	// JK2 animsounds.cfg boots are entries in the same lower sound list
	// as clanks, even though conversion gives them a surface-aware command.
	bool Contact( int from, int to, int key, bool looping, bool recover ) {
		return AnimationCueFrame( from, to, key, looping ) && Match( false, key, to, recover );
	}
};

// A model can add frame commands to a library clip without replacing
// its timing. Raven freezes -1 clips and loops clips marked zero.
inline bool BindLibraryTiming( int numAnims, const char *path, const char *libraryPath, int loopFrames ) {
	return loopFrames >= -1 && numAnims == 1 && idStr::Cmp( path, libraryPath ) == 0;
}

// Model declarations are parsed before the .q3anims index. A candidate
// must still bind the exact library clip before the model can be used.
inline bool TerminalFootstepCandidate( const char *path, int numAnims, int count ) {
	return numAnims == 1 && count > 1 &&
		   ( !idStr::Icmpn( path, "models/jk3/anims/", 17 ) || !idStr::Icmpn( path, "models/jk2/anims/", 17 ) ||
			 !idStr::Icmpn( path, "models/jkx/anims/", 17 ) );
}

constexpr bool ValidTerminalCommands( int commands, int loopFrames ) {
	// SampleLibraryAnim plays the entire span for both frozen and looping
	// Raven clips. Only native MD5 (-2) reserves a duplicate loop frame.
	return commands == 0 || loopFrames >= -1;
}

// G_ParseAnimationFile and BG_ParseAnimationFile round the signed frame
// interval away from zero. The converter already reversed negative clips.
constexpr int LibraryFrameMsec( int fps ) {
	return ( 1000 + fps - 1 ) / fps;
}

inline bool ValidLibraryRange( int first, int count, int loop, int rate ) {
	return first >= 0 && count > 0 && count <= idMath::INT_MAX - first && loop >= -1 && loop <= count &&
		   rate >= -1000 && rate <= 1000 && rate != 0 &&
		   count <= idMath::INT_MAX / LibraryFrameMsec( rate < 0 ? -rate : rate );
}

// Raven PM_AnimLength counts the last frame's full interval. A held
// PM_SetAnimFinal pose reaches that frame one interval earlier.
inline int NominalLibraryLength( int count, int rate ) {
	if ( !ValidLibraryRange( 0, count, -1, rate ) ) {
		return 0;
	}
	return count * LibraryFrameMsec( rate < 0 ? -rate : rate );
}

constexpr bool MatchesLibraryClip( int count, int rate, int frames, int fps ) {
	return count == frames && ( rate == fps || rate == -fps );
}

// Ghoul2 receives the entire [first, first + count) span. A positive
// loopFrames selects the same override flag as zero, not a shorter range.
template<class Frame>
inline void SampleLibraryAnim( int time, int count, int fps, int loopFrames, int cycles, Frame &frame ) {
	const int frameMsec = LibraryFrameMsec( fps );
	const int elapsed	= time < 0 ? 0 : time;
	const int sample	= elapsed / frameMsec;
	frame.cycleCount	= 0;
	if ( count <= 1 || ( cycles == 1 && sample >= count - 1 ) || ( loopFrames == -1 && sample >= count - 1 ) ) {
		frame.frame1	= count > 0 ? count - 1 : 0;
		frame.frame2	= frame.frame1;
		frame.frontlerp = 1.0f;
		frame.backlerp	= 0.0f;
		return;
	}
	frame.frame1	= sample % count;
	frame.frame2	= ( frame.frame1 + 1 ) % count;
	frame.backlerp	= float( elapsed % frameMsec ) / frameMsec;
	frame.frontlerp = 1.0f - frame.backlerp;
}
} // namespace jkx
