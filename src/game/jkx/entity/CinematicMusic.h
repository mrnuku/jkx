// Copyright (C) 2026 JKX
#pragma once

class jkxCinematicMusic : public idEntity {
public:
	CLASS_PROTOTYPE( jkxCinematicMusic );

	void Spawn( );
	static void StartLevelMusic( );
	static void ResumeLevelMusic( );
	static void WriteInitialState( const idMessageSender &sender );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;

private:
	enum {
		EVENT_MUSIC = idEntity::EVENT_MAXEVENTS
	};

	bool SelectMusic( );
	void Event_Activate( idEntity *activator );
};
