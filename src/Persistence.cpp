#include "Persistence.h"

#include <algorithm>
#include <vector>

namespace logger = SKSE::log;

namespace Spellwright
{
	namespace
	{
		constexpr std::uint32_t MakeID(char a, char b, char c, char d)
		{
			return (static_cast<std::uint32_t>(static_cast<unsigned char>(a)) << 24) |
			       (static_cast<std::uint32_t>(static_cast<unsigned char>(b)) << 16) |
			       (static_cast<std::uint32_t>(static_cast<unsigned char>(c)) << 8) |
			       static_cast<std::uint32_t>(static_cast<unsigned char>(d));
		}

		constexpr std::uint32_t kUniqueID = MakeID('S', 'P', 'W', 'R');         // identifies our co-save block
		constexpr std::uint32_t kRecipesRecord = MakeID('R', 'C', 'P', 'S');    // the recipe list
		constexpr std::uint32_t kRecipesVersion = 2;                            // 2: effect based
		constexpr std::uint32_t kUnlockedRecord = MakeID('U', 'N', 'L', 'K');   // the unlocked effects
		constexpr std::uint32_t kUnlockedVersion = 1;
		constexpr std::uint32_t kMaxStringLength = 512;
		constexpr std::uint32_t kMaxUnlocked = 20000;

		bool g_dataReady = false;

		bool WriteString(SKSE::SerializationInterface* a_intfc, const std::string& a_text)
		{
			const auto length = static_cast<std::uint32_t>(a_text.size());
			if (!a_intfc->WriteRecordData(length)) {
				return false;
			}
			return length == 0 || a_intfc->WriteRecordData(a_text.data(), length);
		}

		bool ReadString(SKSE::SerializationInterface* a_intfc, std::string& a_text)
		{
			std::uint32_t length = 0;
			if (a_intfc->ReadRecordData(length) != sizeof(length) || length > kMaxStringLength) {
				return false;
			}
			a_text.assign(length, '\0');
			return length == 0 || a_intfc->ReadRecordData(a_text.data(), length) == length;
		}

		bool WriteRef(SKSE::SerializationInterface* a_intfc, const FormRef& a_ref)
		{
			return WriteString(a_intfc, a_ref.plugin) && a_intfc->WriteRecordData(a_ref.localID);
		}

		bool ReadRef(SKSE::SerializationInterface* a_intfc, FormRef& a_ref)
		{
			return ReadString(a_intfc, a_ref.plugin) &&
			       a_intfc->ReadRecordData(a_ref.localID) == sizeof(a_ref.localID);
		}

		void OnRevert(SKSE::SerializationInterface*)
		{
			Recipes().clear();
			Unlocked().clear();
			if (!g_dataReady) {
				return;
			}
			for (std::uint32_t i = 0; i < kSlotCount; ++i) {
				BlankSlot(i);
			}
			logger::info("Revert: all slots cleared.");
		}

		void OnSave(SKSE::SerializationInterface* a_intfc)
		{
			// Recipes
			if (a_intfc->OpenRecord(kRecipesRecord, kRecipesVersion)) {
				const auto& recipes = Recipes();
				bool        ok = a_intfc->WriteRecordData(static_cast<std::uint32_t>(recipes.size()));
				for (const auto& recipe : recipes) {
					ok = ok && a_intfc->WriteRecordData(recipe.slot);
					ok = ok && WriteString(a_intfc, recipe.name);
					ok = ok && a_intfc->WriteRecordData(recipe.castingType);
					ok = ok && a_intfc->WriteRecordData(recipe.delivery);
					ok = ok && a_intfc->WriteRecordData(static_cast<std::uint32_t>(recipe.effects.size()));
					for (const auto& entry : recipe.effects) {
						ok = ok && WriteRef(a_intfc, entry.effect);
						ok = ok && a_intfc->WriteRecordData(entry.magnitude);
						ok = ok && a_intfc->WriteRecordData(entry.area);
						ok = ok && a_intfc->WriteRecordData(entry.duration);
					}
				}
				if (ok) {
					logger::info("Save: wrote {} recipe(s).", recipes.size());
				} else {
					logger::error("Save: writing the recipes failed part way.");
				}
			} else {
				logger::error("Save: could not open the recipe record.");
			}

			// Unlocked effects
			if (a_intfc->OpenRecord(kUnlockedRecord, kUnlockedVersion)) {
				const auto& unlocked = Unlocked();
				bool        ok = a_intfc->WriteRecordData(static_cast<std::uint32_t>(unlocked.size()));
				for (const auto& ref : unlocked) {
					ok = ok && WriteRef(a_intfc, ref);
				}
				if (ok) {
					logger::info("Save: wrote {} unlocked effect(s).", unlocked.size());
				} else {
					logger::error("Save: writing the unlocked effects failed part way.");
				}
			} else {
				logger::error("Save: could not open the unlocked-effects record.");
			}
		}

		bool ReadRecipe(SKSE::SerializationInterface* a_intfc, Recipe& a_recipe)
		{
			std::uint32_t effectCount = 0;
			if (a_intfc->ReadRecordData(a_recipe.slot) != sizeof(a_recipe.slot) ||
				!ReadString(a_intfc, a_recipe.name) ||
				a_intfc->ReadRecordData(a_recipe.castingType) != sizeof(a_recipe.castingType) ||
				a_intfc->ReadRecordData(a_recipe.delivery) != sizeof(a_recipe.delivery) ||
				a_intfc->ReadRecordData(effectCount) != sizeof(effectCount) ||
				effectCount > kMaxEffects) {
				return false;
			}
			for (std::uint32_t i = 0; i < effectCount; ++i) {
				EffectEntry entry;
				if (!ReadRef(a_intfc, entry.effect) ||
					a_intfc->ReadRecordData(entry.magnitude) != sizeof(entry.magnitude) ||
					a_intfc->ReadRecordData(entry.area) != sizeof(entry.area) ||
					a_intfc->ReadRecordData(entry.duration) != sizeof(entry.duration)) {
					return false;
				}
				a_recipe.effects.push_back(std::move(entry));
			}
			return true;
		}

		void ReadRecipes(SKSE::SerializationInterface* a_intfc)
		{
			auto&         recipes = Recipes();
			std::uint32_t count = 0;
			if (a_intfc->ReadRecordData(count) != sizeof(count) || count > kSlotCount) {
				logger::error("Load: the recipe record is damaged.");
				return;
			}
			for (std::uint32_t i = 0; i < count; ++i) {
				Recipe recipe;
				if (!ReadRecipe(a_intfc, recipe)) {
					logger::error("Load: recipe {} of {} is damaged, so the rest are skipped.", i + 1, count);
					return;
				}
				recipes.push_back(std::move(recipe));
			}
		}

		void ReadUnlocked(SKSE::SerializationInterface* a_intfc)
		{
			auto&         unlocked = Unlocked();
			std::uint32_t count = 0;
			if (a_intfc->ReadRecordData(count) != sizeof(count) || count > kMaxUnlocked) {
				logger::error("Load: the unlocked-effects record is damaged.");
				return;
			}
			for (std::uint32_t i = 0; i < count; ++i) {
				FormRef ref;
				if (!ReadRef(a_intfc, ref)) {
					logger::error("Load: unlocked effect {} of {} is damaged, so the rest are skipped.", i + 1, count);
					return;
				}
				unlocked.push_back(std::move(ref));
			}
		}

		void OnLoad(SKSE::SerializationInterface* a_intfc)
		{
			Recipes().clear();
			Unlocked().clear();

			std::uint32_t type = 0;
			std::uint32_t version = 0;
			std::uint32_t length = 0;
			while (a_intfc->GetNextRecordInfo(type, version, length)) {
				if (type == kRecipesRecord) {
					if (version == kRecipesVersion) {
						ReadRecipes(a_intfc);
					} else {
						logger::warn("Load: recipe record has version {}, expected {}. Skipping it.", version, kRecipesVersion);
					}
				} else if (type == kUnlockedRecord) {
					if (version == kUnlockedVersion) {
						ReadUnlocked(a_intfc);
					} else {
						logger::warn("Load: unlocked-effects record has version {}, expected {}. Skipping it.", version, kUnlockedVersion);
					}
				}
			}
			logger::info("Load: read {} recipe(s) and {} unlocked effect(s) from the save.", Recipes().size(), Unlocked().size());

			if (!g_dataReady) {
				return;
			}

			// Unlocked effects whose mod is gone are dropped.
			auto* dataHandler = RE::TESDataHandler::GetSingleton();
			if (dataHandler) {
				const auto before = Unlocked().size();
				std::erase_if(Unlocked(), [dataHandler](const FormRef& a_ref) {
					return dataHandler->LookupForm<RE::EffectSetting>(a_ref.localID, a_ref.plugin) == nullptr;
				});
				if (Unlocked().size() != before) {
					logger::warn("Load: dropped {} unlocked effect(s) whose mod is missing.", before - Unlocked().size());
				}
			}

			// Rebuild every slot. A recipe whose effects are gone is dropped, which frees its slot.
			// The player's copy of that spell is removed after the game finishes loading.
			std::erase_if(Recipes(), [](const Recipe& a_recipe) { return !BuildSlot(a_recipe); });
			logger::info("Load: {} recipe(s) rebuilt.", Recipes().size());
		}
	}

	std::vector<Recipe>& Recipes()
	{
		static std::vector<Recipe> recipes;
		return recipes;
	}

	std::vector<FormRef>& Unlocked()
	{
		static std::vector<FormRef> unlocked;
		return unlocked;
	}

	std::size_t RecordUnlocks(const std::vector<KnownEffect>& a_known)
	{
		auto&       unlocked = Unlocked();
		std::size_t added = 0;
		for (const auto& known : a_known) {
			FormRef ref;
			if (!MakeRef(known.effect, ref)) {
				continue;
			}
			const bool present = std::ranges::any_of(unlocked, [&](const FormRef& a_other) {
				return a_other.localID == ref.localID && IEquals(a_other.plugin, ref.plugin);
			});
			if (!present) {
				unlocked.push_back(std::move(ref));
				++added;
			}
		}
		return added;
	}

	void SetDataReady()
	{
		g_dataReady = true;
	}

	void RegisterSerialization()
	{
		const auto* serialization = SKSE::GetSerializationInterface();
		serialization->SetUniqueID(kUniqueID);
		serialization->SetRevertCallback(OnRevert);
		serialization->SetSaveCallback(OnSave);
		serialization->SetLoadCallback(OnLoad);
	}
}
