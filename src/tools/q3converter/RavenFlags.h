// Serialized JK2/JK3 names; these are Raven flags, not Q3's numeric layout.
#ifndef __Q3_CONVERTER_RAVEN_FLAGS_H__
#define __Q3_CONVERTER_RAVEN_FLAGS_H__

namespace q3converter {
namespace raven {
static const unsigned int CONTENTS_SOLID	   = 0x1;
static const unsigned int CONTENTS_PLAYERCLIP  = 0x10;
static const unsigned int CONTENTS_MONSTERCLIP = 0x20;
static const unsigned int CONTENTS_BOTCLIP	   = 0x40;
static const unsigned int CONTENTS_SHOTCLIP	   = 0x80;
static const unsigned int CONTENTS_OPAQUE	   = 0x8000;
static const unsigned int CONTENTS_OUTSIDE	   = 0x10000;
static const unsigned int CONTENTS_SLIME	   = 0x20000;
static const unsigned int CONTENTS_TRANSLUCENT = 0x80000000u;
static const unsigned int SURF_SKY			   = 0x2000;
static const unsigned int SURF_NODRAW		   = 0x200000;
static const unsigned int CONTENTS_DETAIL	   = 0x08000000u;
} // namespace raven
} // namespace q3converter
#endif
