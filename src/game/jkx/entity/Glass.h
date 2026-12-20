#pragma once

class jkxGlass : public idEntity {
public:
	CLASS_PROTOTYPE( jkxGlass );
	void Spawn( );
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	void Event_Use( idEntity *activator );
	void Fracture( idEntity *attacker, const idVec3 &direction );
	void ClearPane( );
};
