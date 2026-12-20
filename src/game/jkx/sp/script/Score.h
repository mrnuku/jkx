#pragma once

enum scoreState_t {
	SCORE_START,
	SCORE_EXPLORE,
	SCORE_ACTION,
	SCORE_TRANSITION,
	SCORE_SILENCE,
	SCORE_OVERRIDE,
	SCORE_DEATH,
	SCORE_DEAD_SILENCE
};

class jkxScore : public idEntity {
public:
	CLASS_PROTOTYPE( jkxScore );

	~jkxScore( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void SetCinematicCue( const char *cue, bool restart );
	static jkxScore *StartProfile( const idStr &profile );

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
	bool Play( const char *name, int duration, int offset );
	bool PlayLoop( const char *cue, int duration, int offset, scoreState_t nextState );
	bool HostileThreat( const idPlayer &player ) const;
	int PassedExit( const idDict &profile, const char *track ) const;
	void DynamicMusicUpdate( const idDict &profile, const idPlayer &player );
	void Publish( );
};

jkxScore *FindScore( );
