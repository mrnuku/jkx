#pragma once

class idJKXMouseCamera : public idCamera {
public:
	CLASS_PROTOTYPE( idJKXMouseCamera );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Initialize( idEntity *target, const idAngles &playerAngles, const usercmd_t &command );
	void UpdateCommand( const usercmd_t &command );
	void GetViewParms( renderView_t *view ) override;
	void Stop( ) override;

	idEntity *GetMouse( ) const {
		return mouse.GetEntity( );
	}

	const idAngles &GetReturnAngles( ) const {
		return returnAngles;
	}

private:
	idEntityPtr<idEntity> mouse;
	idAngles			  returnAngles;
	idAngles			  mouseAngles;
	idAngles			  commandAngles;
};
