#pragma once

#include "PCH.h"

namespace Spellwright::Serialization {

constexpr std::uint32_t kUniqueId = 'SPWR';
constexpr std::uint32_t kRecordCraftedSpells = 'CSPL';
constexpr std::uint32_t kRecordVersion = 1;

void Register();
void OnSave(SKSE::SerializationInterface* a_intfc);
void OnLoad(SKSE::SerializationInterface* a_intfc);
void OnRevert(SKSE::SerializationInterface* a_intfc);

}  // namespace Spellwright::Serialization
