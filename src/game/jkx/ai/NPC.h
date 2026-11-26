#pragma once

class jkxNPC : public idAI {
public:
	CLASS_PROTOTYPE( jkxNPC );

protected:
	void BindVoiceProfile( ) override;
	void PlayCombatVoice( const char *cue ) override;
	void UpdateFace( ) override;
	bool IsHoldingPosition( ) const override;
	bool GetWatchPoint( idVec3 &point ) override;
	bool RangedChaseEnabled( ) const override;

private:
	bool StartFallbackMove( idEntity &goal, float minDist ) override;
	bool SetActorWidth( float halfWidth );
	idEntity *FindNavGoal( const char *goalName );
	bool ReachedNavGoal( const idEntity &goal ) const;
	bool NavGoalOverlapsAt( const idEntity &goal, const idVec3 &origin ) const;
	bool NavGoalOverlapDestination( const idEntity &goal, idVec3 &destination, int &destinationArea ) const;
	bool DirectNavGoalDestination( const idEntity &goal, idVec3 &destination ) const;
	void Event_SetActor( const char *field, float value );
	void Event_LookTarget( const char *target );
	void Event_SetNamedEnemy( const char *target );
	void Event_SetUseScript( float selection );
	void Event_ViewTarget( const char *target );
	void Event_WatchTarget( const char *target );
	void Event_SetNamedLeader( const char *target );
	void Event_PlayBodyAnim( const char *clip );
	void Event_PlayUpperAnim( const char *clip );
	bool PlayAnimation( const char *clip, bool upperOnly );
	void Event_HoldAnim( );
	void Event_HoldUpperAnim( );
	bool HoldAnimation( bool upperOnly );
	void Event_StartNavGoal( const char *goalName );
	void Event_NavGoalStatus( const char *goalName );
};
