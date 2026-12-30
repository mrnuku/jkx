// Copyright (C) 2026 JKX
#pragma once

class idEntity;
class idCVar;

namespace jkx {
extern idCVar d_encounterStats;
void ReportEncounterFrame( double npcThinkMs );
void SpawnReinforcements( idEntity &source, idEntity &actor );
}
