#pragma once

class jkxSpeaker : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSpeaker );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool ClientStale( ) override;
	void ClientUnstale( ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;

private:
	enum {
		EVENT_GLOBAL = idEntity::EVENT_MAXEVENTS
	};

	void Event_Activate( idEntity *activator );
	void PlayGlobal( );
	void PresentSpeaker( );
	const idSoundShader *Noise( int index, const idEntity *actor ) const;
	bool loopPlaying = false;
};
