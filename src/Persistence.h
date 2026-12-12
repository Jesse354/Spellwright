#pragma once

#include "Recipe.h"
#include "Slots.h"

namespace Spellwright
{
	// The recipes of every custom spell that currently exists.
	std::vector<Recipe>& Recipes();

	// Effects the player has unlocked by learning spells. Permanent for the life of the save.
	std::vector<FormRef>& Unlocked();

	// Adds newly found effects to the unlocked set. Returns how many were new.
	std::size_t RecordUnlocks(const std::vector<KnownEffect>& a_known);

	// Call once at plugin load. Hooks the SKSE save, load and revert events.
	void RegisterSerialization();

	// Call from kDataLoaded. Until then the save and load events do nothing.
	void SetDataReady();
}
