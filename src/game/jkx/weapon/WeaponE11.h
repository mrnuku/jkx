#pragma once

#include "Weapon.h"

class jkxWeaponE11 final : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponE11 );
	void Spawn( );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;

private:
	bool SelectReplacement( int index );
};
