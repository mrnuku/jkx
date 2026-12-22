#pragma once

#include "../../idlib/Lexer.h"

namespace q3converter {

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
