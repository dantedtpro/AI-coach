#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

enum class AppLang {
	ES,
	EN,
	PT,
	FR,
	DE
};

struct LangStrings {
	const char* code;
	const char* badge;
	const char* aiLanguageDirective;

	// UI buttons & labels
	const char* youLabel;
	const char* sendBtn;
	const char* clearBtn;
	const char* rescanBtn;
	const char* shortBtn;
	const char* longBtn;
	const char* copyBtn;
	const char* viewIdFmt; // "Ver {}"
	const char* inputPlaceholder;

	// Status & notifications
	const char* statsMenuFmt;
	const char* statsEditorFmt;
	const char* welcomeFmt;
	const char* errNoKey;
	const char* errReadJson;
	const char* errEmptyReply;
	const char* errHttpFmt;
	const char* copiedNotice;
	const char* modeShortNotice;
	const char* modeLongNotice;
	const char* rescanNoticeFmt;
	const char* clearTitle;
	const char* clearBody;
	const char* cancelBtn;
	const char* deleteBtn;
	const char* clearedNotice;
	const char* langChangedNotice;

	// Quick prompt labels (Menu)
	const char* qpHardestLbl;
	const char* qpSkillLbl;
	const char* qpDecorateLbl;
	const char* qpNervesLbl;
	const char* qpSongLbl;

	// Quick prompt texts (Menu)
	const char* qpHardestTxt;
	const char* qpSkillTxt;
	const char* qpDecorateTxt;
	const char* qpNervesTxt;
	const char* qpSongTxt;

	// Quick prompt labels (LevelInfo)
	const char* qpAnalyzeLbl;
	const char* qpHistoryLbl;
	const char* qpTipsLbl;
	const char* qpSimilarLbl;

	// Quick prompt texts (LevelInfo - formatted with name, id)
	const char* qpAnalyzeFmt;
	const char* qpHistoryFmt;
	const char* qpTipsFmt;
	const char* qpSimilarFmt;

	// Quick prompt labels (Editor)
	const char* qpOptimizeLbl;
	const char* qpTriggerLbl;
	const char* qpIdeasGpLbl;

	// Quick prompt texts (Editor)
	const char* qpOptimizeTxt;
	const char* qpTriggerTxt;
	const char* qpIdeasGpTxt;
};

class I18n {
public:
	static AppLang getCurrentLang() {
		std::string code = Mod::get()->getSettingValue<std::string>("language");
		if (code == "en") return AppLang::EN;
		if (code == "pt") return AppLang::PT;
		if (code == "fr") return AppLang::FR;
		if (code == "de") return AppLang::DE;
		return AppLang::ES;
	}

	static AppLang nextLang(AppLang current) {
		switch (current) {
			case AppLang::ES: return AppLang::EN;
			case AppLang::EN: return AppLang::PT;
			case AppLang::PT: return AppLang::FR;
			case AppLang::FR: return AppLang::DE;
			case AppLang::DE: return AppLang::ES;
		}
		return AppLang::ES;
	}

	static void setLanguage(AppLang lang) {
		const char* code = get(lang).code;
		Mod::get()->setSettingValue<std::string>("language", code);
		Mod::get()->saveData();
	}

	static const LangStrings& get() {
		return get(getCurrentLang());
	}

	static const LangStrings& get(AppLang lang) {
		static const LangStrings ES_STR {
			"es", "ES",
			"Responde siempre en espanol natural, claro y practico.",
			"Vos", "Enviar", "Limpiar", "Rescan", "Corto", "Largo", "Copiar", "Ver {}",
			"Preguntame lo que sea de GD (niveles, deco, triggers, wiki, NG, nervios)...",
			"Perfil: {} Demons | {} en progreso | {} oficiales | {} no-Demons",
			"Editor: {} objetos | Song ID: {} | Demons: {} | Oficiales: {}",
			"Listo! Detecte {} Demons completados ({} oficiales), {} en progreso y {} no-Demons. Preguntame CUALQUIER cosa de GD: decorar desde cero, triggers 2.2, GD Wiki, AREDL/GDDL/Pointercrate, canciones en Newgrounds, opciones o nervios.",
			"Configura tu Gemini API Key en Settings del mod",
			"No se pudo leer la respuesta JSON de la IA.",
			"Sin respuesta del modelo.",
			"Error HTTP {}: {}",
			"Respuesta copiada al portapapeles",
			"Modo: Respuestas cortas y directas",
			"Modo: Respuestas detalladas",
			"Actualizado: {} Demons ({} of.), {} prog., {} no-Demons",
			"Limpiar chat", "Queres borrar todo el historial de conversacion?",
			"Cancelar", "Borrar", "Historial borrado",
			"Idioma cambiado a Espanol",

			"Hardest", "Skill", "Decorar", "Nervios", "Cancion NG",
			"Segun mis niveles completados, que nuevo hardest me recomendas que se adapte a mis skills predominantes? Inclui el ID de cada nivel.",
			"Que nivel aprox top 800-1000 AREDL me recomendas para mejorar en wave y ship? Inclui el ID de cada nivel.",
			"No se decorar en GD: ensename desde cero paso a paso como estructurar bloques, elegir colores, usar blending/glow y armar fondos.",
			"Como manejo los nervios al final de un nivel y que niveles (con su ID) me recomendas para entrenar nerve control?",
			"Buscame 5 canciones poco conocidas de Newgrounds (con artista e idea de estilo) para un nivel nuevo.",

			"Analizar", "Historia", "Tips", "Similares",
			"Analiza {} (ID: {}): chokepoints, skills principales, tier GDDL/AREDL y si me conviene jugarlo segun mi perfil.",
			"Contame toda la info de {} (ID: {}): verificador, creadores o participantes si es collab, ano de salida, historia y datos de GD Wiki.",
			"Dame tips practicos, estrategias de practica y manejo de nervios para pasarme {}.",
			"Que niveles parecidos a {} en gameplay, estilo o skills me recomendas? Inclui el ID de cada uno.",

			"Optimizar", "Trigger", "Ideas GP",
			"Como optimizo los objetos, triggers, glow y LDM de mi nivel actual para que no laguee en ninguna PC o celular?",
			"Explicame paso a paso como usar el Area Move Trigger o Camera Trigger en GD 2.2 con un ejemplo practico.",
			"Dame ideas creativas de gameplay, sync y gimmicks para una parte de drop en mi nivel."
		};

		static const LangStrings EN_STR {
			"en", "EN",
			"Always respond in natural, clear, and practical English.",
			"You", "Send", "Clear", "Rescan", "Short", "Long", "Copy", "View {}",
			"Ask anything about GD (levels, deco, triggers, wiki, NG, nerves)...",
			"Profile: {} Demons | {} in progress | {} official | {} non-Demons",
			"Editor: {} objects | Song ID: {} | Demons: {} | Official: {}",
			"Ready! Detected {} completed Demons ({} official), {} in progress, and {} non-Demons. Ask me ANYTHING about GD: decorating from scratch, 2.2 triggers, GD Wiki, AREDL/GDDL/Pointercrate, Newgrounds songs, settings, or nerve control.",
			"Set your Gemini API Key in the mod Settings first",
			"Could not parse JSON response from the AI.",
			"No response returned by the model.",
			"HTTP Error {}: {}",
			"Response copied to clipboard",
			"Mode: Short & direct answers",
			"Mode: Detailed answers",
			"Updated: {} Demons ({} off.), {} prog., {} non-Demons",
			"Clear chat", "Do you want to delete the entire chat history?",
			"Cancel", "Delete", "Chat history cleared",
			"Language switched to English",

			"Hardest", "Skill", "Decorate", "Nerves", "NG Song",
			"Based on my completed levels, what new hardest do you recommend that fits my strongest skillsets? Include each level ID.",
			"What level around top 800-1000 AREDL do you recommend to improve my wave and ship skills? Include each level ID.",
			"I have no idea how to decorate in GD: teach me step by step from scratch (structuring, colors, blending/glow, block design, and backgrounds).",
			"How do I manage nerves near the end of a level, and which levels (with IDs) do you recommend to train nerve control?",
			"Find 5 underrated Newgrounds songs (with artist and style ideas) for a fresh level.",

			"Analyze", "History", "Tips", "Similar",
			"Analyze {} (ID: {}): chokepoints, main skillsets, GDDL/AREDL tier, and whether it fits my profile.",
			"Tell me all the info about {} (ID: {}): verifier, creators/participants if it is a collab, release year, history, and GD Wiki facts.",
			"Give me practical tips, practice strategies, and nerve control advice to beat {}.",
			"What levels similar to {} in gameplay, style, or skillsets do you recommend? Include each level ID.",

			"Optimize", "Trigger", "GP Ideas",
			"How can I optimize objects, triggers, glow, and LDM in my current level so it runs smoothly without lag?",
			"Explain step by step how to use the Area Move Trigger or Camera Trigger in GD 2.2 with a practical example.",
			"Give me creative gameplay, sync, and gimmick ideas for a drop section in my level."
		};

		static const LangStrings PT_STR {
			"pt", "PT",
			"Responda sempre em portugues natural, claro e pratico.",
			"Voce", "Enviar", "Limpar", "Rescan", "Curto", "Longo", "Copiar", "Ver {}",
			"Pergunte qualquer coisa de GD (niveis, deco, triggers, wiki, NG, nervos)...",
			"Perfil: {} Demons | {} em progresso | {} oficiais | {} nao-Demons",
			"Editor: {} objetos | Song ID: {} | Demons: {} | Oficiais: {}",
			"Pronto! Detectei {} Demons completos ({} oficiais), {} em progresso e {} nao-Demons. Pergunte QUALQUER coisa de GD: decorar do zero, triggers 2.2, GD Wiki, AREDL/GDDL/Pointercrate, musicas do Newgrounds, opcoes ou nervos.",
			"Configure sua Gemini API Key nas Settings do mod",
			"Nao foi possivel ler a resposta JSON da IA.",
			"Sem resposta do modelo.",
			"Erro HTTP {}: {}",
			"Resposta copiada para a area de transferencia",
			"Modo: Respostas curtas e diretas",
			"Modo: Respostas detalhadas",
			"Atualizado: {} Demons ({} of.), {} prog., {} nao-Demons",
			"Limpar chat", "Quer apagar todo o historico da conversa?",
			"Cancelar", "Apagar", "Historico apagado",
			"Idioma alterado para Portugues",

			"Hardest", "Skill", "Decorar", "Nervos", "Musica NG",
			"Com base nos meus niveis completos, qual novo hardest voce recomenda que combine com minhas skills principais? Inclua o ID de cada nivel.",
			"Qual nivel perto do top 800-1000 AREDL voce recomenda para melhorar wave e ship? Inclua o ID de cada nivel.",
			"Nao sei decorar no GD: me ensine do zero passo a passo (estruturacao, cores, blending/glow, block design e fundos).",
			"Como controlar os nervos no final de um nivel e quais niveis (com ID) voce recomenda para treinar nerve control?",
			"Busque 5 musicas pouco conhecidas do Newgrounds (com artista e ideia de estilo) para um nivel novo.",

			"Analisar", "Historia", "Tips", "Similares",
			"Analise {} (ID: {}): chokepoints, skills principais, tier GDDL/AREDL e se vale a pena jogar pelo meu perfil.",
			"Conte toda a historia de {} (ID: {}): verificador, criadores/participantes se for collab, ano de lancamento e dados da GD Wiki.",
			"De dicas praticas, estrategias de treino e controle de nervos para passar {}.",
			"Quais niveis parecidos com {} em gameplay, estilo ou skills voce recomenda? Inclua o ID de cada um.",

			"Otimizar", "Trigger", "Ideias GP",
			"Como otimizo objetos, triggers, glow e LDM do meu nivel atual para nao dar lag?",
			"Explique passo a passo como usar o Area Move Trigger ou Camera Trigger no GD 2.2 com um exemplo pratico.",
			"De ideias criativas de gameplay, sync e gimmicks para uma parte de drop no meu nivel."
		};

		static const LangStrings FR_STR {
			"fr", "FR",
			"Reponds toujours en francais naturel, clair et pratique.",
			"Toi", "Envoyer", "Vider", "Rescan", "Court", "Long", "Copier", "Voir {}",
			"Demande n'importe quoi sur GD (niveaux, deco, triggers, wiki, NG, stress)...",
			"Profil: {} Demons | {} en cours | {} officiels | {} non-Demons",
			"Editeur: {} objets | Song ID: {} | Demons: {} | Officiels: {}",
			"Pret! {} Demons termines ({} officiels), {} en cours et {} non-Demons detectes. Demande TOUT sur GD: decorer de zero, triggers 2.2, GD Wiki, AREDL/GDDL/Pointercrate, musiques Newgrounds, options ou gestion du stress.",
			"Configure ta cle API Gemini dans les Settings du mod",
			"Impossible de lire la reponse JSON de l'IA.",
			"Aucune reponse du modele.",
			"Erreur HTTP {}: {}",
			"Reponse copiee dans le presse-papiers",
			"Mode: Reponses courtes et directes",
			"Mode: Reponses detaillees",
			"Mis a jour: {} Demons ({} off.), {} en cours, {} non-Demons",
			"Vider le chat", "Voulez-vous supprimer tout l'historique du chat?",
			"Annuler", "Supprimer", "Historique supprime",
			"Langue changee en Francais",

			"Hardest", "Skill", "Decorer", "Stress", "Musique NG",
			"Selon mes niveaux termines, quel nouveau hardest me recommandes-tu selon mes meilleures skills? Inclus l'ID de chaque niveau.",
			"Quel niveau vers le top 800-1000 AREDL me conseilles-tu pour progresser en wave et ship? Inclus l'ID de chaque niveau.",
			"Je ne sais pas decorer sur GD: apprends-moi etape par etape depuis zero (structures, couleurs, blending/glow, block design et fonds).",
			"Comment gerer le stress a la fin d'un niveau et quels niveaux (avec ID) recommandes-tu pour entrainer le nerve control?",
			"Trouve 5 musiques peu connues sur Newgrounds (avec artiste et idee de style) pour un nouveau niveau.",

			"Analyser", "Histoire", "Conseils", "Similaires",
			"Analyse {} (ID: {}): chokepoints, skills principales, tier GDDL/AREDL et s'il correspond a mon profil.",
			"Donne-moi toutes les infos sur {} (ID: {}): verifieur, createurs/participants si collab, annee de sortie et infos GD Wiki.",
			"Donne-moi des conseils pratiques, strategies d'entrainement et gestion du stress pour battre {}.",
			"Quels niveaux similaires a {} en gameplay, style ou skills recommandes-tu? Inclus l'ID de chacun.",

			"Optimiser", "Trigger", "Idees GP",
			"Comment optimiser les objets, triggers, glow et LDM de mon niveau actuel pour eviter tout lag?",
			"Explique etape par etape comment utiliser l'Area Move Trigger ou Camera Trigger dans GD 2.2 avec un exemple concret.",
			"Donne-moi des idees creatives de gameplay, sync et gimmicks pour un drop dans mon niveau."
		};

		static const LangStrings DE_STR {
			"de", "DE",
			"Antworte immer auf naturlichem, klarem und praktischem Deutsch.",
			"Du", "Senden", "Leeren", "Rescan", "Kurz", "Lang", "Kopieren", "Zeige {}",
			"Frag alles uber GD (Level, Deco, Trigger, Wiki, NG, Nerven)...",
			"Profil: {} Demons | {} in Arbeit | {} offizielle | {} Nicht-Demons",
			"Editor: {} Objekte | Song ID: {} | Demons: {} | Offiziell: {}",
			"Bereit! {} abgeschlossene Demons ({} offiziell), {} in Arbeit und {} Nicht-Demons erkannt. Frag ALLES uber GD: Dekorieren von Grund auf, 2.2 Trigger, GD Wiki, AREDL/GDDL/Pointercrate, Newgrounds-Songs, Optionen oder Nervenkontrolle.",
			"Trage zuerst deinen Gemini API Key in den Mod-Settings ein",
			"JSON-Antwort der KI konnte nicht gelesen werden.",
			"Keine Antwort vom Modell erhalten.",
			"HTTP-Fehler {}: {}",
			"Antwort in die Zwischenablage kopiert",
			"Modus: Kurze & direkte Antworten",
			"Modus: Detaillierte Antworten",
			"Aktualisiert: {} Demons ({} off.), {} in Arbeit, {} Nicht-Demons",
			"Chat leeren", "Mochtest du den gesamten Chatverlauf loschen?",
			"Abbrechen", "Loschen", "Chatverlauf geloscht",
			"Sprache auf Deutsch geandert",

			"Hardest", "Skill", "Dekorieren", "Nerven", "NG Song",
			"Welchen neuen Hardest empfiehlst du mir basierend auf meinen abgeschlossenen Leveln und Starken? Nenne jeweils die Level-ID.",
			"Welches Level um Top 800-1000 AREDL empfiehlst du, um Wave und Ship zu verbessern? Nenne jeweils die Level-ID.",
			"Ich kann in GD nicht dekorieren: erklare mir Schritt fur Schritt von Grund auf (Strukturen, Farben, Blending/Glow, Block Design und Hintergrunde).",
			"Wie kontrolliere ich Nerven am Ende eines Levels und welche Level (mit ID) empfiehlst du fur Nerve Control?",
			"Finde 5 unbekanntere Newgrounds-Songs (mit Kunstler und Stil-Idee) fur ein neues Level.",

			"Analysieren", "Geschichte", "Tipps", "Ahnliche",
			"Analysiere {} (ID: {}): Chokepoints, Haupt-Skills, GDDL/AREDL-Tier und ob es zu meinem Profil passt.",
			"Erzahle mir alle Infos uber {} (ID: {}): Verifier, Creator/Teilnehmer bei Collabs, Erscheinungsjahr und GD Wiki Fakten.",
			"Gib mir praktische Tipps, Trainingsstrategien und Hilfe gegen Nerven, um {} zu schaffen.",
			"Welche Level ahneln {} bei Gameplay, Stil oder Skills? Nenne jeweils die Level-ID.",

			"Optimieren", "Trigger", "GP Ideen",
			"Wie optimiere ich Objekte, Trigger, Glow und LDM in meinem aktuellen Level gegen Lag?",
			"Erklare Schritt fur Schritt mit einem Beispiel, wie man den Area Move Trigger oder Camera Trigger in GD 2.2 nutzt.",
			"Gib mir kreative Gameplay-, Sync- und Gimmick-Ideen fur einen Drop-Teil in meinem Level."
		};

		switch (lang) {
			case AppLang::EN: return EN_STR;
			case AppLang::PT: return PT_STR;
			case AppLang::FR: return FR_STR;
			case AppLang::DE: return DE_STR;
			case AppLang::ES:
			default: return ES_STR;
		}
	}
};
