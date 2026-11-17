#pragma once

enum jkxScoreState_t {
	JKX_SCORE_START,
	JKX_SCORE_EXPLORE,
	JKX_SCORE_ACTION,
	JKX_SCORE_TRANSITION,
	JKX_SCORE_SILENCE,
	JKX_SCORE_OVERRIDE,
	JKX_SCORE_DEATH,
	JKX_SCORE_DEAD_SILENCE
};

class idJKXScore : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXScore );

	~idJKXScore( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void SetCinematicCue( const char *cue, bool restart );

private:
	jkxScoreState_t state		   = JKX_SCORE_START;
	int				nextCheck	   = 0;
	int				nextThreat	   = 0;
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
	bool PlayLoop( const char *cue, int duration, int offset, jkxScoreState_t nextState );
	bool HostileThreat( const idPlayer &player ) const;
	int PassedExit( const idDict &profile, const char *track ) const;
	void ChooseScore( const idDict &profile, const idPlayer &player );
	void Publish( );
};

idJKXScore *FindJKXScore( );
