#pragma once

class jkxSeeker : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSeeker );
	static void Use( idPlayer &player );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

private:
	idEntityPtr<idPlayer> owner;
	idEntityPtr<idActor>  enemy;
	int					  attackDelay			 = 0;
	int					  enemyCheckDebounceTime = 0;
	int					  count					 = 30;
	float				  phase					 = 0.0f;
	bool Visible( const idActor &actor ) const;
	idActor *FindEnemy( );
	void Fire( const idActor &target );
};
