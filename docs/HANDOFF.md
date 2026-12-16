# GD Coach - traspaso a otra IA
Mod Geode (GD 2.2091, Geode 6.1, C++20, Windows). Sin Gemini ni keys. Cerebro local (src/brain) + listas AREDL/Pointercrate/GDDL + guia offline + cerebro online opcional (OpenAI-compatible, worker/).
No hay SDK de Geode donde se desarrolla: probar con g++ solo codigo puro (tests/). Lo que toca Geode esta SIN compilar; marcar "VERIFICAR".
## Hecho
1. Gamemodes desde level string: src/data/LevelString.* (puro, testeado: tests/test_levelstring.cpp). Integrado en Profile::fromLevel (LevelFocus::modes) y Router::levelReport. VERIFICAR: ZipUtils::decompressString(gd::string,false,11) y que m_levelString este cargado.
2. Completados: src/data/Completed.* (puro, testeado: tests/test_completed.cpp). Profile::scan lee GameStatsManager::m_completedLevels (claves "n_<id>") y cruza con cache de GameLevelManager; Router::profileText/compactProfile muestran conteo por tier + 3 mas dificiles. VERIFICAR: nombre del miembro m_completedLevels y formato de clave.
3. Intentos de completados: CompletedSummary::mostAttempts (top 3 en cache, sin tocar Geode extra); se muestra en Completed::text (pestana Perfil). Test en tests/test_completed.cpp.
4. Planilla Non-Listworthy (Google Sheet publica): src/data/Nlw.* (puro, testeado tests/test_nlw.cpp: CSV, tiers, filtros) + NlwNet.* (descarga export?format=csv, sin key). Router: nlwIntent/nlwAnswer (fun/corto/largo/tier/skills). La planilla NO tiene IDs: se muestra por nombre. VERIFICAR que export csv funcione y siga redirects.
5. Cerebro online: Backend.cpp encadena endpoints (custom del usuario -> proxy del autor -> Pollinations sin key, ver kFallbacks). Si todos fallan, la UI usa el cerebro local. VERIFICAR endpoints (no probados).
6. Busqueda web sin key: src/data/WebSearch.* (puro, testeado tests/test_websearch.cpp con HTML SINTETICO) + WebSearchNet.* (DuckDuckGo html). CoachPopup::startOnline busca si websearch::wants(pregunta) (canciones/Newgrounds/"busca en internet") y agrega "WEB RESULTS" al grounding; el prompt avisa que no son verificados. VERIFICAR: formato real del HTML de DDG (clases result__a / result__snippet) y que no bloquee. Google NO se usa (sin API gratis).
7. UI: pestana Descubrir ahora tiene 3 fuentes (AREDL / Pointercrate / NLW). NLW: Divertidos (enj>=70) / Cortos (<=75s) / Largos (>=150s) / Explorar (paginas de 20); filas sin boton Abrir (la planilla no tiene IDs). CoachPopup::buildDiscoverNlw.
8. Backend::ask reescrito con struct Chain (enable_shared_from_this, sin ciclos); strings nuevos sin acentos (la fuente de GD es ASCII). Profile.cpp incluye <cstdlib>.
Nota CI: build.yml usa sdk: latest; fijar version cuando se sepa el formato exacto que acepta build-geode-mod.
## Pendiente
- Pasar a la IA el contexto (perfil, completados, planilla) cuando pregunta algo abierto: revisar CoachPopup envio de grounding.
Nada de la lista original. Ideas: combinar gamemodes (1) con completados (2): "este nivel es casi todo wave y nunca completaste uno asi" (requiere gamemodes de niveles completados, solo posible para los descargados). Prioridad real: COMPILAR contra Geode y corregir lo marcado VERIFICAR.
## Reglas del usuario (argentino, espanol)
Gastar pocos tokens. Pasar el zip al terminar CADA funcion. No pedir keys ni vincular cuentas. Strings nuevos en src/i18n/StringTable.inc (ASCII, X(KEY,es,en,pt,fr,de), nullptr = ingles). Antes de publicar: reemplazar CHANGE-ME en mod.json/LICENSE.
