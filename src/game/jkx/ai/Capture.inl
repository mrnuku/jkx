// Copyright (C) 2026 JKX
#include "Capture.h"

namespace jkx {

static jointHandle_t MonsterBoneJK3( idActor &holder, const char *key ) {
	if ( gameLocal.isMultiplayer && !idStr::Icmp( key, "head_mouth" ) ) {
		return holder.GetAnimator( )->GetJointHandle( "jaw_bone" );
	}
	const char *joint = holder.spawnArgs.GetString( va( "%s_joint", key ), key );
	return holder.GetAnimator( )->GetJointHandle( joint );
}

bool MonsterJointJK3( idActor &holder, const char *joint, idVec3 &origin, idMat3 &axis ) {
	if ( !joint || !*joint ) {
		return false;
	}
	const idStr			key	 = joint[ 0 ] == '*' ? joint + 1 : joint;
	const jointHandle_t bone = MonsterBoneJK3( holder, key );
	if ( bone == INVALID_JOINT || !holder.GetJointWorldTransform( bone, gameLocal.time, origin, axis ) ) {
		return false;
	}
	// BG_AttachToRancor and Rancor_SetBolts use the jaw itself. Only
	// the campaign samples the displaced *head_mouth surface.
	if ( gameLocal.isMultiplayer && key == "head_mouth" ) {
		return true;
	}
	origin += holder.spawnArgs.GetVector( va( "%s_offset", key.c_str( ) ) ) * axis;
	axis = holder.spawnArgs.GetAngles( va( "%s_angles", key.c_str( ) ) ).ToMat3( ) * axis;
	return true;
}

} // namespace jkx

#include "../jk3mp/ai/Capture.inl"
#include "../jk3sp/ai/Capture.inl"
#include "../jk3/ai/Capture.inl"

jkxNPC::~jkxNPC( ) {
	shieldShell.Clear( );
	bubbleShell.Free( );
	if ( spawnArgs.FindKey( "monsterVictim" ) ) {
		ReleaseVictimJK3( false );
	}
	if ( spawnArgs.FindKey( "monsterHolder" ) ) {
		jkx::ForgetCaptureJK3( *this );
	}
}
