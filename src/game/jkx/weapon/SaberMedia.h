// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idDict;
class idSoundShader;
class idVec3;

namespace jkx {
constexpr int SaberWallChannel( bool academyMP, int index ) {
	return academyMP ? index : 0;
}

constexpr bool SaberWallDue( int time, int last ) {
	return time - last >= 100;
}

const idDict *SaberMediaProfile( const idActor &owner, int index );
void PresentSaberClashMP( idActor &owner, const idVec3 &point, const idVec3 &normal, int now );
bool SaberProfileEffect( idActor &actor, int index, const char *key, const idVec3 &origin, const idVec3 &direction );
const idSoundShader *SaberProfileSound( const idActor &actor, int index, const char *key );
void SaberWallSound( idActor &actor, int index, const idVec3 &position );
void SaberFallSound( idActor &owner, const idDict &state, const idVec3 &position );
} // namespace jkx
