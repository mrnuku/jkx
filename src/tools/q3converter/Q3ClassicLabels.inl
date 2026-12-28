// Copyright (C) 2026 JKX
// Keep the published IDs stable. The first five keys are menu captions;
// the rest belong to the campaign inventory, Force and weapon tables.
bool ReadClassicLabels( assetSet_t &assets, const char *language, idStr &definition, idStr &output ) {
	static const char *const keys[] = { "DATAPADTITLE",
										"DP_MISSION",
										"WEAPONS",
										"DP_FORCE",
										"RESUME",
										"OBJECTIVES",
										"OBJNONE",
										"NONE",
										"ITEM_BINOCULARS",
										"ITEM_BACTA",
										"ITEM_LA_GOGGLES",
										"ITEM_SECURITY_KEY",
										"ITEM_GOODIE_KEY",
										"WEAPON_SABER",
										"WEAPON_BRYAR_PISTOL",
										"WEAPON_BLASTER",
										"WEAPON_DISRUPTOR",
										"WEAPON_BOWCASTER",
										"WEAPON_REPEATER",
										"WEAPON_DEMP2",
										"WEAPON_FLECHETTE",
										"WEAPON_ROCKET_LAUNCHER",
										"WEAPON_THERMAL",
										"WEAPON_TRIP_MINE",
										"WEAPON_DET_PACK",
										"WEAPON_STUN_BATON",
										"SABER_DESC",
										"BLASTER_PISTOL_DESC",
										"BLASTER_RIFLE_DESC",
										"DISRUPTOR_RIFLE_DESC",
										"BOWCASTER_DESC",
										"HEAVYREPEATER_DESC",
										"DEMP2_DESC",
										"FLECHETTE_DESC",
										"MERR_SONN_DESC",
										"THERMAL_DETONATOR_DESC",
										"TRIP_MINE_DESC",
										"DET_PACK_DESC",
										"STUN_BATON_DESC",
										"HEAL2",
										"FORCE_HEAL_DESC",
										"FORCE_HEAL_LVL1_DESC",
										"FORCE_HEAL_LVL2_DESC",
										"FORCE_HEAL_LVL3_DESC",
										"SPEED2",
										"FORCE_SPEED_DESC",
										"FORCE_SPEED_LVL1_DESC",
										"FORCE_SPEED_LVL2_DESC",
										"FORCE_SPEED_LVL3_DESC",
										"PUSH2",
										"FORCE_PUSH_DESC",
										"FORCE_PUSH_LVL1_DESC",
										"FORCE_PUSH_LVL2_DESC",
										"FORCE_PUSH_LVL3_DESC",
										"PULL2",
										"FORCE_PULL_DESC",
										"FORCE_PULL_LVL1_DESC",
										"FORCE_PULL_LVL2_DESC",
										"FORCE_PULL_LVL3_DESC",
										"MINDTRICK2",
										"FORCE_MIND_TRICK_DESC",
										"FORCE_MIND_TRICK_LVL1_DESC",
										"FORCE_MIND_TRICK_LVL2_DESC",
										"FORCE_MIND_TRICK_LVL3_DESC",
										"GRIP2",
										"FORCE_GRIP_DESC",
										"FORCE_GRIP_LVL1_DESC",
										"FORCE_GRIP_LVL2_DESC",
										"FORCE_GRIP_LVL3_DESC",
										"LIGHTNING2",
										"FORCE_LIGHTNING_DESC",
										"FORCE_LIGHTNING_LVL1_DESC",
										"FORCE_LIGHTNING_LVL2_DESC",
										"FORCE_LIGHTNING_LVL3_DESC",
										"JUMP2",
										"FORCE_JUMP_DESC",
										"FORCE_JUMP_LVL1_DESC",
										"FORCE_JUMP_LVL2_DESC",
										"FORCE_JUMP_LVL3_DESC",
										"SABER_OFFENSE2",
										"FORCE_SABER_OFFENSE_DESC",
										"FORCE_SABER_OFFENSE_LVL1_DESC",
										"FORCE_SABER_OFFENSE_LVL2_DESC",
										"FORCE_SABER_OFFENSE_LVL3_DESC",
										"SABER_DEFENSE2",
										"FORCE_SABER_DEFENSE_DESC",
										"FORCE_SABER_DEFENSE_LVL1_DESC",
										"FORCE_SABER_DEFENSE_LVL2_DESC",
										"FORCE_SABER_DEFENSE_LVL3_DESC",
										"SABER_THROW2",
										"FORCE_SABER_THROW_DESC",
										"FORCE_SABER_THROW_LVL1_DESC",
										"FORCE_SABER_THROW_LVL2_DESC",
										"FORCE_SABER_THROW_LVL3_DESC",
										"WEAPON_BLASTER_PISTOL",
										"NEW_BLASTER_PISTOL_DESC",
										"ITEM_SENTRY_GUN",
										"PORTABLE_SENTRY_DESC",
										"WEAPON_CONCUSSION_RIFLE",
										"CONCUSSION_DESC",
										"WEAPON_MELEE",
										"ITEM_SEEKER",
										"EMPTY_INV",
										"ABSORB2",
										"PROTECT2",
										"SEEING2",
										"DRAIN2",
										"DARK_RAGE2",
										"FORCE_SENSE_DESC",
										"FORCE_SENSE_LVL1_DESC",
										"FORCE_SENSE_LVL2_DESC",
										"FORCE_SENSE_LVL3_DESC" };
	constexpr int			 count	= sizeof( keys ) / sizeof( keys[ 0 ] );
	static_assert( count == 112 );
	const bool english = !idStr::Cmp( language, "english" );
	for ( int tableIndex = 0; tableIndex < 2; ++tableIndex ) {
		const int	start = tableIndex ? 5 : 0;
		const int	size  = start ? count - 5 : 5;
		const char *table = start ? "sp_ingame" : "menus";
		idDict		values;
		idDict		fallback;
		if ( !StringTable( assets, language, table, values, keys + start, size ) ||
			 ( !english && !StringTable( assets, "english", table, fallback, keys + start, size ) ) ) {
			return false;
		}
		for ( int i = start; i < start + size; ++i ) {
			const char *key = keys[ i ];
			// The separate holdable table already owns 91200102 through 91200106.
			const int label = i < 102 ? 91200000 + i : 91200107 + i - 102;
			if ( english ) {
				definition += va( "\"%s\" \"#str_%d\"\n", key, label );
			}
			idStr value = values.GetString( key );
			value.StripLeading( ' ' );
			value.StripLeading( '\t' );
			value.StripTrailingWhitespace( );
			if ( value.IsEmpty( ) ) {
				value = fallback.GetString( key );
			}
			value.Replace( "\\\"", "\"" );
			if ( !AddString( output, label, value ) ) {
				return false;
			}
		}
	}
	output.Replace( "\\\\n", "\\n" );
	return true;
}
