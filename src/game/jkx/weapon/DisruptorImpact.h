#pragma once

#include "ThermalShockwave.h"
#include "../common/weapon/DisruptorRing.h"

class jkxDisruptorImpact : public jkxThermalShockwave {
public:
	CLASS_PROTOTYPE( jkxDisruptorImpact );
	static void Emit( jkx::impactRing_t type, const idVec3 &position, const idVec3 &normal );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int				  seed = 0;
	jkx::impactRing_t kind = jkx::impactRing_t::NONE;
};
