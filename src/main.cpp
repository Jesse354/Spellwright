// Stage 3a: effect-based crafting engine, tested with hard-coded spells.
//
// What this stage proves:
//   1. The plugin can list the magic effects in every spell the player knows, and keep them unlocked.
//   2. A slot can be rebuilt as a real spell from effects plus a target, focus, magnitude, duration and area.
//   3. The game prices the result, and our 1x / 2x / 4x curve is applied to the average.
//   4. Self-targeted area spells behave as we want (see STAGE3A.md for the in-game checks).
//   5. Recipes and unlocked effects are stored in the SKSE co-save and rebuilt on every load.
//
// There is no journal UI yet. Four test spells are created once per save, when you load it.

#include "Persistence.h"
#include "Slots.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>

namespace logger = SKSE::log;

namespace
{
	using namespace Spellwright;
	using EffectFlag = RE::EffectSetting::EffectSettingData::Flag;

	constexpr auto kFireAndForget = static_cast<std::int32_t>(RE::MagicSystem::CastingType::kFireAndForget);
	constexpr auto kConcentration = static_cast<std::int32_t>(RE::MagicSystem::CastingType::kConcentration);
	constexpr auto kTouch = static_cast<std::int32_t>(RE::MagicSystem::Delivery::kTouch);
	constexpr auto kSelf = static_cast<std::int32_t>(RE::MagicSystem::Delivery::kSelf);
	constexpr auto kAimed = static_cast<std::int32_t>(RE::MagicSystem::Delivery::kAimed);

	void RunDataChecks()
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			logger::error("Data check FAILED: TESDataHandler singleton is null.");
			return;
		}
		logger::info("Data check: {} spell records are loaded.", dataHandler->GetFormArray<RE::SpellItem>().size());

		const auto slots = CountSlots();
		if (slots == kSlotCount) {
			logger::info("Slot pool OK: found all {} slots in {}.", slots, kPluginName);
		} else {
			logger::error("Slot pool PROBLEM: found {} of {} slots. Is {} installed and enabled?", slots, kSlotCount, kPluginName);
		}
	}

	// The first visible effect of a spell.
	const RE::Effect* FirstEffect(const RE::SpellItem* a_spell)
	{
		for (const auto* effect : a_spell->effects) {
			if (effect && effect->baseEffect && !effect->baseEffect->data.flags.all(EffectFlag::kHideInUI)) {
				return effect;
			}
		}
		return nullptr;
	}

	// A vanilla spell by its in-game name. Several spells can share a name (Ancano's "Sparks" has
	// magnitude 1), so the strongest match wins. Tries each name in turn.
	RE::SpellItem* FindSkyrimSpell(std::initializer_list<std::string_view> a_names)
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			return nullptr;
		}
		for (const auto name : a_names) {
			RE::SpellItem* best = nullptr;
			float          bestMagnitude = -1.0f;
			for (auto* spell : dataHandler->GetFormArray<RE::SpellItem>()) {
				if (!spell || spell->GetSpellType() != RE::MagicSystem::SpellType::kSpell || spell->effects.empty()) {
					continue;
				}
				const auto* file = spell->GetFile(0);
				if (!file || !IEquals(file->GetFilename(), "Skyrim.esm")) {
					continue;
				}
				const char* spellName = spell->GetName();
				if (!spellName || name != spellName) {
					continue;
				}
				const auto* effect = FirstEffect(spell);
				if (effect && effect->effectItem.magnitude > bestMagnitude) {
					best = spell;
					bestMagnitude = effect->effectItem.magnitude;
				}
			}
			if (best) {
				return best;
			}
		}
		return nullptr;
	}

	// Adds the first effect of a vanilla spell to a recipe, with scaled magnitude and duration.
	bool AddEffectFrom(Recipe& a_recipe, RE::SpellItem* a_spell, float a_magnitudeScale, float a_durationScale,
		std::optional<std::uint32_t> a_area = std::nullopt)
	{
		if (!a_spell) {
			logger::warn("Test '{}': a source spell was not found, so that effect is skipped.", a_recipe.name);
			return false;
		}
		const auto* effect = FirstEffect(a_spell);
		if (!effect) {
			logger::warn("Test '{}': '{}' has no usable effect.", a_recipe.name, a_spell->GetName());
			return false;
		}

		EffectEntry entry;
		if (!MakeRef(effect->baseEffect, entry.effect)) {
			return false;
		}
		entry.magnitude = effect->effectItem.magnitude * a_magnitudeScale;
		entry.duration = static_cast<std::uint32_t>(std::lround(static_cast<float>(effect->effectItem.duration) * a_durationScale));
		entry.area = a_area.value_or(effect->effectItem.area);
		a_recipe.effects.push_back(std::move(entry));

		logger::info("Test '{}': effect '{}' taken from '{}' (the source spell itself costs {:.1f}).",
			a_recipe.name, effect->baseEffect->GetName(), a_spell->GetName(), a_spell->CalculateMagickaCost(nullptr));
		return true;
	}

	void AddTest(Recipe a_recipe)
	{
		if (a_recipe.effects.empty()) {
			logger::warn("Test '{}': no effects could be gathered, so it was not built.", a_recipe.name);
			return;
		}
		if (BuildSlot(a_recipe)) {
			Recipes().push_back(std::move(a_recipe));
		}
	}

	// Hard-coded test spells in slots 0 to 6. They are a test matrix for how the engine treats
	// self-targeted area spells, so the log and your observations show what a hook has to change.
	void CreateTestSpells()
	{
		const auto fireball = FindSkyrimSpell({ "Fireball", "Firebolt", "Fire Bolt" });
		const auto healing = FindSkyrimSpell({ "Healing", "Fast Healing" });

		const auto makeFire = [&](std::uint32_t a_slot, const char* a_name, std::int32_t a_delivery) {
			Recipe recipe;
			recipe.slot = a_slot;
			recipe.name = a_name;
			recipe.castingType = kFireAndForget;
			recipe.delivery = a_delivery;
			AddEffectFrom(recipe, fireball, 0.5f, 1.0f, 20);
			AddTest(std::move(recipe));
		};

		// Fire, three deliveries, to see which one makes a burst that hurts others but not you.
		makeFire(0, "Spellwright Test 1: Fire Self Area", kSelf);
		makeFire(1, "Spellwright Test 2: Fire Touch Area", kTouch);
		makeFire(2, "Spellwright Test 3: Fire Aimed Area", kAimed);

		{  // Healing, self, area 20: the engine heals others but skipped the caster.
			Recipe recipe;
			recipe.slot = 3;
			recipe.name = "Spellwright Test 4: Heal Self Area";
			recipe.castingType = kFireAndForget;
			recipe.delivery = kSelf;
			AddEffectFrom(recipe, healing, 3.0f, 1.0f, 20);
			AddTest(std::move(recipe));
		}
		{  // Same healing twice: one copy with no area (the caster) and one with an area (everyone else).
			Recipe recipe;
			recipe.slot = 4;
			recipe.name = "Spellwright Test 5: Heal Self Plus Area";
			recipe.castingType = kFireAndForget;
			recipe.delivery = kSelf;
			AddEffectFrom(recipe, healing, 3.0f, 1.0f, 0);
			AddEffectFrom(recipe, healing, 3.0f, 1.0f, 20);
			AddTest(std::move(recipe));
		}
		{  // Three effects on one beam: checks the 4/3 cost factor and mixed elements.
			Recipe recipe;
			recipe.slot = 5;
			recipe.name = "Spellwright Test 6: Triple Beam";
			recipe.castingType = kConcentration;
			recipe.delivery = kAimed;
			AddEffectFrom(recipe, FindSkyrimSpell({ "Flames" }), 0.5f, 1.0f, 0);
			AddEffectFrom(recipe, FindSkyrimSpell({ "Frostbite" }), 0.5f, 1.0f, 0);
			AddEffectFrom(recipe, FindSkyrimSpell({ "Sparks" }), 0.5f, 1.0f, 0);
			AddTest(std::move(recipe));
		}
		{  // A self buff with a raised magnitude: armor points.
			Recipe recipe;
			recipe.slot = 6;
			recipe.name = "Spellwright Test 7: Ironflesh";
			recipe.castingType = kFireAndForget;
			recipe.delivery = kSelf;
			AddEffectFrom(recipe, FindSkyrimSpell({ "Ironflesh", "Stoneflesh", "Oakflesh" }), 1.0f, 1.0f, 0);
			AddTest(std::move(recipe));
		}
	}

	void LogKnownEffects(const std::vector<KnownEffect>& a_known, std::size_t a_newlyUnlocked)
	{
		logger::info("Known effects: {} found in the spells the player knows, {} newly unlocked, {} unlocked in total.",
			a_known.size(), a_newlyUnlocked, Unlocked().size());
		for (const auto& known : a_known) {
			logger::info("    '{}': {}, school {}, strongest in '{}' (magnitude {:.1f}, duration {}, area {}), "
						 "flags: no magnitude {}, no duration {}, no area {}.",
				known.effect->GetName(),
				known.effect->IsHostile() ? "hostile" : "beneficial",
				static_cast<int>(known.effect->GetMagickSkill()),
				known.strongestSpell, known.magnitude, known.duration, known.area,
				known.effect->data.flags.all(EffectFlag::kNoMagnitude),
				known.effect->data.flags.all(EffectFlag::kNoDuration),
				known.effect->data.flags.all(EffectFlag::kNoArea));
		}
	}

	// Runs after every successful load of a save.
	void OnPostLoadGame()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !player->GetParentCell()) {
			logger::warn("Post-load: the player is not ready, so nothing was changed.");
			return;
		}

		// Unlock every effect in the spells the player knows right now.
		const auto known = ScanKnownEffects();
		LogKnownEffects(known, RecordUnlocks(known));

		// Stage 3a only: the test spells are rebuilt from scratch on every load, so changes to
		// their definitions take effect without starting a new game.
		auto& recipes = Recipes();
		std::erase_if(recipes, [](const Recipe& a_recipe) { return a_recipe.name.starts_with("Spellwright Test"); });

		// A slot with no recipe must not stay on the player. This covers a missing co-save,
		// an old-format recipe, and a custom spell whose effects were uninstalled.
		for (std::uint32_t i = 0; i < kSlotCount; ++i) {
			auto* slot = GetSlot(i);
			if (!slot || !player->HasSpell(slot)) {
				continue;
			}
			const bool hasRecipe = std::ranges::any_of(recipes, [i](const Recipe& a_recipe) { return a_recipe.slot == i; });
			if (!hasRecipe) {
				player->RemoveSpell(slot);
				logger::info("Post-load: removed slot {} from the player because it has no recipe.", i);
			}
		}

		// Stage 3a only: create the test spells.
		CreateTestSpells();
		if (!recipes.empty()) {
			RE::SendHUDMessage::ShowHUDMessage("Spellwright: test spells created.");
		}

		// Give the player every spell that has a recipe.
		for (const auto& recipe : recipes) {
			auto* slot = GetSlot(recipe.slot);
			if (slot && !player->HasSpell(slot)) {
				player->AddSpell(slot);
				logger::info("Post-load: gave the player '{}' (slot {}).", recipe.name, recipe.slot);
			}
		}
	}

	void OnSKSEMessage(SKSE::MessagingInterface::Message* a_message)
	{
		if (!a_message) {
			return;
		}
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			logger::info("Skyrim finished loading data (kDataLoaded).");
			RunDataChecks();
			SetDataReady();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			logger::info("A save finished loading (kPostLoadGame).");
			OnPostLoadGame();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	// Sets up the log file: Documents/My Games/<Skyrim>/SKSE/<plugin name>.log
	SKSE::Init(a_skse);

	logger::info("Spellwright stage 3a loaded.");
	logger::info("Skyrim runtime version: {}", a_skse->RuntimeVersion().string("."));
	logger::info("SKSE version: 0x{:08X}", a_skse->SKSEVersion());

	const auto* messaging = SKSE::GetMessagingInterface();
	if (!messaging || !messaging->RegisterListener(OnSKSEMessage)) {
		logger::error("Could not register the SKSE message listener.");
		return false;
	}

	Spellwright::RegisterSerialization();
	logger::info("Message listener and save-game callbacks registered.");
	return true;
}
