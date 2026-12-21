// Included by Player.cpp. The same inv_* dictionaries drive inventory, saves and the datapad.
namespace jkx {

bool IsLooseCampaignItem( const idDict &item ) {
	// Loose items use the retail axis-aligned hull for both floor placement
	// and pickup. Racks, drops and keys carried by corpses have distinct owners.
	return gameLocal.CampaignTitle( ) != TITLE_UNSET && item.GetBool( "campaign_pickup" ) &&
		   !item.GetBool( "dropped" ) && !item.FindKey( "npcDropTime" ) && !item.FindKey( "rack_parent" ) &&
		   !item.FindKey( "corpse_key" );
}

bool GoodieKey( const idDict &item ) {
	return item.GetBool( "inv_goodie_key" ) || !idStr::Icmp( item.GetString( "inv_name" ), "#str_981114" );
}

const char *SecurityKeyName( const idDict &item ) {
	if ( GoodieKey( item ) ) {
		return "";
	}
	if ( item.FindKey( "inv_security_key" ) ) {
		return item.GetString( "inv_security_key" );
	}
	// Existing Kejim declarations predate the raw message field.
	static const char *const labels[]	= { "#str_981108", "#str_981109", "#str_981110", "#str_981111" };
	static const char *const messages[] = { "key1", "key2", "key3", "key4" };
	for ( int i = 0; i < 4; ++i ) {
		if ( !idStr::Icmp( item.GetString( "inv_name" ), labels[ i ] ) ) {
			return messages[ i ];
		}
	}
	return "";
}

void SetKeyIdentity( idDict &item, const char *name, bool goodie ) {
	item.SetBool( "inv_goodie_key", goodie );
	item.Set( "inv_security_key", goodie ? "" : name );
	item.Set( "inv_name", goodie ? "#str_981114" : "#str_981108" );
	item.SetBool( "inv_carry", true );
}

bool SecurityKeyGive( idActor &actor, const char *name ) {
	if ( !name || !*name ) {
		return false;
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		idDict item;
		SetKeyIdentity( item, name, false );
		return static_cast<idPlayer &>( actor ).GiveInventoryItem( &item );
	}
	// INV_SecurityKeyGive fills the first hole, even for another copy of
	// a key the actor already has. Panels take just one matching slot.
	const char *messages[ MAX_SECURITY_KEYS ];
	for ( int i = 0; i < MAX_SECURITY_KEYS; ++i ) {
		messages[ i ] = actor.spawnArgs.GetString( va( "security_key_message%d", i ) );
	}
	const int slot = FreeSecurityKeySlot( messages );
	if ( slot < 0 ) {
		return false;
	}
	char message[ SECURITY_KEY_BYTES ];
	idStr::Copynz( message, name, sizeof( message ) );
	actor.spawnArgs.Set( va( "security_key_message%d", slot ), message );
	return true;
}

static int SecurityKeyCount( const idPlayer &player ) {
	int count = 0;
	for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
		if ( *SecurityKeyName( *player.inventory.items[ i ] ) ) {
			++count;
		}
	}
	return count;
}

static int FindSecurityKey( idActor &actor, const char *name ) {
	if ( !name || !*name ) {
		return -1;
	}
	// INV_SecurityKeyTake: a previous unlock can leave a hole before another valid key.
	if ( actor.IsType( idPlayer::Type ) ) {
		const idPlayer &player = static_cast<idPlayer &>( actor );
		for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
			if ( !idStr::Icmp( name, SecurityKeyName( *player.inventory.items[ i ] ) ) ) {
				return i;
			}
		}
	} else {
		for ( int i = 0; i < MAX_SECURITY_KEYS; ++i ) {
			if ( !idStr::Icmp( name, actor.spawnArgs.GetString( va( "security_key_message%d", i ) ) ) ) {
				return i;
			}
		}
	}
	return -1;
}

bool SecurityKeyCheck( idActor &actor, const char *name ) {
	return FindSecurityKey( actor, name ) >= 0;
}

void SecurityKeyTake( idActor &actor, const char *name ) {
	const int slot = FindSecurityKey( actor, name );
	if ( slot < 0 ) {
		return;
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( actor );
		player.RemoveInventoryItem( player.inventory.items[ slot ] );
	} else {
		actor.spawnArgs.Delete( va( "security_key_message%d", slot ) );
	}
}

bool GoodieKeyTake( idPlayer &player ) {
	// Supply keys are fungible, never occupying any of the five named slots.
	for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
		idDict *item = player.inventory.items[ i ];
		if ( GoodieKey( *item ) ) {
			player.RemoveInventoryItem( item );
			return true;
		}
	}
	return false;
}

} // namespace jkx

bool idPlayer::AddBatteries( int &reserve ) {
	const int charge = spawnArgs.GetInt( "battery_charge", "2500" );
	const int amount = jkx::BatteryTransfer( charge, reserve );
	if ( !amount ) {
		return false;
	}
	// A Gonk keeps the surplus for a later visit. Loose pickups pass a local count.
	reserve -= amount;
	spawnArgs.SetInt( "battery_charge", charge + amount );
	spawnArgs.SetInt( "battery_charge_until", gameLocal.time + 3000 );
	return true;
}
