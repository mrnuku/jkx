// Copyright (C) 2026 JKX
#pragma once

#include "Q3RavenGroup.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {

inline bool BotField( idStr &decl, const idStr &key, const idStr &value ) {
	if ( key.IsEmpty( ) || key.Length( ) > 96 || value.Length( ) > 512 ||
		 strspn( key, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-" ) != size_t( key.Length( ) ) ||
		 strpbrk( value, "\"\\\r\n{}" ) ) {
		return false;
	}
	decl += va( "\"%s\" \"%s\"\n", key.c_str( ), value.c_str( ) );
	return true;
}

// G_AddBot treats an explicitly empty field the same as an absent one.
inline void BotRosterDefaults( idDict &entry, bool academy ) {
	const char *const fields[][ 2 ] = { { "model", academy ? "kyle/default" : "visor/default" },
										{ "personality", "botfiles/default.jkb" },
										{ "gender", "male" },
										{ "color1", "4" },
										{ "color2", academy ? "4" : "5" },
										{ "saber1", "single_1" },
										{ "saber2", "none" } };
	for ( const char *const *field : fields ) {
		if ( !*entry.GetString( field[ 0 ] ) && ( academy || idStr::Icmpn( field[ 0 ], "saber", 5 ) ) ) {
			entry.Set( field[ 0 ], field[ 1 ] );
		}
	}
}

// Both G_LoadBotsFromFile implementations reserve the last byte for NUL.
constexpr int botRosterBytes = 8192;
constexpr int botRosterLimit = 1024;

inline bool ReadBotRoster( idLexer &lexer, bool academy, idList<idDict> &profiles, idDict &ids ) {
	idToken open;
	while ( lexer.ReadToken( &open ) ) {
		if ( open != "{" ) {
			return false;
		}
		idDict entry;
		while ( !lexer.CheckTokenString( "}" ) ) {
			idToken key;
			idToken value;
			if ( !lexer.ReadToken( &key ) || key.IsEmpty( ) || key == "{" || !lexer.ReadTokenOnLine( &value ) ||
				 value == "{" || value == "}" ) {
				return false;
			}
			entry.Set( key, value );
		}
		idStr id = entry.GetString( "name" );
		// The shipped Outcast list ends with a marker. Subsequent .bot
		// files are independent lists, so stop only this source.
		if ( id == "@STOPHERE" ) {
			break;
		}
		if ( academy ) {
			id.Replace( " ", "_" );
		}
		// Runtime profile lookup and the declaration manager ignore case.
		// Distinct display names must not overwrite the same generated body.
		if ( profiles.Num( ) >= botRosterLimit || !idGameDirPolicy::IsPortableSegment( id ) || ids.FindKey( id ) ) {
			return false;
		}
		BotRosterDefaults( entry, academy );
		entry.Set( "id", id );
		ids.SetInt( id, profiles.Append( entry ) );
	}
	return !lexer.HadError( );
}

inline bool ReadBotPersonality( idLexer &lexer, idStr &decl ) {
	// BotAISetupClient seeds the weapon table before BotUtilizePersonality
	// applies authored overrides. A missing field differs from a zero weight.
	static const char *const weights[][ 2 ] = {
		{ "WP_STUN_BATON", "1" }, { "WP_SABER", "10" },			  { "WP_BRYAR_PISTOL", "11" }, { "WP_BLASTER", "12" },
		{ "WP_DISRUPTOR", "13" }, { "WP_BOWCASTER", "14" },		  { "WP_REPEATER", "15" },	   { "WP_DEMP2", "16" },
		{ "WP_FLECHETTE", "17" }, { "WP_ROCKET_LAUNCHER", "18" }, { "WP_THERMAL", "14" },	   { "WP_TRIP_MINE", "0" },
		{ "WP_DET_PACK", "0" } };
	static const char *const general[][ 2 ] = { { "reflex", "100" },		{ "accuracy", "10" },
												{ "turnspeed", "0.01" },	{ "turnspeed_combat", "0.05" },
												{ "maxturn", "360" },		{ "perfectaim", "0" },
												{ "chatability", "0" },		{ "chatfrequency", "5" },
												{ "hatelevel", "3" },		{ "camper", "0" },
												{ "saberspecialist", "0" }, { "forceinfo", "5-1-000000000000000000" } };
	idDict					 defaults;
	for ( const char *const *field : general ) {
		defaults.Set( field[ 0 ], field[ 1 ] );
	}
	for ( const char *const *field : weights ) {
		defaults.Set( field[ 0 ], field[ 1 ] );
	}
	idToken group;
	idDict	seen;
	idStr	fields;
	bool	chat = false;
	while ( lexer.ReadToken( &group ) ) {
		if ( group == "BEGIN_CHAT_GROUPS" ) {
			chat = true;
			continue;
		}
		// Keep JKX support for two shipped spellings missed by ai_util.c's
		// exact group lookup: "Beloved Killed" and singular attachment.
		if ( chat && group == "Beloved" && lexer.CheckTokenString( "Killed" ) ) {
			group = "BelovedKilled";
		}
		if ( group == "{" || group == "}" || !lexer.ExpectTokenString( "{" ) ) {
			return false;
		}
		const bool	attachment = group == "EmotionalAttachment" || group == "EmotionalAttachments";
		const bool	known	   = chat || attachment || group == "GeneralBotInfo" || group == "BotWeaponWeights";
		const idStr section	   = chat		  ? idStr( "chat_" ) + group
								 : attachment ? idStr( "EmotionalAttachments" )
											  : idStr( group );
		// GetValueGroup stops at the first matching block. An unrelated
		// section must not publish fields or hide a later real sibling.
		if ( !known || seen.FindKey( section ) ) {
			if ( !SkipRavenGroup( lexer ) ) {
				return false;
			}
			continue;
		}
		seen.SetBool( section, true );
		idDict keys;
		int	   lines = 0;
		while ( !lexer.CheckTokenString( "}" ) ) {
			idToken key;
			if ( !lexer.ReadToken( &key ) ) {
				return false;
			}
			if ( chat ) {
				idStr rest;
				lexer.ReadRestOfLine( rest );
				idStr text = key;
				if ( !rest.IsEmpty( ) ) {
					text += " ";
					text += rest;
				}
				text.Replace( "\x92", "'" );
				if ( !BotField( fields, va( "chat_%s_%d", group.c_str( ), lines++ ), text ) ) {
					return false;
				}
			} else {
				idToken value;
				if ( key == "{" || !lexer.ReadToken( &value ) || value == "}" ) {
					return false;
				}
				if ( value == "{" ) {
					if ( !SkipRavenGroup( lexer ) ) {
						return false;
					}
					continue;
				}
				if ( value.linesCrossed ) {
					return false;
				}
				// Retail numeric fields end at the first non-numeric suffix.
				// Consume the line after the value (Lando has a trailing backtick).
				idStr trailing;
				lexer.ReadRestOfLine( trailing );
				if ( keys.FindKey( key ) ) {
					continue;
				}
				if ( !attachment ) {
					// Keep the roster identity separate from unrecognized JKB keys.
					if ( !defaults.FindKey( key ) || ( group == "BotWeaponWeights" ) != ( !key.Icmpn( "WP_", 3 ) ) ) {
						continue;
					}
					defaults.Delete( key );
				}
				if ( !BotField( fields, attachment ? idStr( "attachment_" ) + key : idStr( key ), value ) ) {
					return false;
				}
				keys.SetBool( key, true );
			}
		}
		if ( chat && !BotField( fields, section, va( "%d", lines ) ) ) {
			return false;
		}
	}
	if ( lexer.HadError( ) ) {
		return false;
	}
	for ( int i = 0; i < defaults.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = defaults.GetKeyVal( i );
		if ( !BotField( fields, entry->GetKey( ), entry->GetValue( ) ) ) {
			return false;
		}
	}
	decl += fields;
	return true;
}

} // namespace q3converter
