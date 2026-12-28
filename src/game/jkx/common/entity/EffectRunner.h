// Copyright (C) 2026 JKX
#pragma once

class jkxEffectRunner : public idEntity {
public:
	CLASS_PROTOTYPE( jkxEffectRunner );
	void Spawn( );
	void Retire( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

	bool Broadcast( ) const {
		return broadcast;
	}

	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool ClientStale( ) override;
	void ClientUnstale( ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	void Event_Link( );
	void StartCampaignLoop( );
	void UpdateLoopSound( bool enabled );
	void Event_Portalify( );
	void Event_Fire( );
	void Event_Activate( idEntity *activator );
	void PresentEffect( bool stop, bool oneShot );
	void PresentClientEffect( );
	void Schedule( int deadline );
	bool FireTargets( const char *key );
	bool	 linked			 = false;
	int		 nextThink		 = 0;
	int		 muzzleFlashTime = 0;
	bool	 loopPlaying	 = false;
	bool	 loopActive		 = false;
	int		 nextEffect		 = 0;
	int		 effectState	 = 0;
	bool	 broadcast		 = false;
	idRandom presentationRandom;
	idVec3	 presentationOrigin	   = vec3_origin;
	idVec3	 presentationDirection = idVec3( 0, 0, 1 );
};
