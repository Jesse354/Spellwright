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

	// Rebuilds a slot from a recipe. Checks everything first and changes nothing on failure.
	// The cost is the game's own price for the effects, shaped by the 1x / 2x / 4x curve.
	bool BuildSlot(const Recipe& a_recipe);

	// Describes a live form (a spell, a magic effect) by plugin file and local FormID.
	bool MakeRef(const RE::TESForm* a_form, FormRef& a_out);

	// An effect found in the spells the player knows, with the strongest values seen.
	struct KnownEffect
	{
		RE::EffectSetting* effect{ nullptr };
		float              magnitude{ 0.0f };
		std::uint32_t      duration{ 0 };
		std::uint32_t      area{ 0 };
		std::string        strongestSpell;
	};

	// Looks through every spell the player knows (except our own) and lists the effects in them.
	std::vector<KnownEffect> ScanKnownEffects();
}
