// Copyright (C) 2026 JKX
namespace jkx {

const idDict *SaberMediaProfile( const idActor &owner, int index ) {
	return owner.GetGameTitle( ) == GAME_JK3 ? ActorHiltJK3( owner, index >= 8 ) : NULL;
}

bool SaberProfileEffect( idActor &actor, int index, const char *key, const idVec3 &origin, const idVec3 &direction ) {
	const idDict *profile = SaberMediaProfile( actor, index );
	if ( !profile ) {
		return false;
	}
	const char *name = profile->GetString( ImpactGroup2JK3( *profile, index ) ? va( "%s2", key ) : key );
	if ( !*name ) {
		return false;
	}
	idStr path = name;
	path.StripFileExtension( );
	if ( path.Icmpn( "effects/", 8 ) ) {
		path = "effects/jk3/" + path;
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, path, false );
	if ( !effect || effect->GetState( ) == DS_DEFAULTED ) {
		return false;
	}
	gameLocal.PlayEffect( effect, origin, direction.ToNormal( ).ToMat3( ) );
	return true;
}

static const char *HiltCueJK3( const idDict &profile, const char *key ) {
	if ( !*profile.GetString( va( "%s1", key ) ) ) {
		return "";
	}
	return profile.GetString( va( "%s%d", key, 1 + jk2::RandomInteger( gameLocal.random, 3 ) ) );
}

const idSoundShader *SaberProfileSound( const idActor &actor, int index, const char *key ) {
	const idDict *profile = SaberMediaProfile( actor, index );
	if ( !profile ) {
		return NULL;
	}
	idStr group = key;
	if ( ImpactGroup2JK3( *profile, index ) ) {
		group.Replace( "Sound", "2Sound" );
	}
	const char *sample = HiltCueJK3( *profile, group );
	return *sample ? declManager->FindSound( sample, false ) : NULL;
}

void SaberWallSound( idActor &actor, int index, const idVec3 &position ) {
	// CG_AddSaberBlade stores the clock on the blade only in Academy MP.
	const bool	academy = actor.GetGameTitle( ) == GAME_JK3;
	const idStr key		= va( "saberHitWallTime%d", SaberWallChannel( gameLocal.isMultiplayer && academy, index ) );
	if ( !SaberWallDue( gameLocal.time, actor.spawnArgs.GetInt( key ) ) ) {
		return;
	}
	actor.spawnArgs.SetInt( key, gameLocal.time );
	const int cue = 1 + jk2::RandomInteger( gameLocal.random, 3 );
	PlayHiltSound(
		actor, gameLocal.isMultiplayer ? position : actor.GetPhysics( )->GetOrigin( ),
		va( academy ? "sound/jk3/weapons/saber/saberhitwall%d.wav" : "sound/jk2/weapons/saber/saberhitwall%d.wav",
			cue ) );
}

void SaberFallSound( idActor &owner, const idDict &state, const idVec3 &position ) {
	// WP_SaberFallSound uses the primary hilt. A detached object can outlive
	// an equipment change, so keep its original identity when available.
	const char	 *name	  = state.GetString( "throw_profile" );
	const idDict *profile = *name ? SaberDefinition( name ) : SaberMediaProfile( owner, 0 );
	if ( profile ) {
		if ( *profile->GetString( "fallSound1" ) ) {
			const char *sample = HiltCueJK3( *profile, "fallSound" );
			if ( *sample ) {
				PlayHiltSound( owner, position, sample );
			}
			return;
		}
		if ( !idStr::Icmp( profile->GetString( "saberType" ), "SABER_SITH_SWORD" ) ) {
			const int	sample = 1 + jk2::RandomInteger( gameLocal.random, 7 );
			const char *path   = va( "sound/jk3/sab_sword_fall%d.wav", sample );
			if ( declManager->FindSound( path, false ) ) {
				PlayHiltSound( owner, position, path );
			}
			return;
		}
	}
	const int sample = 1 + jk2::RandomInteger( gameLocal.random, 3 );
	PlayHiltSound( owner, position,
				   va( owner.GetGameTitle( ) == GAME_JK3 ? "sound/jk3/weapons/saber/bounce%d.wav"
														 : "sound/jk2/weapons/saber/bounce%d.wav",
					   sample ) );
}

static void SaberWallBounceJK3( idActor &actor, int index ) {
	// WP_SaberBounceOnWallSound draws the default block first, even for
	// a custom bounce. A missing bounce bank inherits the group's block.
	const int			 cue   = 1 + jk2::RandomInteger( gameLocal.random, 9 );
	const idSoundShader *sound = SaberProfileSound( actor, index, "bounceSound" );
	if ( !sound ) {
		sound = SaberProfileSound( actor, index, "blockSound" );
	}
	if ( !sound ) {
		sound = declManager->FindSound( va( "sound/jk3/sab_block%d.wav", cue ), false );
	}
	if ( sound ) {
		actor.StartSoundShader( sound, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}
} // namespace jkx
