// Copyright (C) 2026 JKX
// The first 18 references follow the MP power indices. Outcast splits
// these labels across strip packages, while Academy uses one menu table.
static bool ExportForceLabels( assetSet_t &assets, bool academy, idStrList &owned, bool campaign = false ) {
	static const char *const keys[] = { "FORCE_HEAL",			"FORCE_JUMP",	   "FORCE_SPEED",
										"FORCE_PUSH",			"FORCE_PULL",	   "FORCE_MINDTRICK",
										"FORCE_GRIP",			"FORCE_LIGHTNING", "DARK_RAGE",
										"FORCE_PROTECT",		"FORCE_ABSORB",	   "FORCE_TEAM_HEAL",
										"FORCE_TEAM_REPLENISH", "FORCE_DRAIN",	   "FORCE_SIGHT",
										"SABER_ATTACK",			"SABER_DEFEND",	   "SABER_THROW",
										"FORCE_MASTERY",		"FORCE_SIDE",	   "POINTS_REMAINING",
										"APPLY_POWERS",			"DISCARD",		   "FORCEDESC_LIGHT",
										"FORCEDESC_DARK",		"FORCE_POWERS" };
	constexpr int			 count	= sizeof( keys ) / sizeof( keys[ 0 ] );
	const int				 first	= campaign ? 91200300 : academy ? 91200200 : 90066000;
	if ( academy ) {
		static const char *const roles[]	 = { "JEDI_NONJEDI", "YES", "NO" };
		const char *const languages[] = { "english", "french", "german", "spanish" };
		for ( const char *language : languages ) {
			idStr output = "{\n";
			const idStr file   = va( "strings/%s_jk3_%s.lang", language, campaign ? "selector" : "force" );
			if ( !ReadAcademyMenuLabels( assets, language, keys, campaign ? 15 : count, first, output ) ||
				 ( !campaign && !ReadAcademyMenuLabels( assets, language, roles, 3, first + count, output ) ) ) {
				return false;
			}
			output += "}\n";
			if ( campaign ? !PublishGeneratedFile( file, output.c_str( ), output.Length( ) )
						  : !PublishArenaDecl( file, output, owned ) ) {
				return false;
			}
		}
		return true;
	}
	jk2ObjectiveText_t entries[ count ];
	for ( int package = 0; package < 4; ++package ) {
		const idStr file = va( "strip/menus%d.sp", package );
		if ( !ReadJK2ObjectiveText( assets, file, entries, keys, count ) ) {
			return false;
		}
	}
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		idStr output = "{\n";
		for ( int i = 0; i < count; ++i ) {
			if ( entries[ i ].texts[ 0 ].IsEmpty( ) ) {
				return false;
			}
			if ( !entries[ i ].texts[ language ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( output, first + i, entries[ i ].texts[ language ] );
			}
		}
		if ( output.Length( ) > 2 &&
			 !PublishArenaDecl( va( "strings/%s_jk2_force.lang", jk2ObjectiveLanguages[ language ].language ),
								output + "}\n", owned ) ) {
			return false;
		}
	}
	return true;
}
