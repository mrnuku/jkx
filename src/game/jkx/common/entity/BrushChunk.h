// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
void BrushChunks( idEntity &brush, bool pain, bool noExplosion = false );
void BreakableModelChunks( idEntity &model );
bool CampaignBreakExplosion( idEntity &owner, bool model );
void BrushDebrisJK2MP( idEntity &brush );
void ReceiveBrushChunks( const idBitMsg &msg );
}

// Local fragments never link a server clip model or push another actor.
class jkxBrushChunk : public rvClientModel {
public:
	CLASS_PROTOTYPE( jkxBrushChunk );
	~jkxBrushChunk( ) override;
	void Launch( const idRenderModel &model, float scale, const idVec3 &position, const idVec3 &velocity,
				 const idDict &media, const char *bounce, idRandom &random );
	void ThrowJK2MP( const idRenderModel &model, const idVec3 &position, const idVec3 &velocity,
					 const idSoundShader *bounce, idRandom &random );
	void Think( ) override;

private:
	void StartFlight( const idVec3 &position, const idVec3 &velocity, int duration );
	void BounceSound( const idVec3 &position );
	bool				 outcastDebris = false;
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
