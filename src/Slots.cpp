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

	namespace
	{
		// The engine works out each effect's price when it loads a spell and stores it in Effect::cost.
		// Effects we build start at zero, so we price them from an existing spell that uses the same
		// effect: price = reference price x (our numbers / the reference's numbers).
		struct CostReference
		{
			float         cost{ 0.0f };
			float         magnitude{ 1.0f };
			std::uint32_t duration{ 1 };
			std::uint32_t area{ 0 };
			std::string   spellName;
		};

		float CostShape(float a_magnitude, std::uint32_t a_duration, std::uint32_t a_area)
		{
			const float m = (std::max)(a_magnitude, 1.0f);
			const float d = static_cast<float>((std::max)(a_duration, 1u));
			const float area = 1.0f + static_cast<float>(a_area) / 10.0f;  // provisional, to be calibrated from logs
			return std::pow(m * d, 1.1f) * area;
		}

		const CostReference* FindCostReference(RE::EffectSetting* a_effect)
		{
			static std::unordered_map<RE::EffectSetting*, CostReference> cache;
			if (const auto it = cache.find(a_effect); it != cache.end()) {
				return it->second.cost > 0.0f ? &it->second : nullptr;
			}

			CostReference best;
			if (auto* dataHandler = RE::TESDataHandler::GetSingleton()) {
				for (auto* spell : dataHandler->GetFormArray<RE::SpellItem>()) {
					if (!spell || spell->GetSpellType() != RE::MagicSystem::SpellType::kSpell) {
						continue;
					}
					const auto* file = spell->GetFile(0);
					if (file && IEquals(file->GetFilename(), kPluginName)) {
						continue;
					}
					for (const auto* effect : spell->effects) {
						if (!effect || effect->baseEffect != a_effect || effect->cost <= 0.0f) {
							continue;
						}
						const float strength = CostShape(effect->effectItem.magnitude, effect->effectItem.duration, 0);
						const float bestStrength = CostShape(best.magnitude, best.duration, 0);
						if (best.cost <= 0.0f || strength > bestStrength) {
							best.cost = effect->cost;
							best.magnitude = effect->effectItem.magnitude;
							best.duration = effect->effectItem.duration;
							best.area = effect->effectItem.area;
							best.spellName = spell->GetName() ? spell->GetName() : "";
						}
					}
				}
			}
			const auto& stored = cache.emplace(a_effect, std::move(best)).first->second;
			return stored.cost > 0.0f ? &stored : nullptr;
		}

		bool IsHostileEffect(const RE::EffectSetting* a_effect)
		{
			return a_effect && (a_effect->IsHostile() || a_effect->IsDetrimental());
		}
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

		// Let the game do its own setup first (main effect and so on), then price and flag things ourselves.
		slot->data.flags.reset(RE::SpellItem::SpellFlag::kCostOverride);
		slot->InitItemImpl();

		std::int32_t hostile = 0;
		for (std::size_t i = 0; i < count; ++i) {
			if (IsHostileEffect(resolved[i])) {
				++hostile;
			}
		}
		slot->hostileCount = hostile;
		if (!slot->avEffectSetting) {
			if (const auto* costliest = slot->GetCostliestEffectItem()) {
				slot->avEffectSetting = costliest->baseEffect;
			}
		}

		// Price each effect from a reference spell, then apply the curve:
		// average of the effect prices, times 2 to the power (effects - 1).
		float                    rawSum = 0.0f;
		std::vector<std::string> priceNotes;
		for (std::size_t i = 0; i < count; ++i) {
			RE::Effect*       dest = pool[i];
			const auto&       entry = a_recipe.effects[i];
			const auto* const reference = FindCostReference(resolved[i]);
			if (reference) {
				const float ratio = CostShape(entry.magnitude, entry.duration, entry.area) /
				                    CostShape(reference->magnitude, reference->duration, reference->area);
				dest->cost = reference->cost * ratio;
				priceNotes.push_back(std::format("'{}' priced from '{}' (it costs {:.2f} at magnitude {:.1f}, duration {}, area {}) -> {:.2f}",
					resolved[i]->GetName(), reference->spellName, reference->cost, reference->magnitude,
					reference->duration, reference->area, dest->cost));
			} else {
				const float shape = CostShape(entry.magnitude, entry.duration, entry.area);
				dest->cost = (std::max)(resolved[i]->data.baseCost, 0.1f) * shape;
				priceNotes.push_back(std::format("'{}' has no reference spell, so base cost {:.2f} x {:.2f} -> {:.2f}",
					resolved[i]->GetName(), resolved[i]->data.baseCost, shape, dest->cost));
			}
			rawSum += dest->cost;
		}
		const float multiplier = static_cast<float>(1u << (count - 1));
		const float scale = multiplier / static_cast<float>(count);
		for (std::size_t i = 0; i < count; ++i) {
			pool[i]->cost *= scale;  // the effect prices now add up to the curved total
		}
		const float curved = rawSum * scale;
		// The game adds the effect prices up, so the manual-cost flag stays off. The number is also kept
		// in costOverride in case something reads it directly.
		slot->data.costOverride = (std::max<std::int32_t>)(1, static_cast<std::int32_t>(std::lround(curved)));

		logger::info("Slot {} built: '{}', {} effect(s), casting type {}, delivery {}.",
			a_recipe.slot, a_recipe.name, count, a_recipe.castingType, a_recipe.delivery);
		for (std::size_t i = 0; i < count; ++i) {
			logger::info("    effect {}: '{}' magnitude {:.1f}, area {}, duration {}.",
				i + 1, resolved[i]->GetName(), a_recipe.effects[i].magnitude,
				a_recipe.effects[i].area, a_recipe.effects[i].duration);
			const auto& md = resolved[i]->data;
			logger::info("        effect's own settings: casting type {}, delivery {}, archetype {}, projectile {}, explosion {}, "
						 "hostile {}, detrimental {}, recover {}.",
				static_cast<int>(md.castingType), static_cast<int>(md.delivery), static_cast<int>(md.archetype),
				md.projectileBase != nullptr, md.explosion != nullptr,
				md.flags.all(EffectFlag::kHostile), md.flags.all(EffectFlag::kDetrimental), md.flags.all(EffectFlag::kRecover));
		}
		for (const auto& note : priceNotes) {
			logger::info("    {}", note);
		}
		logger::info("    effect prices add up to {:.2f}, curve x{:.0f} on the average gives {:.2f}, game reports {:.2f}, hostile effects {}.",
			rawSum, multiplier, curved, slot->CalculateMagickaCost(nullptr), slot->hostileCount);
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
