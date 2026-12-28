// Copyright (C) 2026 JKX
// Included by Player.cpp. The same inv_* dictionaries drive inventory, saves and the datapad.
#include "Commands.h"
#include "Inventory.h"

namespace jkx {

bool PickupHolocronSP( idActor &actor, const idDict &item ) {
	const int power = item.GetInt( "holocron_power", "-1" );
	if ( power < 0 || power > 8 || !IsLooseCampaignItem( item ) ) {
		return false;
	}
	const bool	npc	  = !actor.IsType( idPlayer::Type );
	const char *key	  = power == 8			? ( npc ? "force_saber_throw_level" : "saber_throw" )
						: npc && power == 5 ? "force_telepathy_level"
											: ForceBinding( power ).powerLevelKey;
	const int	count = item.GetInt( "count" );
	const int	level = actor.spawnArgs.GetInt( key );
	const int	known = actor.spawnArgs.GetInt( "holocron_known" );
	// Raven's Pickup_Holocron still consumes invalid or redundant grants.
	// An explicit zero can mark a power known without granting a usable rank.
	if ( count < 0 || count >= 4 ) {
		gameLocal.Warning( "Pickup_Holocron: count %d not in valid range", count );
	}
	if ( LearnHolocronSP( count, level, level > 0 || ( known & ( 1 << power ) ) != 0 ) ) {
		actor.spawnArgs.SetInt( key, count );
		actor.spawnArgs.SetInt( "holocron_known", known | ( 1 << power ) );
		idPlayer *viewer = npc ? gameLocal.GetLocalPlayer( ) : static_cast<idPlayer *>( &actor );
		if ( viewer && jkxClassicHud::ClassicHudActive( ) ) {
			viewer->spawnArgs.SetBool( "pending_objective_notice", true );
			viewer->spawnArgs.Set( "datapad_power_update",
								   power == 8 ? "saber_throw" : ForceBinding( power ).powerLevelKey );
			UpdateObjectiveNotice( *viewer );
		}
	}
	return true;
}

bool IsLooseCampaignItem( const idDict &item ) {
	// Loose items use the retail axis-aligned hull for both floor placement
	// and pickup. Racks, drops and keys carried by corpses have distinct owners.
	return gameLocal.CampaignTitle( ) != TITLE_UNSET && item.GetBool( "campaign_pickup" ) &&
		   !item.GetBool( "dropped" ) && !item.FindKey( "npcDropTime" ) && !item.FindKey( "rack_parent" ) &&
		   !item.FindKey( "corpse_key" );
}

bool CanPickUpWeapons( const char *kind, bool academy ) {
	// Touch_Item excludes these classes even for explicitly flagged pickups.
	static const char *const excluded[] = { "atst",		"gonk", "mark1", "mark2",  "mouse",	 "probe",
											"protocol", "r2d2", "r5d2",	 "seeker", "remote", "sentry" };
	for ( const char *name : excluded ) {
		if ( !idStr::Icmp( kind, name ) ) {
			return false;
		}
	}
	return !academy || ( idStr::Icmp( kind, "rancor" ) && idStr::Icmp( kind, "wampa" ) && idStr::Icmp( kind, "jawa" ) &&
						 idStr::Icmp( kind, "ugnaught" ) );
}

bool PickupActorSP( idActor &actor ) {
	bool walker = false;
	if ( actor.IsType( idPlayer::Type ) ) {
		rvVehicle *ride = static_cast<idPlayer &>( actor ).GetVehicleController( ).GetVehicle( );
		walker = ride && ride->IsType( jkxMount::Type ) && ride->spawnArgs.GetBool( "legacy_walker" );
	}
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	return PickupActorSP( actor.health, walker, !CanPickUpWeapons( actor.spawnArgs.GetString( "npc_class" ), academy ) );
}

bool CanGiveItemSP( idActor &actor, const idItem &item, int flags ) {
	if ( !PickupActorSP( actor ) ) {
		return false;
	}
	const int		  now	= gameLocal.time;
	const gameTitle_t title = actor.GetGameTitle( );
	const char		 *team	= item.spawnArgs.GetString( "source_team" );
	if ( title == GAME_JK3 && *team ) {
		if ( !idStr::Icmpn( team, "TEAM_", 5 ) ) {
			team += 5;
		}
		const char *expected = actor.team == TEAM_MARINE ? "player" : actor.team == TEAM_STROGG ? "enemy" : "neutral";
		if ( idStr::Icmp( expected, team ) ) {
			return false;
		}
	}
	const campaignControl_t control	  = CampaignControl( GameVariant( title, false ), actor.health, false, now,
														 actor.spawnArgs.GetInt( "force_grip_until" ),
														 actor.spawnArgs.GetInt( "force_drain_grabbed" ) );
	const idAnimBlend	   &legs	  = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char			   *clip	  = legs.AnimFullName( );
	const int				remaining = legs.GetEndTime( ) - now;
	// PM_InKnockDown also covers get-ups. Touch_Item deliberately allows those.
	const bool down = !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) ||
					  ( title == GAME_JK3 && ( !idStr::Icmp( clip, "BOTH_RELEASED" ) ||
											   ( remaining < 550 && !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) ||
											   ( remaining < 300 && !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ) ) ) );
	if ( !actor.IsType( idPlayer::Type ) ) {
		return !control.held && !down && now >= actor.spawnArgs.GetInt( "damageMoveUntil" ) &&
			   now >= actor.spawnArgs.GetInt( "dodgeMoveUntil" );
	}
	idPlayer			   &client	= static_cast<idPlayer &>( actor );
	const idPhysics_Player *physics = static_cast<idPhysics_Player *>( client.GetPlayerPhysics( ) );
	return TargetGivePlayerSP( title, flags, ( client.usercmd.buttons & BUTTON_USE ) != 0, physics->GetMovementTime( ),
							   control.held, down );
}

const char *HoldableCounterSP( const idDict &item, const char *source ) {
	if ( item.GetBool( "inv_bacta" ) || !idStr::Icmp( source, "item_bacta" ) ) {
		return "bacta_count";
	}
	if ( !idStr::Icmp( item.GetString( "inv_name" ), "#str_981128" ) || !idStr::Icmp( source, "item_la_goggles" ) ) {
		return "goggles_count";
	}
	if ( item.GetBool( "inv_binoculars" ) || !idStr::Icmp( source, "item_binoculars" ) ) {
		return "binoculars_count";
	}
	if ( item.GetBool( "inv_sentry" ) || !idStr::Icmp( source, "item_sentry_gun" ) ) {
		return "sentry_count";
	}
	return item.GetBool( "inv_seeker" ) || !idStr::Icmp( source, "item_seeker" ) ? "seeker_count" : NULL;
}

static const char *PlayerHoldableSP( const idDict &item ) {
	return HoldableCounterSP( item, item.GetString( "source_classname",
							item.GetString( "source_class", item.GetString( "classname" ) ) ) );
}

int CountHoldableSP( const idPlayer &player, const char *counter ) {
	// ClientSpawn supplies Outcast binoculars before the first pickup.
	int count = player.GetGameTitle( ) == GAME_JK2 && !idStr::Cmp( counter, "binoculars_count" ) ? 1 : 0;
	for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
		const char *held = PlayerHoldableSP( *player.inventory.items[ i ] );
		if ( held && !idStr::Cmp( counter, held ) ) {
			++count;
		}
	}
	return count;
}

int InventoryCountSP( const idPlayer &player, int slot ) {
	static const char *const counters[] = { "binoculars_count", "bacta_count", "goggles_count", "sentry_count",
											"seeker_count" };
	if ( slot < 0 || slot >= CLASSIC_SP_ITEM_COUNT ) {
		return 0;
	}
	if ( slot < 5 ) {
		return slot >= 3 ? player.spawnArgs.GetInt( counters[ slot ] ) : CountHoldableSP( player, counters[ slot ] );
	}
	// Both games put the two key tags after the usable items. They can be
	// inspected and selected even though Cmd_UseInventory_f ignores them.
	int count = 0;
	for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
		const idDict &item = *player.inventory.items[ i ];
		if ( slot == 5 ? GoodieKey( item ) : *SecurityKeyName( item ) != '\0' ) {
			++count;
		}
	}
	return count;
}

bool HasHoldableSP( const idPlayer &player, int slot ) {
	return InventoryCountSP( player, slot ) > 0;
}

void SelectHoldableSP( idPlayer &player, int step ) {
	int &selection = player.classicSelector.item;
	if ( step == 0 && HasHoldableSP( player, selection ) ) {
		return;
	}
	int index = 0;
	while ( index < CLASSIC_SP_ITEM_COUNT && InventorySlotSP( index ) != selection ) {
		++index;
	}
	for ( int i = 0; i < CLASSIC_SP_ITEM_COUNT; ++i ) {
		index = ( index + ( step < 0 ? CLASSIC_SP_ITEM_COUNT - 1 : 1 ) ) % CLASSIC_SP_ITEM_COUNT;
		if ( HasHoldableSP( player, InventorySlotSP( index ) ) ) {
			selection = InventorySlotSP( index );
			return;
		}
	}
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
