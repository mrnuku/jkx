// Copyright (C) 2026 JKX
#pragma once

// SpecialItemThink owns this pickup. Ordinary arena items have different
// prediction, pickup and respawn rules.
class jkxAmmoSupply : public idEntity {
public:
	CLASS_PROTOTYPE( jkxAmmoSupply );
	void Spawn( );
	void Think( ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void ClientPredictionThink( ) override;

private:
	void SpecialItemThink( );
	bool TouchItem( );
	int	   ownerSlot   = -1;
	int	   launched	   = 0;
	int	   nextStep	   = 0;
	idVec3 velocity	   = vec3_origin;
	float  gravityPull = 0;
};
