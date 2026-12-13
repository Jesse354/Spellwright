#include "Slots.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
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

		// How the price of an effect changes with its numbers. The exponent was confirmed from the
		// game's own prices for Fireball at two magnitudes.
		float CostShape(float a_magnitude, std::uint32_t a_duration)
		{
			const float m = (std::max)(a_magnitude, 1.0f);
			const float d = static_cast<float>((std::max)(a_duration, 1u));
			return std::pow(m * d, 1.1f);
		}

		bool IsHostileEffect(const RE::EffectSetting* a_effect)
		{
			return a_effect && (a_effect->IsHostile() || a_effect->IsDetrimental());
		}

		// Works out the price of every effect of a recipe, from the effect it was copied from.
		// Fails if a magic effect or a source spell is missing.
		struct Resolved
		{
			std::vector<RE::EffectSetting*> effects;
			std::vector<RE::SpellItem*>     sources;
			std::vector<float>              costs;  // before the curve
			std::uint32_t                   visibleCount{ 0 };
		};

		bool ResolveRecipe(const Recipe& a_recipe, Resolved& a_out, bool a_log)
		{
			auto* dataHandler = RE::TESDataHandler::GetSingleton();
			if (!dataHandler) {
				return false;
			}
			for (const auto& entry : a_recipe.effects) {
				auto* effect = dataHandler->LookupForm<RE::EffectSetting>(entry.effect.localID, entry.effect.plugin);
				if (!effect) {
					if (a_log) {
						logger::warn("Slot {}: effect 0x{:X} from '{}' is missing, so '{}' will be removed.",
							a_recipe.slot, entry.effect.localID, entry.effect.plugin, a_recipe.name);
					}
					return false;
				}
				auto* source = dataHandler->LookupForm<RE::SpellItem>(entry.sourceSpell.localID, entry.sourceSpell.plugin);
				if (!source || entry.sourceIndex >= source->effects.size() ||
					!source->effects[entry.sourceIndex] || source->effects[entry.sourceIndex]->baseEffect != effect) {
					if (a_log) {
						logger::warn("Slot {}: the source spell 0x{:X} from '{}' is missing or changed, so '{}' will be removed.",
							a_recipe.slot, entry.sourceSpell.localID, entry.sourceSpell.plugin, a_recipe.name);
					}
					return false;
				}

				// Price from what the game itself charges for the source spell, split among its
				// effects by their own cost. An unchanged copy then costs exactly what the original does.
				const RE::Effect* reference = source->effects[entry.sourceIndex];
				float             sumCosts = 0.0f;
				for (const auto* other : source->effects) {
					if (other) {
						sumCosts += (std::max)(other->cost, 0.0f);
					}
				}
				const float sourceTotal = source->CalculateMagickaCost(nullptr);
				const float share = sumCosts > 0.0f ? (std::max)(reference->cost, 0.0f) / sumCosts :
				                                      1.0f / static_cast<float>(source->effects.size());
				float       referenceCost = share * sourceTotal;
				if (referenceCost <= 0.0f) {
					referenceCost = (std::max)(effect->data.baseCost, 0.1f) * CostShape(reference->effectItem.magnitude, reference->effectItem.duration);
				}
				const float cost = referenceCost *
				                   CostShape(entry.magnitude, entry.duration) /
				                   CostShape(reference->effectItem.magnitude, reference->effectItem.duration);
				if (a_log) {
					logger::info("    price basis: '{}' costs {:.2f} in the game (effect {} of {} takes {:.2f}), this effect now {:.2f}.",
						source->GetName(), sourceTotal, entry.sourceIndex + 1, source->effects.size(), referenceCost, cost);
				}

				a_out.effects.push_back(effect);
				a_out.sources.push_back(source);
				a_out.costs.push_back(cost);
				if (!effect->data.flags.all(EffectFlag::kHideInUI)) {
					++a_out.visibleCount;
				}
			}
			a_out.visibleCount = (std::max)(a_out.visibleCount, 1u);
			return !a_out.effects.empty();
		}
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

	bool EffectIsVisible(const RE::Effect* a_effect)
	{
		return a_effect && a_effect->baseEffect && !a_effect->baseEffect->data.flags.all(EffectFlag::kHideInUI);
	}

	bool EffectUsesMagnitude(const RE::Effect* a_effect)
	{
		return EffectIsVisible(a_effect) && !a_effect->baseEffect->data.flags.all(EffectFlag::kNoMagnitude);
	}

	bool EffectUsesDuration(const RE::Effect* a_effect)
	{
		return EffectIsVisible(a_effect) && !a_effect->baseEffect->data.flags.all(EffectFlag::kNoDuration) &&
		       a_effect->effectItem.duration > 0;
	}

	bool PriceRecipe(const Recipe& a_recipe, Price& a_price)
	{
		Resolved resolved;
		if (!ResolveRecipe(a_recipe, resolved, false)) {
			return false;
		}
		float raw = 0.0f;
		for (const float cost : resolved.costs) {
			raw += cost;
		}
		const float multiplier = static_cast<float>(1u << (resolved.visibleCount - 1));
		a_price.raw = raw;
		a_price.visibleCount = resolved.visibleCount;
		a_price.curved = raw / static_cast<float>(resolved.visibleCount) * multiplier;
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

		// Step 1: resolve every effect and source spell. If any is missing the whole spell is dropped.
		Resolved resolved;
		if (!ResolveRecipe(a_recipe, resolved, true)) {
			return false;
		}

		// Step 2: everything checks out, so write the slot.
		ClearEffects(slot);
		auto& pool = g_pool[a_recipe.slot];
		const float multiplier = static_cast<float>(1u << (resolved.visibleCount - 1));
		const float scale = multiplier / static_cast<float>(resolved.visibleCount);
		float       raw = 0.0f;
		std::int32_t hostile = 0;
		for (std::size_t i = 0; i < count; ++i) {
			if (i >= pool.size()) {
				pool.push_back(new RE::Effect());
			}
			RE::Effect* dest = pool[i];
			dest->baseEffect = resolved.effects[i];
			dest->effectItem.magnitude = a_recipe.effects[i].magnitude;
			dest->effectItem.area = a_recipe.effects[i].area;
			dest->effectItem.duration = a_recipe.effects[i].duration;
			dest->cost = resolved.costs[i] * scale;  // the effect prices add up to the curved total
			raw += resolved.costs[i];
			slot->effects.push_back(dest);
			if (IsHostileEffect(resolved.effects[i])) {
				++hostile;
			}
		}
		slot->hostileCount = hostile;

		// The spell behaves like the one it was copied from.
		const RE::SpellItem* first = resolved.sources.front();
		slot->data.spellType = RE::MagicSystem::SpellType::kSpell;
		slot->data.castingType = castingType;
		slot->data.delivery = delivery;
		slot->data.chargeTime = first->data.chargeTime;
		slot->data.castDuration = first->data.castDuration;
		slot->data.range = first->data.range;
		slot->SetFullName(a_recipe.name.c_str());

		// Let the game finish its own setup (main effect and so on), then keep our numbers.
		slot->data.flags.reset(RE::SpellItem::SpellFlag::kCostOverride);
		slot->InitItemImpl();
		slot->hostileCount = hostile;
		for (std::size_t i = 0; i < count; ++i) {
			pool[i]->cost = resolved.costs[i] * scale;
		}
		// The magic menu school and the casting visuals come from the main effect. Use the same one the
		// source spell used for its costliest visible effect.
		{
			std::size_t best = 0;
			float       bestCost = -1.0f;
			for (std::size_t i = 0; i < count; ++i) {
				if (!resolved.effects[i]->data.flags.all(EffectFlag::kHideInUI) && resolved.costs[i] > bestCost) {
					bestCost = resolved.costs[i];
					best = i;
				}
			}
			slot->avEffectSetting = resolved.sources[best]->avEffectSetting ? resolved.sources[best]->avEffectSetting : resolved.effects[best];
			logger::info("    main effect: '{}', school skill {}.", slot->avEffectSetting->GetName(),
				static_cast<int>(slot->avEffectSetting->GetMagickSkill()));
		}

		const float curved = raw * scale;
		slot->data.costOverride = (std::max<std::int32_t>)(1, static_cast<std::int32_t>(std::lround(curved)));

		logger::info("Slot {} built: '{}', {} effect(s) ({} visible), casting type {}, delivery {}.",
			a_recipe.slot, a_recipe.name, count, resolved.visibleCount, a_recipe.castingType, a_recipe.delivery);
		for (std::size_t i = 0; i < count; ++i) {
			const auto& entry = a_recipe.effects[i];
			const auto& md = resolved.effects[i]->data;
			logger::info("    effect {}: '{}' from '{}' magnitude {:.1f}, area {}, duration {}; price {:.2f}.",
				i + 1, resolved.effects[i]->GetName(), resolved.sources[i]->GetName() ? resolved.sources[i]->GetName() : "",
				entry.magnitude, entry.area, entry.duration, resolved.costs[i]);
			logger::info("        effect's own settings: casting type {}, delivery {}, projectile {}, explosion {}, hostile {}.",
				static_cast<int>(md.castingType), static_cast<int>(md.delivery),
				md.projectileBase != nullptr, md.explosion != nullptr, md.flags.all(EffectFlag::kHostile));
		}
		logger::info("    effect prices add up to {:.2f}, curve x{:.0f} on the average gives {:.2f}, game reports {:.2f}, hostile effects {}.",
			raw, multiplier, curved, slot->CalculateMagickaCost(nullptr), slot->hostileCount);
		return true;
	}

	std::vector<RE::SpellItem*> KnownSpells()
	{
		using CastingType = RE::MagicSystem::CastingType;
		using Delivery = RE::MagicSystem::Delivery;

		std::vector<RE::SpellItem*> result;
		auto*                       player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return result;
		}

		SpellCollector collector;
		player->VisitSpells(collector);

		for (auto* spell : collector.spells) {
			if (!spell || spell->GetSpellType() != RE::MagicSystem::SpellType::kSpell) {
				continue;
			}
			const auto* file = spell->GetFile(0);
			if (file && IEquals(file->GetFilename(), kPluginName)) {
				continue;  // our own custom spells cannot be used as a base
			}
			const auto casting = spell->GetCastingType();
			if (casting != CastingType::kFireAndForget && casting != CastingType::kConcentration) {
				continue;
			}
			const auto delivery = spell->GetDelivery();
			if (delivery != Delivery::kSelf && delivery != Delivery::kTouch && delivery != Delivery::kAimed) {
				continue;
			}
			const char* name = spell->GetName();
			if (!name || !*name) {
				continue;
			}
			bool anyVisible = false;
			for (const auto* effect : spell->effects) {
				if (EffectIsVisible(effect)) {
					anyVisible = true;
					break;
				}
			}
			if (!anyVisible) {
				continue;
			}
			if (std::ranges::find(result, spell) == result.end()) {
				result.push_back(spell);
			}
		}

		const auto school = [](const RE::SpellItem* a_spell) {
			for (const auto* effect : a_spell->effects) {
				if (EffectIsVisible(effect)) {
					return static_cast<int>(effect->baseEffect->GetMagickSkill());
				}
			}
			return 0;
		};
		std::ranges::sort(result, [&](const RE::SpellItem* a_lhs, const RE::SpellItem* a_rhs) {
			const int lhsSchool = school(a_lhs);
			const int rhsSchool = school(a_rhs);
			if (lhsSchool != rhsSchool) {
				return lhsSchool < rhsSchool;
			}
			return std::string_view(a_lhs->GetName()) < std::string_view(a_rhs->GetName());
		});
		return result;
	}
}
