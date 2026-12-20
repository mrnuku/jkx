#pragma once

namespace jkx {
void BrushChunks( idEntity &brush, bool pain, bool noExplosion = false );
void ReceiveBrushChunks( const idBitMsg &msg );
}

// Local fragments never link a server clip model or push another actor.
class jkxBrushChunk : public rvClientModel {
public:
	CLASS_PROTOTYPE( jkxBrushChunk );
	~jkxBrushChunk( ) override;
	void Launch( const idRenderModel &model, float scale, const idVec3 &position, const idVec3 &velocity,
				 const idDict &media, const char *bounce, idRandom &random );
	void Think( ) override;

private:
	void BounceSound( const idVec3 &position );
	idRenderModel		*scaled		 = NULL;
	const idSoundShader *sounds[ 2 ] = { };
	idRandom			 visual;
	int					 arena		  = 0;
	int					 endTime	  = 0;
	int					 startTime	  = 0;
	int					 timeBase	  = 0;
	bool				 settled	  = false;
	float				 bounceFactor = 0;
	idAngles			 angles;
	idAngles			 spin;
	idVec3				 origin;
};
