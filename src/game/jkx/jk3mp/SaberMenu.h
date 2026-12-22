#pragma once

namespace jkx {
struct saberMenu_t {
	void Open( );
	void Cycle( int row, int direction );
	bool Apply( );
	const char *Value( int row ) const;
	const char *Hilt( int row, int offset ) const;
	int Category( ) const;

private:
	int HiltIndex( int row, int offset, bool wrap ) const;
	int primary		= 0;
	int secondary	= 0;
	int colors[ 2 ] = { 4, 4 };
	int available	= 0;
};

const saberMenu_t *CurrentSaberMenuMP( int &row, bool &rejected );
} // namespace jkx
