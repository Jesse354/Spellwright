#include "Serialization.h"
#include "SpellBuilder.h"

namespace Spellwright::Serialization {

namespace {
bool WriteString(SKSE::SerializationInterface* a_intfc, const std::string& str) {
    const auto len = static_cast<std::uint32_t>(str.size());
    if (!a_intfc->WriteRecordData(len)) return false;
    return len == 0 || a_intfc->WriteRecordData(str.data(), len);
}

bool ReadString(SKSE::SerializationInterface* a_intfc, std::string& out) {
    std::uint32_t len = 0;
    if (!a_intfc->ReadRecordData(len)) return false;
    out.resize(len);
    return len == 0 || a_intfc->ReadRecordData(out.data(), len);
}
}  // namespace

void Register() {
    if (auto* ser = SKSE::GetSerializationInterface()) {
        ser->SetUniqueID(kUniqueId);
        ser->SetSaveCallback(OnSave);
        ser->SetLoadCallback(OnLoad);
        ser->SetRevertCallback(OnRevert);
        logger::info("Spellwright SKSE co-save serialization registered.");
    }
}

void OnRevert(SKSE::SerializationInterface*) {
    SpellBuilder::GetSingleton().ClearAll();
}

void OnSave(SKSE::SerializationInterface* a_intfc) {
    if (!a_intfc->OpenRecord(kRecordCraftedSpells, kRecordVersion)) {
        logger::error("Failed to open Spellwright co-save record.");
        return;
    }

    const auto crafted = SpellBuilder::GetSingleton().GetAllCrafted();
    const auto count = static_cast<std::uint32_t>(crafted.size());
    a_intfc->WriteRecordData(count);

    for (const auto& rec : crafted) {
        a_intfc->WriteRecordData(rec.uid);
        WriteString(a_intfc, rec.recipe.name);
        WriteString(a_intfc, rec.recipe.delivery);

        const auto slotCount = static_cast<std::uint32_t>(rec.recipe.slots.size());
        a_intfc->WriteRecordData(slotCount);
        for (const auto& slot : rec.recipe.slots) {
            WriteString(a_intfc, slot.effectId);
            a_intfc->WriteRecordData(slot.magnitude);
            a_intfc->WriteRecordData(slot.duration);
            a_intfc->WriteRecordData(slot.areaFeet);
        }
    }

    logger::info("Saved {} Spellwright custom spell(s) to SKSE co-save.", count);
}

void OnLoad(SKSE::SerializationInterface* a_intfc) {
    auto& builder = SpellBuilder::GetSingleton();
    builder.ClearAll();

    std::uint32_t type = 0;
    std::uint32_t version = 0;
    std::uint32_t length = 0;

    while (a_intfc->GetNextRecordInfo(type, version, length)) {
        if (type != kRecordCraftedSpells || version != kRecordVersion) {
            continue;
        }

        std::uint32_t count = 0;
        if (!a_intfc->ReadRecordData(count)) break;

        auto* player = RE::PlayerCharacter::GetSingleton();
        for (std::uint32_t i = 0; i < count; ++i) {
            std::uint32_t uid = 0;
            SpellRecipe recipe;
            if (!a_intfc->ReadRecordData(uid)) break;
            if (!ReadString(a_intfc, recipe.name)) break;
            if (!ReadString(a_intfc, recipe.delivery)) break;

            std::uint32_t slotCount = 0;
            if (!a_intfc->ReadRecordData(slotCount)) break;
            recipe.slots.reserve(slotCount);

            for (std::uint32_t s = 0; s < slotCount; ++s) {
                SpellSlotInput slot;
                if (!ReadString(a_intfc, slot.effectId)) break;
                if (!a_intfc->ReadRecordData(slot.magnitude)) break;
                if (!a_intfc->ReadRecordData(slot.duration)) break;
                if (!a_intfc->ReadRecordData(slot.areaFeet)) break;
                recipe.slots.push_back(std::move(slot));
            }

            if (auto* spell = builder.RebuildFromSave(uid, recipe); spell && player) {
                player->AddSpell(spell);
            }
        }
        logger::info("Restored {} Spellwright custom spell(s) from SKSE co-save.", count);
    }
}

}  // namespace Spellwright::Serialization
