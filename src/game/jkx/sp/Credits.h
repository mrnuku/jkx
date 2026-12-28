// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool PlayClosingMovie( bool academy, bool requested ) {
	return !academy && !requested;
}

constexpr float CreditAlpha( int elapsed ) {
	return elapsed <= 0 || elapsed >= 4000 ? 0.f
		   : elapsed < 1000				   ? elapsed / 1000.f
		   : elapsed <= 3000			   ? 1.f
										   : ( 4000 - elapsed ) / 1000.f;
}

constexpr int CreditScroll( int elapsed ) {
	return ( elapsed / 1000 ) * 32 + ( elapsed % 1000 ) * 32 / 1000;
}
}
