// Copyright (C) 2026 JKX
#pragma once

class idDict;
class idStr;
class idVec3;
class idVec4;

namespace jkx {
void DrawCharacterPreviewJK3MP( const idDict &page, const idVec4 &rect, const idStr &family, const idStr &skinName,
								const idVec3 &tint );
void ClearCharacterPreviewJK3MP( );
} // namespace jkx
