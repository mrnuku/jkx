// Copyright (C) 2026 JKX
#pragma once

#include "Q3Assets.h"

namespace q3converter {
// Preserve actual disk spelling for case-sensitive filesystems. Setup requires
// a complete retail installation. Developer imports can use partial archives.
bool RetailArchives( const char *base, bool academy, idStrList &names, bool requireComplete );

class sourceIndex_t {
public:
	bool Open( const char *base, bool academy, const idStrList &mods, const bspSettings_t &limits );

	bool View( assetSet_t &view, const bspSettings_t &limits ) const {
		return view.Bind( assets, limits );
	}

	const idStrList &Names( ) const {
		return names;
	}

	assetSet_t &Assets( ) {
		return assets;
	}

private:
	idStrList  names;
	assetSet_t assets;
};
} // namespace q3converter
