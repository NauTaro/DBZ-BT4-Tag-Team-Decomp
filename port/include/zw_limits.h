#ifndef ZW_LIMITS_H
#define ZW_LIMITS_H
/* Metadata slots, not preloaded 3D models. A lobby shares its two combatants'
   libraries with spectators; spectators' unused libraries are not imported. */
#define PORT_ZW_ROSTER_LIMIT 1024
#define PORT_ZW_EDITOR_LIMIT 256
#define PORT_ZW_TEXTURE_LIMIT 1024
#define PORT_ZW_RECIPE_BYTES (32u*1024u*1024u)
#define PORT_ZW_FUSION_MAX_COST 7
#endif
