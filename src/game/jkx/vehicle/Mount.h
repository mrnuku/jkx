#pragma once
#include "../../vehicle/VehicleAnimated.h"

class jkxMount : public rvVehicleAnimated {
public:
	CLASS_PROTOTYPE( jkxMount );
	void Spawn( );

	float Speed( ) const {
		return speed;
	}

	int TurboTime( ) const {
		return turboTime;
	}

	int MaxHealth( ) const {
		return healthMax;
	}
	int AddDriver( int position, idActor *driver ) override;
	bool RemoveDriver( int position, bool force = false ) override;
	void GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) override;
	void Think( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_DeathUpdate( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	void Event_Mount( idEntity *activator );
	bool TagPoint( const char *prefix, idVec3 &point );
	void UpdateWeapons( const rvVehiclePosition &seat );
	void FireVehicleWeapon( const rvVehiclePosition &seat, int slot, const char *weapon, int ammo );
	void AttachRiders( );
	void RunPrePhysics( ) override;
	void DriveATST( const rvVehiclePosition &seat );
	void ProcessMoveCommandsJK3( const rvVehiclePosition &seat );
	float speed		= 0.0f;
	int	  turboTime = 0;
};
