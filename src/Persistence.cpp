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
		constexpr std::uint32_t kRecipesVersion = 3;                            // 3: effects copied from known spells
		constexpr std::uint32_t kMaxStringLength = 512;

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
						ok = ok && WriteRef(a_intfc, entry.sourceSpell);
						ok = ok && a_intfc->WriteRecordData(entry.sourceIndex);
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
					!ReadRef(a_intfc, entry.sourceSpell) ||
					a_intfc->ReadRecordData(entry.sourceIndex) != sizeof(entry.sourceIndex) ||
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

		void OnLoad(SKSE::SerializationInterface* a_intfc)
		{
			Recipes().clear();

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
				}
			}
			logger::info("Load: read {} recipe(s) from the save.", Recipes().size());

			if (!g_dataReady) {
				return;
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
