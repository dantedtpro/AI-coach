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
- Non-Listworthy sheet reader (fun/short/tier/skills filters) and free keyless AI endpoint fallbacks.
- Keyless web search (DuckDuckGo) for songs/Newgrounds questions, results given to the AI as unverified context.
- Discover tab: Non-Listworthy source (fun/short/long/browse). Backend endpoint chain refactor.
- Chat: removed preset prompts, fixed overlapping messages and tab buttons, shows your progress/attempts on a level, AI answers general questions.
- Level report shows EDEL enjoyment and NLW tier; best-effort AREDL tag names.
- UI rebuilt: no overlapping messages, reorganized Profile (cards + next targets), Discover (source buttons) and Library; removed header status line.
- AI model for the keyless service is discovered automatically.
- Online brain hardening: failed /models discovery now retries on the next question and falls back to openai-fast; HTTP 402/429/FREE_LIMIT is reported as a friendly localized rate-limit message (wait ~45 s, then Online retry) in one merged bubble with the local answer; greetings/help no longer spend the free online quota.
- Grounding: every open-ended online question now runs the keyless DuckDuckGo web search (not only songs/Newgrounds) and sends the live results as unverified context; the prompt requires grounding in DATA and forbids claiming unverified pages. PC/no-tier levels also fetch the live GDDL tier.
- UI fixes: scaled content sizes via Geode updateSprite for Tab/Chat/Open/Online/Copy/Library buttons (correct hitboxes and right-aligned action rows), Library row indentation, Discover pagination range clamped to the real list size and spaced so the label and -20/+20 do not overlap.
- Review fixes: a GDDL reply arriving after Clear is ignored (holder cancel + generation guard), a pending consent prompt is reused instead of duplicated when another question is sent, Discover loading/failure labels are centered in the list area, and the Done badge is localized (D_DONE).
- UI polish: changing the language in Settings updates the open popup live (tabs, Clear/Settings labels and rebuilt content); background list downloads only rebuild the tabs that actually show the changed list, coalesced into one deferred rebuild (fewer dropped taps while lists load).
- Web fallback in chat: the DuckDuckGo search fetched before asking the online AI is now kept; if the AI fails, times out or hits the free rate limit, the same bubble shows up to 3 live results (title + URL, labeled unverified) together with the local answer, and Online can still be tapped to retry the AI.
