// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {
void BreakableBehavior( idEntity &model, const char *key );
void BreakablePainBehavior( idEntity &model );
void BreakableTarget( idEntity &model, const char *key, idEntity *activator );
} // namespace jkx
