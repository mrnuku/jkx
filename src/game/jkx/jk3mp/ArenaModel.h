#pragma once

class jkxArenaModel : public idEntity {
public:
	CLASS_PROTOTYPE( jkxArenaModel );
	void Spawn( );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	idMat3 modelAxis = mat3_identity;
};
