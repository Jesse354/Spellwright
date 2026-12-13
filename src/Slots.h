#pragma once

#include "Recipe.h"

namespace Spellwright
{
	// The slot spell with this index, or null if the plugin is not loaded.
	RE::SpellItem* GetSlot(std::uint32_t a_index);

	// How many of the 128 slots can be found right now.
	std::uint32_t CountSlots();

	// Empties a slot: no effects, default name, zero cost.
	void BlankSlot(std::uint32_t a_index);

	// The price of a recipe before perks: the game's own price for each effect, scaled for the chosen
	// magnitude and duration, averaged and shaped by the 1x / 2x / 4x curve. Fails if a source is missing.
	struct Price
	{
		float         raw{ 0.0f };      // sum of the effect prices
		float         curved{ 0.0f };   // the final price before perks
		std::uint32_t visibleCount{ 0 };
	};
	bool PriceRecipe(const Recipe& a_recipe, Price& a_price);

	// Rebuilds a slot from a recipe. Checks everything first and changes nothing on failure.
	bool BuildSlot(const Recipe& a_recipe);

	// Describes a live form (a spell, a magic effect) by plugin file and local FormID.
	bool MakeRef(const RE::TESForm* a_form, FormRef& a_out);

	// Spells the player knows that can be used as a base: real spells (not powers or abilities),
	// fire and forget or concentration, self, touch or aimed, with at least one visible effect.
	// Sorted by school, then name. Our own custom spells are left out.
	std::vector<RE::SpellItem*> KnownSpells();

	// True if the effect has a visible magnitude, or a lasting duration, in this spell effect.
	bool EffectUsesMagnitude(const RE::Effect* a_effect);
	bool EffectUsesDuration(const RE::Effect* a_effect);
	bool EffectIsVisible(const RE::Effect* a_effect);
}
