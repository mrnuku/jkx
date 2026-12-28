// Copyright (C) 2026 JKX
#pragma once

#include "ScorePolicy.h"

class jkxScore : public idEntity {
public:
	CLASS_PROTOTYPE( jkxScore );

	~jkxScore( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void SetCinematicCue( const char *cue, bool restart, bool literalTarget = false );
	static jkxScore *EnsureController( );
	static jkxScore *StartProfile( const idStr &profile );
	static void PlayMusic_f( const idCmdArgs &args );

private:
	scoreState_t	state		   = SCORE_START;
	int				nextCheck	   = 0;
	int				dmBeatTime	   = 0;
	int				phaseStart	   = 0;
	int				phaseOffset	   = 0;
	int				phaseDuration  = 0;
	int				finishTime	   = 0;
	int				entryOffset	   = 0;
	int				channel		   = 0;
	int				stopTimes[ 2 ] = { };
	bool			threat		   = false;
	bool			warnedBoss	   = false;
	idStr			destination;
	idStr			overrideCue;

	static s_channelType Channel( int index );
	void FadeCurrent( );
	bool Play( const char *name, int duration, int offset, bool fullVolume = false );
	bool PlayLoop( const char *cue, int duration, int offset, scoreState_t nextState );
	int ActionEntry( const idDict &profile );
	void UpdateScoreTail( const idDict &profile );
	bool HostileThreat( const idPlayer &player ) const;
	int PassedExit( const idDict &profile, const char *track ) const;
	void UpdateOverride( bool silence );
	void DynamicMusicUpdate( const idDict &profile, const idPlayer &player );
	void Publish( );
};

jkxScore *FindScore( );
