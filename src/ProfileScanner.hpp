#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

enum class PopupSource {
	Menu,
	LevelInfo,
	Editor
};

struct LevelEntry {
	int id = 0;
	std::string name;
	int percent = 0;
	int attempts = 0;
	int stars = 0;
	bool isDemon = false;
	int demonDiff = 0; // 3=Easy, 4=Medium, 0=Hard, 5=Insane, 6=Extreme
	int length = 0;    // 0=Tiny, 1=Short, 2=Medium, 3=Long, 4=XL
	bool isOfficial = false;
};

struct LevelFocusContext {
	PopupSource source = PopupSource::Menu;
	bool active = false;
	int id = 0;
	std::string name;
	std::string creator;
	int stars = 0;
	int demonDiff = 0;
	bool isDemon = false;
	int percent = 0;
	int attempts = 0;
	int length = 0;
	// Datos extra cuando se abre desde el Editor
	int editorObjectCount = 0;
	int editorSongID = 0;
	int editorAudioTrack = 0;
};

class ProfileScanner {
protected:
	inline static std::string s_cachedProfile;
	inline static bool s_hasCache = false;
	inline static int s_demonsCompleted = 0;
	inline static int s_demonsInProgress = 0;
	inline static int s_otherLevels = 0;
	inline static int s_officialCompleted = 0;

	template <typename F>
	static void forEachLevelInDict(CCDictionary* dict, F&& fn) {
		if (!dict || dict->count() == 0) return;
		CCArray* keys = dict->allKeys();
		if (!keys) return;
		for (unsigned int i = 0; i < keys->count(); ++i) {
			CCObject* keyObj = keys->objectAtIndex(i);
			CCObject* valObj = nullptr;
			if (auto strKey = typeinfo_cast<CCString*>(keyObj)) {
				valObj = dict->objectForKey(strKey->getCString());
			} else if (auto intKey = typeinfo_cast<CCInteger*>(keyObj)) {
				valObj = dict->objectForKey(intKey->getValue());
			}
			if (auto level = typeinfo_cast<GJGameLevel*>(valObj)) {
				fn(level);
			}
		}
	}

public:
	static std::string demonDiffName(int d) {
		switch (d) {
			case 3: return "Easy Demon";
			case 4: return "Medium Demon";
			case 0: return "Hard Demon";
			case 5: return "Insane Demon";
			case 6: return "Extreme Demon";
			default: return "Demon";
		}
	}

	static std::string lengthName(int len) {
		switch (len) {
			case 0: return "Tiny";
			case 1: return "Short";
			case 2: return "Medium";
			case 3: return "Long";
			case 4: return "XL";
			default: return "Unknown";
		}
	}

	static std::string nonDemonDiffName(int stars) {
		switch (stars) {
			case 1: return "Auto (1*)";
			case 2: return "Easy (2*)";
			case 3: return "Normal (3*)";
			case 4:
			case 5: return fmt::format("Hard ({}*)", stars);
			case 6:
			case 7: return fmt::format("Harder ({}*)", stars);
			case 8:
			case 9: return fmt::format("Insane ({}*)", stars);
			default: return "Unrated";
		}
	}

	static int demonDiffWeight(int d) {
		switch (d) {
			case 6: return 5;
			case 5: return 4;
			case 0: return 3;
			case 4: return 2;
			case 3: return 1;
			default: return 0;
		}
	}

	static void invalidateCache() {
		s_hasCache = false;
		s_cachedProfile.clear();
	}

	static int getDemonsCompletedCount() { return s_demonsCompleted; }
	static int getDemonsInProgressCount() { return s_demonsInProgress; }
	static int getOtherLevelsCount() { return s_otherLevels; }
	static int getOfficialCompletedCount() { return s_officialCompleted; }

	// Escanea solo cuando se abre el popup o se pide Rescan (nunca durante gameplay)
	static const std::string& getProfileContext(bool forceRescan = false) {
		if (s_hasCache && !forceRescan) {
			return s_cachedProfile;
		}

		auto glm = GameLevelManager::sharedState();
		if (!glm) {
			s_cachedProfile = "Could not access GameLevelManager.";
			s_hasCache = true;
			return s_cachedProfile;
		}

		std::vector<LevelEntry> officialLevels;
		std::vector<LevelEntry> demonsCompleted;
		std::vector<LevelEntry> demonsProgress;
		std::vector<LevelEntry> nonDemons;

		int officialDone = 0;

		// 1. Niveles oficiales (Stereo Madness -> Dash, Clubstep, ToE2, Deadlocked, etc.)
		forEachLevelInDict(glm->m_mainLevels, [&](GJGameLevel* level) {
			int id = level->m_levelID.value();
			int pct = level->m_normalPercent.value();
			int att = level->m_attempts.value();
			int stars = level->m_stars.value();
			bool isOfficialDemon = (id == 14 || id == 18 || id == 20) || (level->m_demon.value() > 0);

			if (pct >= 100) officialDone++;
			if (pct > 0 || att > 0) {
				LevelEntry entry {
					id,
					level->m_levelName,
					pct,
					att,
					stars,
					isOfficialDemon,
					isOfficialDemon ? 3 : 0,
					level->m_levelLength,
					true
				};

				officialLevels.push_back(entry);
				if (isOfficialDemon) {
					if (pct >= 100) demonsCompleted.push_back(entry);
					else demonsProgress.push_back(entry);
				}
			}
		});

		// 2. Niveles online guardados (Saved Levels)
		forEachLevelInDict(glm->m_onlineLevels, [&](GJGameLevel* level) {
			int pct = level->m_normalPercent.value();
			int att = level->m_attempts.value();
			int stars = level->m_stars.value();
			bool isDemon = (level->m_demon.value() > 0) || (stars == 10);

			if (pct > 0 || att >= 20) {
				LevelEntry entry {
					level->m_levelID.value(),
					level->m_levelName,
					pct,
					att,
					stars,
					isDemon,
					level->m_demonDifficulty,
					level->m_levelLength,
					false
				};

				if (isDemon) {
					if (pct >= 100) demonsCompleted.push_back(entry);
					else demonsProgress.push_back(entry);
				} else {
					nonDemons.push_back(entry);
				}
			}
		});

		auto demonSorter = [](const LevelEntry& a, const LevelEntry& b) {
			int wa = demonDiffWeight(a.demonDiff);
			int wb = demonDiffWeight(b.demonDiff);
			if (wa != wb) return wa > wb;
			if (a.percent != b.percent) return a.percent > b.percent;
			return a.attempts > b.attempts;
		};

		auto nonDemonSorter = [](const LevelEntry& a, const LevelEntry& b) {
			if (a.stars != b.stars) return a.stars > b.stars;
			if (a.percent != b.percent) return a.percent > b.percent;
			return a.attempts > b.attempts;
		};

		std::sort(officialLevels.begin(), officialLevels.end(), [](const LevelEntry& a, const LevelEntry& b) {
			return a.id < b.id;
		});
		std::sort(demonsCompleted.begin(), demonsCompleted.end(), demonSorter);
		std::sort(demonsProgress.begin(), demonsProgress.end(), demonSorter);
		std::sort(nonDemons.begin(), nonDemons.end(), nonDemonSorter);

		s_officialCompleted = officialDone;
		s_demonsCompleted = static_cast<int>(demonsCompleted.size());
		s_demonsInProgress = static_cast<int>(demonsProgress.size());
		s_otherLevels = static_cast<int>(nonDemons.size());

		int maxLevels = static_cast<int>(Mod::get()->getSettingValue<int64_t>("max-levels"));
		int maxDemonsDone = std::max(8, (maxLevels * 45) / 100);
		int maxDemonsProg = std::max(5, (maxLevels * 25) / 100);
		int maxNonDemons  = std::max(5, maxLevels - maxDemonsDone - maxDemonsProg);

		std::ostringstream ss;
		ss << "PLAYER PROFILE DATA (Geometry Dash):\n";

		if (!officialLevels.empty()) {
			ss << "Official Levels played/completed (" << officialDone << " completed):\n";
			for (const auto& o : officialLevels) {
				ss << "- " << o.name << " (" << o.percent << "%, " << o.attempts << " atts)\n";
			}
			ss << "\n";
		}

		ss << "Completed Demons (" << demonsCompleted.size() << " total, showing top "
		   << std::min<int>(demonsCompleted.size(), maxDemonsDone) << "):\n";

		for (int i = 0; i < std::min<int>(demonsCompleted.size(), maxDemonsDone); ++i) {
			const auto& d = demonsCompleted[i];
			ss << "- " << d.name << " (" << (d.isOfficial ? "Official" : fmt::format("ID:{}", d.id))
			   << ", " << demonDiffName(d.demonDiff) << ", " << lengthName(d.length)
			   << ", " << d.attempts << " atts)\n";
		}

		ss << "\nDemons in progress / runs (" << demonsProgress.size() << " total, showing top "
		   << std::min<int>(demonsProgress.size(), maxDemonsProg) << "):\n";

		for (int i = 0; i < std::min<int>(demonsProgress.size(), maxDemonsProg); ++i) {
			const auto& d = demonsProgress[i];
			ss << "- " << d.name << " (" << (d.isOfficial ? "Official" : fmt::format("ID:{}", d.id))
			   << ", " << demonDiffName(d.demonDiff) << ", " << lengthName(d.length)
			   << ", " << d.percent << "%, " << d.attempts << " atts)\n";
		}

		ss << "\nOnline Non-Demon Levels played/completed (" << nonDemons.size() << " total, showing top "
		   << std::min<int>(nonDemons.size(), maxNonDemons) << "):\n";

		for (int i = 0; i < std::min<int>(nonDemons.size(), maxNonDemons); ++i) {
			const auto& l = nonDemons[i];
			ss << "- " << l.name << " (ID:" << l.id << ", " << nonDemonDiffName(l.stars)
			   << ", " << l.percent << "%, " << l.attempts << " atts)\n";
		}

		s_cachedProfile = ss.str();
		s_hasCache = true;
		return s_cachedProfile;
	}

	static LevelFocusContext fromLevel(GJGameLevel* level) {
		LevelFocusContext ctx;
		if (!level) return ctx;
		ctx.source = PopupSource::LevelInfo;
		ctx.active = true;
		ctx.id = level->m_levelID.value();
		ctx.name = level->m_levelName;
		ctx.creator = level->m_creatorName;
		ctx.stars = level->m_stars.value();
		ctx.demonDiff = level->m_demonDifficulty;
		ctx.isDemon = (level->m_demon.value() > 0) || (ctx.stars == 10);
		ctx.percent = level->m_normalPercent.value();
		ctx.attempts = level->m_attempts.value();
		ctx.length = level->m_levelLength;
		return ctx;
	}

	static LevelFocusContext fromEditor(LevelEditorLayer* editor) {
		LevelFocusContext ctx;
		ctx.source = PopupSource::Editor;
		if (!editor) return ctx;

		ctx.editorObjectCount = editor->m_objects ? static_cast<int>(editor->m_objects->count()) : 0;
		if (editor->m_level) {
			ctx.active = true;
			ctx.id = editor->m_level->m_levelID.value();
			ctx.name = editor->m_level->m_levelName;
			ctx.editorSongID = editor->m_level->m_songID;
			ctx.editorAudioTrack = editor->m_level->m_audioTrack;
		}
		return ctx;
	}
};
