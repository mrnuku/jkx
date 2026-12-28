// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/UsablePolicy.h"

static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK2SP, true, false ) == jkx::usableDamage_t::HEALTH );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK2SP, true, true ) == jkx::usableDamage_t::HEALTH );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK3SP, true, false ) == jkx::usableDamage_t::PAIN_TARGET );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK3SP, false, false ) == jkx::usableDamage_t::HEALTH );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK3SP, true, true ) == jkx::usableDamage_t::HEALTH );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK2MP, false, false ) == jkx::usableDamage_t::USE );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK2MP, false, true ) == jkx::usableDamage_t::USE );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK3MP, true, false ) == jkx::usableDamage_t::USE );
static_assert( jkx::UsableDamage( jkx::gameVariant_t::JK3MP, true, true ) == jkx::usableDamage_t::USE );
