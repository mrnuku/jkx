// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idCmdArgs;
class idEntity;

namespace jkx {
void AddScore( idEntity *actor, int score );
void ScoreDeath( idActor &victim, idEntity *attacker );
void NPCScore_f( const idCmdArgs &args );
}
