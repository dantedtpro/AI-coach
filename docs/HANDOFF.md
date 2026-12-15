# GD Coach - traspaso a otra IA
Mod Geode (GD 2.2091, Geode 6.1, C++20, Windows). Sin Gemini ni keys. Cerebro local (src/brain) + listas AREDL/Pointercrate/GDDL + guia offline + cerebro online opcional (OpenAI-compatible, worker/).
No hay SDK de Geode donde se desarrolla: probar con g++ solo codigo puro (tests/). Lo que toca Geode esta SIN compilar; marcar "VERIFICAR".
## Hecho
1. Gamemodes desde level string: src/data/LevelString.* (puro, testeado: tests/test_levelstring.cpp). Integrado en Profile::fromLevel (LevelFocus::modes) y Router::levelReport. VERIFICAR: ZipUtils::decompressString(gd::string,false,11) y que m_levelString este cargado.
2. Completados: src/data/Completed.* (puro, testeado: tests/test_completed.cpp). Profile::scan lee GameStatsManager::m_completedLevels (claves "n_<id>") y cruza con cache de GameLevelManager; Router::profileText/compactProfile muestran conteo por tier + 3 mas dificiles. VERIFICAR: nombre del miembro m_completedLevels y formato de clave.
3. Intentos de completados: CompletedSummary::mostAttempts (top 3 en cache, sin tocar Geode extra); se muestra en Completed::text (pestana Perfil). Test en tests/test_completed.cpp.
## Pendiente
Nada de la lista original. Ideas: combinar gamemodes (1) con completados (2): "este nivel es casi todo wave y nunca completaste uno asi" (requiere gamemodes de niveles completados, solo posible para los descargados). Prioridad real: COMPILAR contra Geode y corregir lo marcado VERIFICAR.
## Reglas del usuario (argentino, espanol)
Gastar pocos tokens. Pasar el zip al terminar CADA funcion. No pedir keys ni vincular cuentas. Strings nuevos en src/i18n/StringTable.inc (ASCII, X(KEY,es,en,pt,fr,de), nullptr = ingles). Antes de publicar: reemplazar CHANGE-ME en mod.json/LICENSE.
