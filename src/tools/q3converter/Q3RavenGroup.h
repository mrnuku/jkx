// Copyright (C) 2026 JKX
#pragma once

#include "../../idlib/Lexer.h"

namespace q3converter {

// ReadRavenList starts just after '['. GetTopValue consumers may retain
// only the first entry, but must still consume and validate the rest.
bool ReadRavenList( idLexer &lexer, idStr *values, int capacity, int &count, bool firstOnly = false );
bool ReadRavenValues( idLexer &lexer, idStr *values, int capacity, int &count );

// Both arena mission and personality readers use LEXFL_ONLYSTRINGS.
// Its braces are names, not the punctuation SkipBracedSection expects.
// The caller consumed the opening brace. Never expose a nested namesake.
inline bool SkipRavenGroup( idLexer &lexer ) {
	int		depth = 1;
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token.type == TT_NAME ) {
			if ( token == "{" ) {
				++depth;
			} else if ( token == "}" && !--depth ) {
				return !lexer.HadError( );
			}
		}
	}
	return false;
}

} // namespace q3converter
