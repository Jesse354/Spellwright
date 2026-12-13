#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Spellwright
{
	// The plugin that holds the slot pool, and where the slots live inside it.
	inline constexpr std::string_view kPluginName = "Spellwright.esp";
	inline constexpr std::uint32_t    kSlotCount = 128;
	inline constexpr std::uint32_t    kFirstSlotLocalID = 0x800;
	inline constexpr std::size_t      kMaxEffects = 12;  // all effects of up to three spells
	inline constexpr std::size_t      kMaxSpells = 3;

	inline bool IEquals(std::string_view a_lhs, std::string_view a_rhs)
	{
		return std::ranges::equal(a_lhs, a_rhs, [](unsigned char a, unsigned char b) {
			return std::tolower(a) == std::tolower(b);
		});
	}

	// A form named by its plugin file plus the FormID local to that file.
	// This stays valid when the load order changes, and shows plainly when a mod is gone.
	struct FormRef
	{
		std::string   plugin;
		std::uint32_t localID{ 0 };
	};

	// One effect of a custom spell, with the values the player chose.
	struct EffectEntry
	{
		FormRef       effect;       // a magic effect (MGEF)
		FormRef       sourceSpell;  // the known spell this effect was copied from
		std::uint32_t sourceIndex{ 0 };  // which of that spell's effects it is
		float         magnitude{ 0.0f };
		std::uint32_t area{ 0 };      // feet, 0 = target only
		std::uint32_t duration{ 0 };  // seconds, 0 = instant
	};

	// Everything needed to rebuild one custom spell into its slot.
	struct Recipe
	{
		std::uint32_t            slot{ 0 };
		std::string              name;
		std::int32_t             castingType{ 1 };  // RE::MagicSystem::CastingType: 1 fire and forget, 2 concentration
		std::int32_t             delivery{ 0 };     // RE::MagicSystem::Delivery: 0 self, 1 touch, 2 aimed
		std::vector<EffectEntry> effects;
	};
}
