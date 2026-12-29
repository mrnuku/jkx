// Copyright (C) 2026 JKX
#include "../sp/NPCInventory.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "../weapon/SaberPickup.h"

// Ordinary infantry have no Jedi combat controller. Keep their attachment
// references in the same saved spawn dictionary as the off-hand saber.
void jkxNPC::ClearPickupHilts( ) {
	spawnArgs.Delete( "scriptBladeMask" );
	for ( auto &blade : scriptBlades ) {
		blade.reset( );
	}
	const char *const keys[] = { "pickupHilt", "offhandHilt" };
	for ( const char *key : keys ) {
		idEntityPtr<idAnimatedEntity> weapon;
		weapon.SetSpawnId( spawnArgs.GetInt( key ) );
		if ( weapon.GetEntity( ) && weapon.GetEntity( )->GetBindMaster( ) == this ) {
			weapon.GetEntity( )->Hide( );
			weapon.GetEntity( )->PostEventMS( &EV_Remove, 0 );
		}
		spawnArgs.Delete( key );
	}
	spawnArgs.Delete( "secondBladeIndex" );
	spawnArgs.Delete( "wristHilts" );
}

void jkxJedi::RefreshPickupHilts( bool equip ) {
	ClearThrownSaber( );
	presentation.Clear( );
	secondBlade.Clear( );
	saberMoves.ResetBladeSample( 0 );
	saberMoves.ResetBladeSample( 1 );
	saberMoves.ResetBladeSample( 8 );
	if ( hilt.GetEntity( ) && hilt.GetEntity( )->GetBindMaster( ) == this ) {
		hilt.GetEntity( )->Hide( );
		hilt.GetEntity( )->PostEventMS( &EV_Remove, 0 );
	}
	ClearPickupHilts( );
	hilt = NULL;
	if ( !spawnArgs.GetBool( "saber_equipped" ) ) {
		return;
	}
	hilt = CreateSaberHilts( );
	if ( AcademyBehavior( ) ) {
		saberAnimLevel = FixedSaberStyle( );
		spawnArgs.SetInt( "saberAnimLevel", saberAnimLevel );
	}
	if ( equip ) {
		IgniteBlade( NULL, false );
	}
}

void jkxNPC::ReleasePickupSaber( ) {
	if ( !spawnArgs.FindKey( "pickupNoRanged" ) ) {
		return;
	}
	spawnArgs.SetBool( "saber_equipped", false );
	spawnArgs.SetBool( "saber_active", false );
	spawnArgs.SetBool( "no_ranged_fire", spawnArgs.GetBool( "pickupNoRanged" ) );
	spawnArgs.Delete( "pickupNoRanged" );
	spawnArgs.Set( "npc_weapon", "wp_none" );
	if ( IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( this )->RefreshPickupHilts( false );
	} else {
		ClearPickupHilts( );
	}
}

static void SetNPCBladeTint( idDict &args ) {
	if ( args.FindKey( "sab_color1_1" ) ) {
		args.SetVector( "saber_tint", jkx::SaberNameTint( args.GetString( "sab_color1_1" ) ) );
	}
	const char *second = args.FindKey( "saber2" ) ? "sab_color2_1" : "sab_color1_2";
	if ( args.FindKey( second ) ) {
		args.SetVector( "saber_tint2", jkx::SaberNameTint( args.GetString( second ) ) );
	} else {
		args.Delete( "saber_tint2" );
	}
}

// Resolve random once, while equipping the NPC. G_DropSaberItem takes
// the actual color of blade zero, never another draw from the .sab.
static void InitNPCBladeColorsJK3( idDict &args ) {
	for ( int slot = 1; slot <= 2; ++slot ) {
		const idDict *hilt = jkx::SaberDefinition( args.GetString( slot == 1 ? "saber" : "saber2" ) );
		if ( !jkx::ValidHilt( hilt ) || args.FindKey( va( "sab_color%d_1", slot ) ) ) {
			continue;
		}
		const char *key = jkx::NPCBladeColorKeyJK3( slot );
		idDict		overrides;
		if ( args.FindKey( key ) ) {
			overrides.Set( "saberColor", args.GetString( key ) );
		}
		jkx::PickupSaberColorsJK3( args, overrides, hilt, slot );
		for ( int blade = 2; blade <= hilt->GetInt( "numBlades", "1" ); ++blade ) {
			const char *color = args.GetString( va( "%s%d", key, blade ) );
			if ( *color ) {
				args.Set( va( "sab_color%d_%d", slot, blade ), jkx::PickupSaberColorJK3( color ) );
			}
		}
	}
	SetNPCBladeTint( args );
}

void jkxJedi::ClearOffhandBladeJK3( ) {
	if ( spawnArgs.GetInt( "secondBladeIndex" ) == 8 ) {
		secondBlade.Clear( );
		spawnArgs.Delete( "secondBladeIndex" );
	}
	jkxSaberMoveController::InvalidateHeldPose( *this, false, true );
	SetMatchedSaberStyleSP( jkx::RemoveHiltStyleSP( saberAnimLevel, spawnArgs.GetInt( "saberStylesKnown" ) ) );
	spawnArgs.SetInt( "saber_style", saberAnimLevel );
}

void jkxNPC::RemoveScriptOffhandJK3( ) {
	// WP_RemoveSaber leaves the first hilt (including a staff's second
	// blade) alone. The left-hand scepter uses the same attachment slot.
	if ( !spawnArgs.GetBool( "scepter" ) ) {
		idEntityPtr<idAnimatedEntity> left;
		left.SetSpawnId( spawnArgs.GetInt( "offhandHilt" ) );
		if ( left.GetEntity( ) && left.GetEntity( )->GetBindMaster( ) == this ) {
			left.GetEntity( )->Hide( );
			left.GetEntity( )->PostEventMS( &EV_Remove, 0 );
		}
		spawnArgs.Delete( "offhandHilt" );
		spawnArgs.SetInt( "wristHilts", spawnArgs.GetInt( "wristHilts" ) & ~2 );
	}
	spawnArgs.Delete( "saber2" );
	for ( int i = 1; i <= 8; ++i ) {
		spawnArgs.Delete( va( "sab_color2_%d", i ) );
	}
	SetNPCBladeTint( spawnArgs );
	if ( IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( this )->ClearOffhandBladeJK3( );
	} else if ( spawnArgs.GetInt( "secondBladeIndex" ) == 8 ) {
		spawnArgs.Delete( "secondBladeIndex" );
	}
}

void jkxNPC::RefreshScriptSaberJK3( int slot, bool remove ) {
	if ( remove && slot == 2 ) {
		RemoveScriptOffhandJK3( );
		return;
	}
	const bool jedi = IsType( jkxJedi::Type );
	if ( remove ) {
		RemoveScriptOffhandJK3( );
		spawnArgs.SetBool( "saber_equipped", false );
		spawnArgs.SetBool( "saber_active", false );
		spawnArgs.SetInt( "sab_maxChain", 0 );
		spawnArgs.SetBool( "sithSword", false );
		spawnArgs.Delete( "saber_tint" );
	} else {
		SetNPCBladeTint( spawnArgs );
		const int style = NPCProfileStyleJK3(
			spawnArgs, spawnArgs.GetInt( "saberAnimLevel", spawnArgs.GetString( "saber_style", "1" ) ) );
		spawnArgs.SetInt( "saber_style", style );
		spawnArgs.SetBool( "saber_equipped", true );
		spawnArgs.SetBool( "saber_active", true );
	}
	// This is an equipment change, not Pickup_Weapon. Never grant ammo or
	// replace the scripted NPC's weapon selection or behavior.
	if ( jedi ) {
		static_cast<jkxJedi *>( this )->RefreshPickupHilts( false );
	} else {
		ClearPickupHilts( );
		if ( !remove ) {
			idAnimatedEntity *weapon = CreateSaberHilts( );
			if ( weapon ) {
				spawnArgs.SetInt( "pickupHilt", gameLocal.GetSpawnId( weapon ) );
			}
		}
	}
}

static bool SelectNPCHiltJK3( idDict &args, const idDict &item, bool had ) {
	const char	 *type		 = item.GetString( "saberType" );
	const bool	  player	 = !idStr::Icmp( type, "player" );
	const char	 *first		 = player ? cvarSystem->GetCVarString( "g_saber" ) : type;
	const idDict *definition = jkx::SaberDefinition( first );
	if ( !jkx::ValidHilt( definition ) ) {
		// Pickup_Weapon already granted the weapon before parsing a named hilt.
		return false;
	}
	const idDict *primary = jkx::SaberDefinition( args.GetString( "saber", "reborn" ) );
	const bool	  replace =
		player || jkx::ReplacePrimarySaberJK3( had, item.GetBool( "saberSolo" ), definition->GetBool( "twoHanded" ),
											   primary && primary->GetBool( "twoHanded" ) );
	const char *second = player ? cvarSystem->GetCVarString( "g_saber2" ) : replace ? "" : type;
	if ( !idStr::Icmp( second, "none" ) || !idStr::Icmp( second, "NULL" ) ) {
		second = "";
	}
	if ( replace ) {
		primary = definition;
	}
	const idDict *offhand = jkx::SaberDefinition( second );
	if ( !jkx::ValidHilt( primary ) ||
		 ( *second && ( !jkx::ValidHilt( offhand ) || primary->GetBool( "twoHanded" ) ||
						offhand->GetBool( "twoHanded" ) || offhand->GetBool( "notInOffhand" ) ) ) ) {
		return false;
	}
	if ( replace ) {
		args.Set( "saber", first );
	}
	if ( *second ) {
		args.Set( "saber2", second );
	} else {
		args.Delete( "saber2" );
	}
	for ( int slot = replace ? 1 : 2; slot <= 2; ++slot ) {
		for ( int blade = 1; blade <= 8; ++blade ) {
			args.Delete( va( "sab_color%d_%d", slot, blade ) );
		}
	}
	if ( player ) {
		for ( int slot = 1; slot <= 2; ++slot ) {
			const idDict *def	= slot == 1 ? primary : offhand;
			const char	 *color = cvarSystem->GetCVarString( slot == 1 ? "g_saber_color" : "g_saber2_color" );
			for ( int blade = 1; def && blade <= def->GetInt( "numBlades", "1" ); ++blade ) {
				args.Set( va( "sab_color%d_%d", slot, blade ), color );
			}
		}
	} else {
		// The initial parse chooses a hand, the second rolls the actual color.
		jkx::PickupSaberColorJK3( definition->GetString( "saberColor", "red" ) );
		jkx::PickupSaberColorsJK3( args, item, definition, replace ? 1 : 2 );
	}
	SetNPCBladeTint( args );
	if ( !args.FindKey( "pickupSingleStyle" ) ) {
		args.SetInt( "pickupSingleStyle", idMath::ClampInt( 1, 5, args.GetInt( "saber_style", "1" ) ) );
	}
	const int style = NPCProfileStyleJK3( args, args.GetInt( "pickupSingleStyle" ) );
	args.SetInt( "saber_style", style );
	args.SetInt( "saberStylesKnown", args.GetInt( "saberStylesKnown" ) | jkx::StyleBitSP( style ) );
	return true;
}

void jkxNPC::PickupSaberSP( const idDict &item ) {
	const int  bit	   = jkx::NPCWeaponBit( jkx::weapon_t::WP_SABER );
	const int  weapons = spawnArgs.GetInt( "npc_weapons" );
	const bool held	   = spawnArgs.GetBool( "saber_equipped" );
	const bool had	   = held || ( weapons & bit ) != 0;
	const bool equip   = !held && ( spawnArgs.GetBool( "weapon_none" ) ||
									( !idStr::Icmp( spawnArgs.GetString( "npc_weapon" ), "wp_none" ) &&
									  jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE ) );
	const bool jedi	   = IsType( jkxJedi::Type );
	const bool academy = AcademyBehavior( );
	const bool changed = academy && ( !had || item.FindKey( "saberType" ) ) && SelectNPCHiltJK3( spawnArgs, item, had );
	spawnArgs.SetInt( "npc_weapons", weapons | bit );
	// Both release builds only switch from WP_NONE. OpenJK Academy later
	// forced an immediate switch even for an armed recipient.
	if ( equip || ( held && changed ) ) {
		if ( equip ) {
			RemoveGunAttachments( );
			spawnArgs.SetBool( "weapon_none", false );
			spawnArgs.SetBool( "saber_equipped", true );
			spawnArgs.Set( "npc_weapon", "wp_saber" );
			ChangeWeaponSP( "saber" );
			spawnArgs.SetBool( "pickupNoRanged", spawnArgs.GetBool( "no_ranged_fire" ) );
			spawnArgs.SetBool( "no_ranged_fire", true );
		}
		if ( jedi ) {
			static_cast<jkxJedi *>( this )->RefreshPickupHilts( equip );
		} else {
			ClearPickupHilts( );
			spawnArgs.SetBool( "saber_active", true );
			idAnimatedEntity *weapon = CreateSaberHilts( );
			if ( weapon ) {
				spawnArgs.SetInt( "pickupHilt", gameLocal.GetSpawnId( weapon ) );
			}
		}
	}
	const int amount = item.GetBool( "dropped" ) ? item.GetInt( "count" ) : 50;
	if ( amount ) {
		// Saber ownership succeeds even if Add_Ammo cannot grant more Force.
		GiveForceAmmoSP( amount, 0 );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "NPC_SABER_GIVE actor=%s had=%d equip=%d primary=%s second=%s\n", GetName( ), int( had ),
						  int( equip ), spawnArgs.GetString( "saber", "reborn" ),
						  spawnArgs.GetString( "saber2", "none" ) );
	}
}
