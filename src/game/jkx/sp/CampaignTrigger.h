// Copyright (C) 2026 JKX
#pragma once

class jkxCampaignTrigger : public idTarget {
public:
	CLASS_PROTOTYPE( jkxCampaignTrigger );
	void Spawn( );

private:
	void Event_Activate( idEntity *activator );
	void Event_CheckVisibility( );
	idEntity *FindTarget( const idEntity *from, const char *targetName ) const;
	bool CheckDistance( const idVec3 &origin ) const;
	bool PlayerCanSee( idPlayer &player ) const;
};
