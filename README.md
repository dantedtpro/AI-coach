# GD Coach

An in-game coach for Geometry Dash (Geode 6.1.0 / GD 2.2091 on Windows) that works out of the box: no account, no API key, and no setup.

The goal is straightforward: give you real level recommendations based on your actual progress, break down whatever level you're looking at, and keep a solid GD reference guide inside the game.

## What it does

You'll see a **Coach** button on the main menu, on any level's info screen, and in the editor pause menu. Opening it gives you four tabs:

* **Chat:** Ask about levels, triggers, decoration, practice, nerves, or songs. It tries to answer locally first using its own knowledge base and live list data. For more open-ended questions, it can fall back to an optional online AI (and if you're looking for Newgrounds songs, it runs a keyless web search for context). Any level ID it recommends comes straight from the lists and gets a button to open it right in-game.
* **Profile:** Reads your stats and completed levels from the game to show your demon breakdown by tier, your hardest cached demons, your highest-attempt completions, and what you're currently working on.
* **Discover:** Suggests levels based on your current hardest (a step up, around your skill level, or warm-ups) and lets you browse by rank. Pulls from **AREDL**, **Pointercrate**, and the **Non-Listworthy (NLW)** sheet (with filters for fun, short, long, or page-by-page browsing).
* **Library:** A hand-written offline guide covering 2.2 triggers, decoration, the editor, optimization, game settings, practice routines, nerve control, gamemodes, songs, lists, and community slang.



When you open the mod from a downloaded level, it also reads the level string offline to check its gamemodes, speed portals, duals, mini, and mirror sections, then cross-references AREDL, Pointercrate, and GDDL to show you its rank, tier, and how big of a jump it is for you.

## Performance

The mod **never hooks `PlayLayer` or `GJBaseGameLayer**`. While you're actually playing a level, it does zero scanning and zero network requests, so your FPS stays untouched.

## Online AI & Privacy

* **Local by default:** You don't need the online AI to use the mod. In local mode, it only fetches the public AREDL, Pointercrate, GDDL, and NLW data. If any of those are down, the offline guide still works fine.
* **Optional online brain:** Before sending anything online, the mod asks you once. If you turn it on, it tries your custom endpoint first (like a local Ollama setup if you configured one in settings), then an optional proxy, then a free keyless fallback. If everything fails, it just drops back to local mode.
* **Your data:** Chat history stays on your PC and can be wiped anytime. Sharing a profile summary with the online AI is off by default; if enabled, it only sends totals (stars, demons) and the rough rank of your hardest, never your username, account info, or keys.



## Languages

The UI supports English, Spanish, Portuguese, French, and German (auto mode picks your system language), and the chat replies in whatever language you write in. The offline guide is written in English and Spanish.

## Data sources

* **AREDL:** `api.aredl.net`
* **Pointercrate:** `[pointercrate.com/api/v2](https://pointercrate.com/api/v2)`
* **GDDL:** `[gdladder.com/api](https://gdladder.com/api)`
* **Non-Listworthy:** public CSV sheet
