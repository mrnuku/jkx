// Copyright (C) 2026 JKX
#pragma once

class jkxRack : public idEntity {
public:
	CLASS_PROTOTYPE( jkxRack );
	void Spawn( );

private:
	void SpawnRackGoods( );
	void GunRackAddItem( int slot, const char *type, const idVec3 &pose, float side );
};
