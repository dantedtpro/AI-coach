# GD Coach (v2)

Geode mod for Geometry Dash 2.2 (Windows). No account, no API key.

## Layout
```
src/
  main.cpp               hooks: MenuLayer, LevelInfoLayer, EditorPauseLayer (never PlayLayer)
  util/Text.hpp          UTF-8 safe helpers, markdown stripping, ID extraction   (pure C++)
  util/Settings.hpp      settings + consent accessors
  i18n/                  string table (X-macro, one row = 5 languages), language detection (pure C++)
  brain/Knowledge.*      offline knowledge base + keyword retrieval              (pure C++)
  brain/Router.*         intents: level report, recommendations, profile, KB, fallback
  brain/Backend.*        optional online brain (OpenAI-compatible)
  data/Profile.*         GameStatsManager + local cache scan
  data/Lists.*           AREDL / Pointercrate / GDDL clients
  ui/CoachPopup.*        tabbed popup (Chat / Profile / Discover / Library)
worker/                  optional Cloudflare Worker proxy so players need no key
```

## Before publishing
1. `mod.json`: replace `dantedtpro` in `id`, `developer`, `repository` (the id cannot change after release). Same in `LICENSE`.
2. Build with the Geode SDK (see `.github/workflows/build.yml`).
3. Decide about the online brain (below). Without it the mod is fully functional in local mode.

## Online brain without making players configure anything
1. Deploy `worker/` to Cloudflare Workers (`wrangler deploy`), set `UPSTREAM_URL`, `MODEL` in `wrangler.toml` and the secret `wrangler secret put UPSTREAM_KEY`.
2. Put the worker URL in `kDefaultEndpoint` in `src/brain/Backend.cpp` and rebuild.
3. You pay for / are responsible for that provider key and its abuse. The worker has size limits and an optional per-IP limit; add your own monitoring. Mention the data flow in `about.md` (already there).

Players who prefer can set their own endpoint in settings (e.g. local Ollama: `http://localhost:11434/v1/chat/completions`).

## Data sources
- AREDL: `https://api.aredl.net/v2/api/aredl/levels`
- Pointercrate: `https://pointercrate.com/api/v2/demons/listed/?limit=100`
- GDDL: `https://gdladder.com/api/levels/<id>`

Community APIs can change; every request fails gracefully and the mod keeps working with the offline guide.
