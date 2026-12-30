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

constexpr float ChatTopJK3MP( bool board, int height, int lines, float step = 13.f, float dialHeight = 0.f ) {
	const float limit  = 480.f - dialHeight - 4.f;
	const float bottom = dialHeight > 0 && height > limit ? limit : float( height );
	return ( board ? 475.f : bottom ) - step * lines;
}

constexpr int VoteSecondsMP( int end, int now ) {
	return end > now ? ( end - now ) / 1000 : 0;
}
}
