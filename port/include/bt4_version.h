#ifndef BT4_VERSION_H
#define BT4_VERSION_H
/* Upstream engine versions and BT4 revisions are independent release axes. */
#define BT4_UPSTREAM_VERSION "0.1.39.5"
#define BT4_PROJECT_VERSION "0.1.40.0"
#define BT4_REVISION 1
#define BT4_REVISION_PATCH 0
#define BT4_DISPLAY_VERSION "R4 1.0 Update Channel"
#if defined(BT4_TAG_TEAM_PREVIEW)
#undef BT4_DISPLAY_VERSION
#define BT4_DISPLAY_VERSION "R4 1.0 Test"
#elif defined(BT4_DEVELOPMENT_BUILD)
#undef BT4_DISPLAY_VERSION
#define BT4_DISPLAY_VERSION "R4 1.0 Dev"
#endif
#define BT4_RELEASE_TITLE "R4 1.0 Update Channel"
#define BT4_CANONICAL_VERSION "0.1.40.0-R1"
#define BT4_LEGACY_BRIDGE_VERSION "0.1.39.5"
#endif
