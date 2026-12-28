// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both releases commit a leading digit to a slot, even in "3PO".
// OpenJK Academy later required an integer and allowed a name fallback.
constexpr int CommandSlotMP( const char *text, int limit ) {
	int slot = 0;
	if ( *text < '0' || *text > '9' || limit <= 0 ) {
		return -1;
	}
	while ( *text >= '0' && *text <= '9' ) {
		const int digit = *text++ - '0';
		if ( slot > ( limit - 1 ) / 10 || ( slot == ( limit - 1 ) / 10 && digit > ( limit - 1 ) % 10 ) ) {
			return -1;
		}
		slot = slot * 10 + digit;
	}
	return slot;
}

// ClientNumberFromString sanitizes both names. ClientForString on the
// server compares the original strings case-insensitively instead.
constexpr int CommandNameCharMP( const char *&text, bool serverConsole ) {
	while ( *text ) {
		const int ch = static_cast<unsigned char>( *text++ );
		if ( !serverConsole && ch < 32 ) {
			if ( ch == 27 && *text ) {
				++text;
			}
			continue;
		}
		return ch >= 'A' && ch <= 'Z' ? ch + 'a' - 'A' : ch;
	}
	return 0;
}

constexpr bool CommandNameMatchesMP( const char *subject, const char *name, bool serverConsole ) {
	int ch = 0;
	do {
		ch = CommandNameCharMP( subject, serverConsole );
		if ( ch != CommandNameCharMP( name, serverConsole ) ) {
			return false;
		}
	} while ( ch );
	return true;
}
} // namespace jkx
