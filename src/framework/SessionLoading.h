#pragma once

// Map declarations disable C-style escapes. Decode only the campaign
// message alphabet, with percent last so a literal "%22" stays literal.
inline idStr Session_CampaignLoadingName( const char *message ) {
	idStr text = message;
	text.Replace( "%22", "\"" );
	text.Replace( "%0A", "\n" );
	text.Replace( "%0D", "\r" );
	text.Replace( "%09", "\t" );
	text.Replace( "%25", "%" );
	return idStr( "\"" ) + text + "\"";
}
