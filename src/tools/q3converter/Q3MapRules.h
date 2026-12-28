// Copyright (C) 2026 JKX
#pragma once

// Included inside q3converter. Rules describe conversion choices only.
struct mapRule_t {
	idStr	  name;
	idStr	  kind;
	idStr	  file;
	int		  line	   = 0;
	int		  expect   = 1;
	bool	  optional = false;
	bool	  remove   = false;
	bool	  replace  = false;
	idDict	  match;
	idDict	  require;
	idDict	  set;
	idDict	  create;
	idStrList keys;
	idDict	 *claims = NULL;

	bool Error( const char *reason ) const;
	bool Claim( const char *identity ) const;
};

struct mapRules_t {
	idDict			  scene;
	idStr			  parent;
	idStr			  digest;
	idStr			  manifest;
	idStr			  sourceCrc;
	idList<mapRule_t> entries;
	bool			  finalEdits = false;
};

bool ReadMapRules( const char *qualifiedMap, mapRules_t &rules );
bool ReadSourceRules( const char *key, mapRules_t &rules, const byte *bsp, int length );
bool ApplyMapRules( mapRules_t &rules, const char *source, int length, idStr &out );
bool ApplyMapRules( const char *key, const char *source, int length, idStr &out );
