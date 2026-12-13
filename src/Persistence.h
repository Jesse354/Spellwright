#pragma once

#include "Recipe.h"
#include "Slots.h"

namespace Spellwright
{
	// The recipes of every custom spell that currently exists.
	std::vector<Recipe>& Recipes();

	// Call once at plugin load. Hooks the SKSE save, load and revert events.
	void RegisterSerialization();

	// Call from kDataLoaded. Until then the save and load events do nothing.
	void SetDataReady();
}
