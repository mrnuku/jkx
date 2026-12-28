// Copyright (C) 2026 JKX
#pragma once

class jkxLightningStrike : public idTrigger {
public:
	CLASS_PROTOTYPE( jkxLightningStrike );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;

private:
	void Event_Use( idEntity *activator );
	void DoStrike( );

	bool disabled	= false;
	int	 nextStrike = 0;
};
