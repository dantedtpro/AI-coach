# Changelog

## v2.0.0
- Rewritten from scratch (formerly GD AI Coach). Gemini and API keys removed.
- Works with no account: local brain + public AREDL / Pointercrate / GDDL data.
- New tabbed UI: Chat, Profile, Discover, Library. No popups or notifications for routine actions.
- Optional online brain (OpenAI-compatible), asked for consent once, off-by-default profile sharing.
- Level IDs offered as buttons are verified against the lists; invented IDs are never offered.
- Fixed: UTF-8 truncation producing invalid JSON, errors polluting chat context, duplicate popups, stale chat shared between menu/level/editor.

## 2.1.0 (in progress)
- Gamemodes, dual, mini, speed and mirror portals read from the level string (offline, any downloaded level).
- Full completed-levels list from GameStatsManager (counts by demon tier, hardest cached demons).
- Attempts for completed levels (cached only).
