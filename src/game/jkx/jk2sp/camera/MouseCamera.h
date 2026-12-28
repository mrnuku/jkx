// Copyright (C) 2026 JKX
#pragma once

class jkxMouseCamera : public idCamera {
public:
	CLASS_PROTOTYPE( jkxMouseCamera );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Initialize( idEntity *target, const idAngles &playerAngles, const usercmd_t &command );
	static idEntity *FindTarget( const char *name );
	bool JumpToExit( ) const;
	void ReleaseTarget( );
	void UpdateCommand( const usercmd_t &command );
	void GetViewParms( renderView_t *view ) override;
	void Stop( ) override;

	idEntity *GetViewEntity( ) const {
		return viewEntity.GetEntity( );
	}

	const idAngles &GetReturnAngles( ) const {
		return returnAngles;
	}

private:
	idEntityPtr<idEntity> viewEntity;
	idAngles			  returnAngles;
	idAngles			  mouseAngles;
	idAngles			  commandAngles;
};
