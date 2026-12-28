// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int chatSlotsJK3MP = 5;

constexpr int TeamChatRowsJK2MP( int height, int duration ) {
	return height < 1 || duration <= 0 ? 0 : height > 8 ? 8 : height;
}

constexpr bool AcceptChatMP( bool teamOnly, bool team ) {
	return !teamOnly || team;
}

constexpr int ChatBreakMP( int start, int cursor, int space ) {
	return space > start ? space : cursor;
}

constexpr float ChatTopJK3MP( bool board, int height, int lines ) {
	return ( board ? 475.f : float( height ) ) - 13.f * lines;
}

constexpr int VoteSecondsMP( int end, int now ) {
	return end > now ? ( end - now ) / 1000 : 0;
}
}
