// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
void FocusMatrixJK3SP( idPlayer &player, idEntity &enemy );
bool MatrixFocusViewJK3SP( idPlayer &player, float &range, float &angle );
void MatrixViewSP( idPlayer &player, float baseRange, float &range, float &angle, float &pitchOffset );
}
