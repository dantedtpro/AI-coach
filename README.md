# GD AI Coach v1.5.1 (Geode 6.1.0 / GD 2.2091 Windows)

Multi-language AI coach & encyclopedia integrated in Geometry Dash with 0% gameplay lag.

## Fixes in v1.5.1 (Geode v6.1.0 compatibility)
- Migrated async HTTP requests from deprecated `EventListener<web::WebTask>` to `geode::async::TaskHolder<web::WebResponse>`.
- Updated `Popup::keyDown` override signature to `keyDown(cocos2d::enumKeyCodes key, double p1)` for GD 2.2091.
- Fixed `CCDICT_FOREACH` loop control flow in `ProfileScanner.hpp` and direct `int` reads for `m_songID` / `m_audioTrack`.
- Replaced `menu_selector` casts with `CCMenuItemExt::createSpriteExtra` and silenced `[[nodiscard]]` warnings on `Mod::saveData()`.
