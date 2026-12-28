// Copyright (C) 2026 JKX
void jkxMultiplayerPlayer::ApplyCloakJK3MP( bool active, bool sound ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || predicted.cloak.active == active ) {
		return;
	}
	predicted.cloak.active = active;
	if ( active ) {
		// Keep an independently applied notarget flag across the cloak.
		spawnArgs.SetBool( "cloak_owns_notarget", !fl.notarget );
		fl.notarget = true;
	} else if ( spawnArgs.GetBool( "cloak_owns_notarget" ) ) {
		fl.notarget = false;
		spawnArgs.Delete( "cloak_owns_notarget" );
	}
	if ( sound && gameLocal.isServer ) {
		const char *shader = active ? "sound/jk3/deployables/cloak" : "sound/jk3/deployables/decloak";
		StartSoundShader( declManager->FindSound( shader, false ), SND_CHANNEL_ITEM, 0, true, NULL );
	}
}

void jkxMultiplayerPlayer::PresentCloakJK3MP( idPlayer &viewer, renderEntity_t *weaponRender,
											  renderEntity_t *headRender ) {
	// CG_Player reveals other cloaked clients to an observer using Seeing.
	// The first-person gun is not part of the third-person model.
	const bool reveal = &viewer != this && viewer.IsType( jkxMultiplayerPlayer::Type ) &&
						static_cast<jkxMultiplayerPlayer &>( viewer ).predicted.seeingUntil >= gameLocal.time &&
						gameLocal.time > 0;
	const bool show	  = Cloaked( ) && health > 0 && !spectating && !reveal;
	if ( !show && !cloakSkin ) {
		return;
	}
	if ( !cloakSkin ) {
		cloakSkin = declManager->FindSkin( "jk3/cloak", false );
		if ( !cloakSkin ) {
			return;
		}
	}
	// Q4 can rebind a skin or swap the held weapon during a cloak.
	// Only restore surfaces still wearing our override.
	renderEntity_t *parts[] = { &renderEntity, headRender, weaponRender };
	for ( int i = 0; i < 3; ++i ) {
		renderEntity_t *part = parts[ i ];
		if ( !part ) {
			continue;
		}
		if ( part->customSkin != cloakSkin ) {
			cloakPrevious[ i ] = part->customSkin;
		}
		part->customSkin = show ? cloakSkin : cloakPrevious[ i ];
	}
	if ( !show ) {
		cloakSkin = NULL;
	}
}

void jkxMultiplayerPlayer::UpdateCloakJK3MP( ) {
	if ( gameLocal.isServer && predicted.cloak.carried ) {
		const bool active = health > 0 && !spectating && predicted.cloak.Update( gameLocal.time );
		ApplyCloakJK3MP( active, true );
	}
}

void jkxMultiplayerPlayer::DempDecloakJK3MP( ) {
	if ( gameLocal.isServer && Cloaked( ) ) {
		ApplyCloakJK3MP( false, true );
		predicted.cloak.toggle = gameLocal.time + 3000 + gameLocal.random.RandomInt( 7001 );
	}
}
