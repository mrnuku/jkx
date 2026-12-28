// Copyright (C) 2026 JKX
#pragma once

class jkxRailTrack : public idEntity {
public:
	CLASS_PROTOTYPE( jkxRailTrack );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void LockCenter( bool locked );

private:
	struct railMover_t {
		idEntityPtr<idEntity> entity;
		idVec3				  offset;
		int					  firstColumn;
		int					  stopColumn;
		int					  width;
		int					  length;
		int					  start;
		bool				  lane;
		bool				  center;
		bool				  soundPlayed;
	};

	idList<railMover_t> movers;
	unsigned int		cells[ 96 ] = { };
	idVec3				bottom;
	idVec3				direction;
	float				center;
	int					speed;
	int					grid;
	int					travelTime;
	int					updateDelay;
	int					heightAxis;
	int					widthAxis;
	int					rows;
	int					cols;
	int					attempts;
	int					spawnTime	 = 0;
	int					nextUpdate	 = 0;
	int					row			 = 0;
	bool				centerLocked = false;

	bool Setup( );
	void Event_Initialize( );
	idEntity *FindLane( const char *target ) const;
	void Register( idEntity &entity, const idEntity *lane );
	void Update( );
	void Pass( railMover_t &mover, int col );
	void PassingSounds( );
};
