#pragma once

namespace jkx {
constexpr int chatSlotsJK3MP = 5;

constexpr bool AcceptChatMP( bool teamOnly, bool team ) {
	return !teamOnly || team;
}

constexpr int ChatBreakJK3MP( int start, int cursor, int space ) {
	return space > start ? space : cursor;
}

constexpr float ChatTopJK3MP( bool board, int height, int lines ) {
	return ( board ? 475.f : float( height ) ) - 13.f * lines;
}

constexpr int VoteSecondsMP( int end, int now ) {
	return end > now ? ( end - now ) / 1000 : 0;
}
}
