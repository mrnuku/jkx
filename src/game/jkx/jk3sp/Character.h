#pragma once

// A campaign selection is data. Each actor keeps its own animator and equipment.
namespace jkx {
struct characterSelection_t {
	idStr  model;
	idStr  head;
	idStr  torso;
	idStr  legs;
	idVec3 color;
	idStr  voice;
	idStr  sex;

	void FromCvars( );
	bool Resolve( );
	idStr SkinName( ) const;
};

bool UsesAcademyCharacter( const idEntity &actor );
}
