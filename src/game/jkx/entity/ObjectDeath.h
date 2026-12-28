// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// turret_die uses the same authored explosion for the inverted ceiling
// mount and the upright portable sentry. The latter has no wreck model.
inline void TurretExplosion( idEntity &self, const idVec3 &forward ) {
	const idVec3  center = self.GetPhysics( )->GetOrigin( ) + 12.0f * forward;
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/turret_explosion", false );
	gameLocal.PlayEffect( effect, center, forward.ToMat3( ) );
	gameLocal.ProjectDecal( center, -forward, 32.0f, true, 32.0f + gameLocal.random.RandomFloat( ) * 8.0f,
							"jk2/turret/scorch" );
	self.StartSoundShader( declManager->FindSound( "thermal_explode" ), SND_CHANNEL_BODY, 0, false, NULL );
}

inline void ObjectDie( idEntity &self, idEntity *attacker ) {
	// G_UseTargets runs before the object disappears. A target can remove
	// the source in its own callback, so recheck the original generation.
	idEntityPtr<idEntity> source( &self );
	const char			 *target = self.spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] ) {
		self.ActivateNamedTargets( target, self.GetName( ), attacker );
	}
	if ( source.GetEntity( ) ) {
		self.spawnArgs.Delete( "source_targetname" );
		self.GetPhysics( )->SetContents( 0 );
		self.Hide( );
		self.PostEventMS( &EV_Remove, 0 );
	}
}

} // namespace jkx
