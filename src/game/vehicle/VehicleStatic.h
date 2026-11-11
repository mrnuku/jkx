//----------------------------------------------------------------
// VehicleStatic.h
//
// Copyright 2002-2004 Raven Software
//----------------------------------------------------------------

#ifndef __GAME_VEHICLESTATIC_H__
#define __GAME_VEHICLESTATIC_H__

#ifndef __GAME_VEHICLE_H__
#include "Vehicle.h"
#endif

class rvVehicleStatic : public rvVehicle
{
public:

	CLASS_PROTOTYPE( rvVehicleStatic );

							rvVehicleStatic		( void );
							~rvVehicleStatic	( void );

	void					Spawn				( void );

	virtual int				AddDriver			( int position, idActor* driver );
	virtual bool			RemoveDriver		( int position, bool force = false );

	virtual void			UpdateHUD			( idActor* driver, idUserInterface* gui );

	void					Event_ScriptedAnim	( const char* animname, int blendFrames, bool loop, bool endWithIdle );
	void 					Event_ScriptedDone	( void );
	void					Event_ScriptedStop	( void );
};

class rvJKXEmplaced : public rvVehicleStatic {
public:
	CLASS_PROTOTYPE( rvJKXEmplaced );

	void Spawn( );
	int AddDriver( int position, idActor *driver ) override;
	void SetInput( int position, const usercmd_t &cmd, const idAngles &angles ) override;
	void GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool GetNominalShotRay( idVec3 &origin, idVec3 &forward );
	void SetJKXPowered( bool powered );

private:
	void Event_Mount( idEntity *activator );
};

#endif // __GAME_VEHICLESTATIC_H__
