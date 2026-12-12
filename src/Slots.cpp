#include "Slots.h"

#include <array>
#include <cmath>
#include <format>
#include <unordered_map>
#include <vector>

namespace logger = SKSE::log;

namespace Spellwright
{
	namespace
	{
		using EffectFlag = RE::EffectSetting::EffectSettingData::Flag;

		// Effect objects we hand to slot spells. They are reused on every rebuild and never freed,
		// because the game may still point at an old one for a moment while a save loads.
		std::array<std::vector<RE::Effect*>, kSlotCount> g_pool;

		std::string DefaultName(std::uint32_t a_index)
		{
			return std::format("Spellwright Slot {:03}", a_index + 1);
		}

		void ClearEffects(RE::SpellItem* a_slot)
		{
			a_slot->effects.clear();
			a_slot->hostileCount = 0;
			a_slot->avEffectSetting = nullptr;
		}

		// Collects every spell the player knows.
		class SpellCollector : public RE::Actor::ForEachSpellVisitor
		{
		public:
			RE::BSContainer::ForEachResult Visit(RE::SpellItem* a_spell) override
			{
				if (a_spell) {
					spells.push_back(a_spell);
				}
				return RE::BSContainer::ForEachResult::kContinue;
			}

			std::vector<RE::SpellItem*> spells;
		};
	}

	RE::SpellItem* GetSlot(std::uint32_t a_index)
	{
		if (a_index >= kSlotCount) {
			return nullptr;
		}
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			return nullptr;
		}
		return dataHandler->LookupForm<RE::SpellItem>(kFirstSlotLocalID + a_index, kPluginName);
	}

	std::uint32_t CountSlots()
	{
		std::uint32_t found = 0;
		for (std::uint32_t i = 0; i < kSlotCount; ++i) {
			if (GetSlot(i)) {
				++found;
			}
		}
		return found;
	}

	void BlankSlot(std::uint32_t a_index)
	{
		auto* slot = GetSlot(a_index);
		if (!slot) {
			return;
		}
		ClearEffects(slot);
		slot->data.costOverride = 0;
		const auto name = DefaultName(a_index);
		slot->SetFullName(name.c_str());
	}

	bool MakeRef(const RE::TESForm* a_form, FormRef& a_out)
	{
		if (!a_form) {
			return false;
		}
		const auto* file = a_form->GetFile(0);
		if (!file) {
			return false;
		}
		a_out.plugin = std::string(file->GetFilename());
		a_out.localID = a_form->GetLocalFormID();
		return true;
	}

	bool BuildSlot(const Recipe& a_recipe)
	{
		using CastingType = RE::MagicSystem::CastingType;
		using Delivery = RE::MagicSystem::Delivery;

		auto* slot = GetSlot(a_recipe.slot);
		if (!slot) {
			logger::error("Slot {} not found. Is {} enabled?", a_recipe.slot, kPluginName);
			return false;
		}
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			return false;
		}

		const auto count = a_recipe.effects.size();
		if (count == 0 || count > kMaxEffects) {
			logger::error("Slot {}: a recipe needs 1 to {} effects, got {}.", a_recipe.slot, kMaxEffects, count);
			return false;
		}

		const auto castingType = static_cast<CastingType>(a_recipe.castingType);
		const auto delivery = static_cast<Delivery>(a_recipe.delivery);
		if (castingType != CastingType::kFireAndForget && castingType != CastingType::kConcentration) {
			logger::error("Slot {}: casting type {} is not supported.", a_recipe.slot, a_recipe.castingType);
			return false;
		}
		if (delivery != Delivery::kSelf && delivery != Delivery::kTouch && delivery != Delivery::kAimed) {
			logger::error("Slot {}: delivery {} is not supported.", a_recipe.slot, a_recipe.delivery);
			return false;
		}

		// Step 1: resolve every effect. If any is missing the whole spell is dropped.
		std::vector<RE::EffectSetting*> resolved;
		for (const auto& entry : a_recipe.effects) {
			auto* effect = dataHandler->LookupForm<RE::EffectSetting>(entry.effect.localID, entry.effect.plugin);
			if (!effect) {
				logger::warn("Slot {}: effect 0x{:X} from '{}' is missing, so '{}' will be removed.",
					a_recipe.slot, entry.effect.localID, entry.effect.plugin, a_recipe.name);
				return false;
			}
			resolved.push_back(effect);
		}

		// Step 2: everything checks out, so write the slot.
		ClearEffects(slot);
		auto& pool = g_pool[a_recipe.slot];
		for (std::size_t i = 0; i < count; ++i) {
			if (i >= pool.size()) {
				pool.push_back(new RE::Effect());
			}
			RE::Effect* dest = pool[i];
			dest->baseEffect = resolved[i];
			dest->effectItem.magnitude = a_recipe.effects[i].magnitude;
			dest->effectItem.area = a_recipe.effects[i].area;
			dest->effectItem.duration = a_recipe.effects[i].duration;
			dest->cost = 0.0f;
			slot->effects.push_back(dest);
		}

		slot->data.spellType = RE::MagicSystem::SpellType::kSpell;
		slot->data.castingType = castingType;
		slot->data.delivery = delivery;
		slot->data.chargeTime = 0.0f;
		slot->data.castDuration = 0.0f;
		slot->data.range = 0.0f;
		slot->SetFullName(a_recipe.name.c_str());

		// Let the game price the effects first: clear the manual-cost flag and run its own setup,
		// which works out each effect's cost and the spell's hostile count and main effect.
		slot->data.flags.reset(RE::SpellItem::SpellFlag::kCostOverride);
		slot->InitItemImpl();

		std::int32_t hostile = 0;
		for (const auto* effect : slot->effects) {
			if (effect && effect->IsHostile()) {
				++hostile;
			}
		}
		slot->hostileCount = hostile;
		if (!slot->avEffectSetting) {
			if (const auto* costliest = slot->GetCostliestEffectItem()) {
				slot->avEffectSetting = costliest->baseEffect;
			}
		}

		// Cost: the game's price for all effects, averaged, times 2 to the power (effects - 1).
		const float engineSum = slot->CalculateMagickaCost(nullptr);
		const float multiplier = static_cast<float>(1u << (count - 1));
		const float curved = engineSum / static_cast<float>(count) * multiplier;
		slot->data.costOverride = (std::max<std::int32_t>)(1, static_cast<std::int32_t>(std::lround(curved)));
		slot->data.flags.set(RE::SpellItem::SpellFlag::kCostOverride);

		logger::info("Slot {} built: '{}', {} effect(s), casting type {}, delivery {}.",
			a_recipe.slot, a_recipe.name, count, a_recipe.castingType, a_recipe.delivery);
		for (std::size_t i = 0; i < count; ++i) {
			logger::info("    effect {}: '{}' magnitude {:.1f}, area {}, duration {}.",
				i + 1, resolved[i]->GetName(), a_recipe.effects[i].magnitude,
				a_recipe.effects[i].area, a_recipe.effects[i].duration);
		}
		logger::info("    game price of the effects {:.1f}, curve x{:.0f} on the average, final cost {}, game now reports {:.1f}, hostile effects {}.",
			engineSum, multiplier, slot->data.costOverride, slot->CalculateMagickaCost(nullptr), slot->hostileCount);
		return true;
	}

	std::vector<KnownEffect> ScanKnownEffects()
	{
		std::vector<KnownEffect> found;

		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return found;
		}

		SpellCollector collector;
		player->VisitSpells(collector);

		std::unordered_map<RE::EffectSetting*, std::size_t> index;
		for (auto* spell : collector.spells) {
			if (spell->GetSpellType() != RE::MagicSystem::SpellType::kSpell) {
				continue;
			}
			const auto* file = spell->GetFile(0);
			if (file && IEquals(file->GetFilename(), kPluginName)) {
				continue;  // our own custom spells never unlock anything
			}

			for (const auto* effect : spell->effects) {
				if (!effect || !effect->baseEffect) {
					continue;
				}
				auto* mgef = effect->baseEffect;
				if (mgef->data.flags.all(EffectFlag::kHideInUI)) {
					continue;
				}

				const auto [it, inserted] = index.try_emplace(mgef, found.size());
				if (inserted) {
					KnownEffect known;
					known.effect = mgef;
					found.push_back(std::move(known));
				}
				auto& known = found[it->second];
				if (known.strongestSpell.empty() || effect->effectItem.magnitude > known.magnitude) {
					known.strongestSpell = spell->GetName();
				}
				known.magnitude = (std::max)(known.magnitude, effect->effectItem.magnitude);
				known.duration = (std::max)(known.duration, effect->effectItem.duration);
				known.area = (std::max)(known.area, effect->effectItem.area);
			}
		}
		return found;
	}
}
