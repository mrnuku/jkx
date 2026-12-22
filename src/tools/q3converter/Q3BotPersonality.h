#pragma once

#include "Q3RavenGroup.h"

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

inline bool ReadBotPersonality( idLexer &lexer, idStr &decl ) {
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
	decl += fields;
	return true;
}

} // namespace q3converter
