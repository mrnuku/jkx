// Copyright (C) 2026 JKX
// Called after the native player and item snapshots have both been read.
// A ready item may have no delta at all on rejection. Retire our local
// hide explicitly, without writing the authoritative item or trigger bits.
void jkxMultiplayerPlayer::ReconcilePickupsMP( bool reset ) {
	for ( int i = pickupContacts.Num( ) - 1; i >= 0; --i ) {
		pickupContact_t &contact = pickupContacts[ i ];
		idEntityPtr<idItem> ref;
		if ( !ref.SetSpawnId( contact.spawnId ) ) {
			pickupContacts.RemoveIndex( i );
			continue;
		}
		idItem *item = ref.GetEntity( );
		jkx::itemPrediction_t &state = contact.state;
		if ( !item || item->pickedUp ) {
			pickupContacts.RemoveIndex( i );
			continue;
		}
		if ( reset || state.life != predicted.life || item->GetInstance( ) != GetInstance( ) ||
			 item->fl.networkStale || !cg_predictItems.GetBool( ) ) {
			if ( !state.denied ) {
				item->idEntity::Show( );
			}
			pickupContacts.RemoveIndex( i );
		} else if ( !state.Pending( processedCommandTime ) ) {
			if ( !state.denied ) {
				state.denied = true;
				item->idEntity::Show( );
				if ( d_predictionLog.GetBool( ) ) {
					gameLocal.Printf( "JKX_PICKUP_RESTORE slot=%d life=%d spawn=%d cmd=%d processed=%d\n",
									  entityNumber, predicted.life, contact.spawnId, state.contact, processedCommandTime );
				}
			}
			// Do not play a new cue every frame while standing on a denied pickup.
			if ( gameLocal.isNewFrame && gameLocal.time - state.lastTouch > gameLocal.GetMSec( ) ) {
				pickupContacts.RemoveIndex( i );
			}
		}
	}
}

bool jkxMultiplayerPlayer::PresentedPickupMP( const idItem &item ) const {
	for ( int i = 0; i < pickupContacts.Num( ); ++i ) {
		const pickupContact_t &contact = pickupContacts[ i ];
		if ( contact.spawnId == gameLocal.GetSpawnId( &item ) && contact.state.life == predicted.life ) {
			return contact.state.presented && !contact.state.denied;
		}
	}
	return false;
}

bool jkxMultiplayerPlayer::PredictPickupMP( idItem &item ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const idDict &args = item.spawnArgs;
	const bool toss = args.FindKey( "tossSlot" ) != NULL;
	if ( item.pickedUp || item.fl.networkStale || !IsLocalClient( ) ||
		 !jkx::PredictTouchMP( academy, toss || args.GetBool( "dropped" ), cg_predictItems.GetBool( ),
							   gameLocal.time, processedCommandTime ) ) {
		return false;
	}
	const int spawnId = gameLocal.GetSpawnId( &item );
	pickupContact_t *pending = NULL;
	for ( int i = 0; i < pickupContacts.Num( ); ++i ) {
		pickupContact_t &contact = pickupContacts[ i ];
		if ( contact.spawnId == spawnId ) {
			if ( contact.state.denied ) {
				contact.state.lastTouch = Max( contact.state.lastTouch, gameLocal.time );
				return false;
			}
			if ( gameLocal.time < contact.state.contact ) {
				return false;
			}
			pending = &contact;
			break;
		}
	}
	const jkx::arenaItemDef_t *definition = toss ? jkx::FindWeaponForSlotMP( args.GetInt( "tossSlot" ), academy )
												: jkx::FindItemMP( args.GetString( "arena_item" ), academy );
	if ( !definition ) {
		return false;
	}
	if ( !pending ) {
		if ( item.IsHidden( ) || !( toss ? CanGrabTossMP( args ) : CanGrabArenaItem( args, *definition ) ) ) {
			return false;
		}
		pending = &pickupContacts.Alloc( );
		pending->spawnId = spawnId;
		pending->state = { predicted.life, gameLocal.time, gameLocal.time, false, false, false };
		// EF_NODRAW is presentation only. Leave the trigger linked for replay.
		item.idEntity::Hide( );
	}
	if ( definition->type == jkx::arenaItemType_t::WEAPON && pending->state.ApplyWeapon( ) ) {
		const int slot = definition->slot[ academy ];
		inventory.weapons |= 1 << slot;
		// Both clients seed ammo[giTag] for switching, not the server's
		// ammoIndex grant. Do not advance the last local fire command.
		const int comparison = jkx::ArenaComparisonSlot( slot, academy );
		if ( comparison && !WeaponReserve( comparison ) ) {
			SetWeaponReserve( comparison, 1 );
		}
	}
	const bool present = pending->state.Present( gameLocal.time, gameLocal.isNewFrame );
	if ( present && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_PICKUP_PREDICT slot=%d life=%d spawn=%d cmd=%d processed=%d item=%s weapons=%d\n",
						  entityNumber, predicted.life, spawnId, pending->state.contact, processedCommandTime,
						  definition->classname, inventory.weapons );
	}
	return present;
}
