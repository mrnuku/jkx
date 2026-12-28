// Copyright (C) 2026 JKX
#pragma once

class jkxArenaModel : public idEntity {
public:
	CLASS_PROTOTYPE( jkxArenaModel );
	void Spawn( );
	void Think( ) override;

	const idMat3 &ModelAxis( ) const {
		return modelAxis;
	}

	void SetModelAngles( const idAngles &angles );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	idMat3 modelAxis = mat3_identity;
	bool   scriptPose = false;
};
