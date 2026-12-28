// Copyright (C) 2026 JKX
// PM_Weapon reads the selected tag separately from GENCMD_USE_*.
// The HUD can cycle independently of the server between pickups.
bool jkxMultiplayerPlayer::HasHoldableMP( int tag ) const {
	switch ( jkx::HoldableCommandMP( GetGameTitle( ) == jkx::GAME_JK3, tag ) ) {
		case jkx::useSeekerImpulse:
			return seeker;
		case jkx::useShieldImpulse:
			return portableShield;
		case jkx::useBactaImpulse:
			return predicted.medpac;
		case jkx::useBactaBigImpulse:
			return predicted.medpacBig;
		case jkx::useBinocularsImpulse:
			return predicted.binoculars;
		case jkx::useSentryImpulse:
			return predicted.sentry;
		case jkx::useEWebImpulse:
			return spawnArgs.GetBool( "has_eweb" );
		case jkx::useSelectedCloakImpulse:
			return predicted.cloak.carried;
		default:
			return false;
	}
}

void jkxMultiplayerPlayer::UpdateItemButtonMP( const usercmd_t &cmd ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		// RunHeldPowers has matched this frame, life and instance. A selected
		// press can accompany an independent generic impulse on this frame.
		const jkx::itemPressMP_t &press = rollGaits[ gameLocal.framenum % 256 ].itemPress;
		if ( press.Replay( predicted.impulseSequence ) ) {
			UseSelectedItemMP( press.tag );
		}
		return;
	}
	if ( gameLocal.GetLocalPlayer( ) != this ) {
		// Remote requests arrive before Think. Let this command's Force
		// hand arbitration run before spending the item.
		if ( itemRequestFrame == gameLocal.framenum ) {
			UseSelectedItemMP( itemRequestTag );
		}
		return;
	}
	const bool pressed =
		jkx::ItemButtonDownMP( itemAwaitRelease, itemTap || ( cmd.flags & UCF_USE_ITEM ), PrimaryHeldMP( *this ) );
	itemTap = false;
	if ( !pressed ) {
		if ( itemHeld ) {
			PerformImpulse( jkx::releaseItemImpulse );
		}
		return;
	}
	if ( itemHeld || WeaponHandActive( ) || IsInVehicle( ) || predicted.rejected.SpawnHeld( PrimaryHeldMP( *this ) ) ) {
		return;
	}
	const int tag = jkx::SelectedHoldableMP( academy, classicSelector.item );
	if ( HasHoldableMP( tag ) ) {
		PerformImpulse( jkx::releaseItemImpulse + tag );
	}
}

void jkxMultiplayerPlayer::ItemButtonEventMP( int impulse ) {
	if ( !jkx::ItemButtonEdgeMP( itemHeld, impulse ) ) {
		return;
	}
	// Even a failed PM_ItemUsable attempt must wait for release. Reliable
	// order supplies both edges. Replays only re-evaluate the selected use.
	const int tag = impulse - jkx::releaseItemImpulse;
	if ( gameLocal.isClient ) {
		rollGaits[ gameLocal.framenum % 256 ].itemPress = { tag, ++localSequence };
	} else {
		++predicted.impulseSequence;
		if ( gameLocal.GetLocalPlayer( ) != this ) {
			itemRequestFrame = gameLocal.framenum;
			itemRequestTag	 = tag;
			return;
		}
	}
	UseSelectedItemMP( tag );
}

void jkxMultiplayerPlayer::UseSelectedItemMP( int tag ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// Only Academy PM_ItemUsable rejects selected use. The separate
	// G_ItemUsable generic command path in both games lacks this check.
	if ( health <= 0 || spectating || IsInVehicle( ) || WeaponHandActive( ) ||
		 ( academy && jkx::DuelOpponentMP( *this ) >= 0 ) || predicted.rejected.SpawnHeld( PrimaryHeldMP( *this ) ) ||
		 !HasHoldableMP( tag ) ) {
		return;
	}
	itemPressFrame = gameLocal.framenum;
	const int impulse = jkx::HoldableCommandMP( academy, tag );
	ApplyImpulseCommand( impulse );
	if ( !gameLocal.isServer ) {
		return;
	}
	const bool carried = HasHoldableMP( tag );
	// PM_ItemUsable silently rejects full-health bacta. The other admitted
	// selections produce one predictable event, either EV_USE_ITEMn or
	// EV_ITEMUSEFAIL for the seeker, shield and sentry placement checks.
	// Generic use commands do not pass through this player-state event path.
	if ( !carried || ( impulse != jkx::useBactaImpulse && impulse != jkx::useBactaBigImpulse ) ) {
		jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
	}
	if ( !jkx::ConsumesHoldableMP( tag ) || carried ) {
		return;
	}
	// PM_Weapon clears STAT_HOLDABLE_ITEM before cycling. Search from
	// the first selectable tag, not the one just consumed.
	CycleAfterUseMP( 0 );
}

void jkxMultiplayerPlayer::CycleAfterUseMP( int start ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	selectedHoldable = 0;
	for ( int offset = 1; offset <= 11; ++offset ) {
		const int next = 1 + ( start + offset - 1 ) % 11;
		if ( HasHoldableMP( next ) ) {
			selectedHoldable = jkx::PickupSlotMP( academy, next );
			break;
		}
	}
	classicSelector.item = selectedHoldable;
	++selectionSerial;
}

void jkxMultiplayerPlayer::ItemCueMP( const char *name ) {
	// Both CG_UseItem paths attach the one-shot to the user on CHAN_AUTO.
	// A server emission also reaches observers without replaying on correction.
	const char			*title = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2";
	const idSoundShader *sound = declManager->FindSound( va( "sound/%s/deployables/%s", title, name ), false );
	if ( sound ) {
		StartSoundShader( sound, SND_CHANNEL_ANY, 0, true, NULL );
	}
}

void jkxMultiplayerPlayer::ItemFailureMP( jkx::itemFailureMP_t failure ) {
	if ( gameLocal.GetLocalPlayer( ) == this ) {
		const char *const labels[] = { "#str_981250", "#str_981251", "#str_981252", "#str_981253" };
		const int		  index	   = static_cast<int>( failure );
		if ( index >= 0 && index < 4 ) {
			gameLocal.Printf( "%s\n", common->GetLocalizedString( labels[ index ] ) );
		}
	} else if ( gameLocal.isServer && !botManager.IsBot( entityNumber ) ) {
		// CG_EntityEvent reports EV_ITEMUSEFAIL only to the requesting player.
		byte	 buffer[ 32 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
		msg.WriteByte( EVENT_ITEM_FAILURE );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( 5, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
		msg.WriteLong( predicted.life );
		msg.WriteByte( static_cast<int>( failure ) );
		networkSystem->ServerSendReliableMessage( entityNumber, msg );
	}
}
