#include "PapyrusBridge.h"
#include "SpecLoader.h"
#include "SpellBuilder.h"

namespace Spellwright::PapyrusBridge {

namespace {

SpellRecipe MakeTwoSlotRecipe(
    const RE::BSFixedString& name,
    const RE::BSFixedString& delivery,
    const RE::BSFixedString& primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    const RE::BSFixedString& secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    SpellRecipe recipe;
    recipe.name = name.c_str() ? name.c_str() : "Custom Spell";
    recipe.delivery = delivery.c_str() ? delivery.c_str() : "concentration";

    if (primaryId.c_str() && std::string(primaryId.c_str()) != "" && std::string(primaryId.c_str()) != "none") {
        recipe.slots.push_back({primaryId.c_str(), primaryMag, primaryDur, 0});
    }
    if (secondaryId.c_str() && std::string(secondaryId.c_str()) != "" && std::string(secondaryId.c_str()) != "none") {
        recipe.slots.push_back({secondaryId.c_str(), secondaryMag, secondaryDur, 0});
    }
    return recipe;
}

RE::BSFixedString PreviewTier(
    RE::StaticFunctionTag*,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    auto p = SpellBuilder::GetSingleton().PreviewRecipe(
        MakeTwoSlotRecipe("", delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur));
    return RE::BSFixedString((p.dominantSchool + " (" + p.tierLabel + ")").c_str());
}

RE::BSFixedString PreviewCost(
    RE::StaticFunctionTag*,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    auto p = SpellBuilder::GetSingleton().PreviewRecipe(
        MakeTwoSlotRecipe("", delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur));
    std::string suffix = (std::string(delivery.c_str()) == "concentration") ? " / sec" : "";
    return RE::BSFixedString((std::to_string(p.effectiveMagickaCost) + " Magicka" + suffix +
                              " (Base " + std::to_string(p.baseMagickaCost) + ")")
                                 .c_str());
}

RE::BSFixedString PreviewSkillCheck(
    RE::StaticFunctionTag*,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    auto p = SpellBuilder::GetSingleton().PreviewRecipe(
        MakeTwoSlotRecipe("", delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur));
    std::string status = (p.playerSkill >= p.requiredSkill) ? "OK" : "LOCKED";
    return RE::BSFixedString((p.dominantSchool + " " + std::to_string(p.playerSkill) + " / " +
                              std::to_string(p.requiredSkill) + " [" + status + "]")
                                 .c_str());
}

RE::BSFixedString PreviewVfx(
    RE::StaticFunctionTag*,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    auto p = SpellBuilder::GetSingleton().PreviewRecipe(
        MakeTwoSlotRecipe("", delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur));
    return RE::BSFixedString(p.vfxSummary.c_str());
}

RE::BSFixedString PreviewAntiExploit(
    RE::StaticFunctionTag*,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    auto p = SpellBuilder::GetSingleton().PreviewRecipe(
        MakeTwoSlotRecipe("", delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur));
    return RE::BSFixedString(p.valid ? "Ready to Forge" : p.errorReason.c_str());
}

RE::SpellItem* CraftSpell(
    RE::StaticFunctionTag*,
    RE::BSFixedString name,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    return SpellBuilder::GetSingleton().CraftSpell(
        MakeTwoSlotRecipe(name, delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur),
        false);
}

RE::SpellItem* CraftAndEquip(
    RE::StaticFunctionTag*,
    RE::BSFixedString name,
    RE::BSFixedString delivery,
    RE::BSFixedString primaryId,
    float primaryMag,
    std::int32_t primaryDur,
    RE::BSFixedString secondaryId,
    float secondaryMag,
    std::int32_t secondaryDur) {
    return SpellBuilder::GetSingleton().CraftSpell(
        MakeTwoSlotRecipe(name, delivery, primaryId, primaryMag, primaryDur, secondaryId, secondaryMag, secondaryDur),
        true);
}

std::vector<RE::BSFixedString> GetEffectIds(RE::StaticFunctionTag*) {
    std::vector<RE::BSFixedString> out;
    for (const auto& id : SpecLoader::GetSingleton().GetEffectIds()) {
        out.emplace_back(id.c_str());
    }
    return out;
}

std::vector<RE::BSFixedString> GetCraftedSpells(RE::StaticFunctionTag*) {
    std::vector<RE::BSFixedString> out;
    for (const auto& rec : SpellBuilder::GetSingleton().GetAllCrafted()) {
        out.emplace_back(rec.recipe.name.c_str());
    }
    return out;
}

bool DeleteCraftedSpellByIndex(RE::StaticFunctionTag*, std::int32_t index) {
    const auto all = SpellBuilder::GetSingleton().GetAllCrafted();
    if (index < 0 || static_cast<std::size_t>(index) >= all.size()) return false;
    return SpellBuilder::GetSingleton().DeleteCraftedSpell(all[static_cast<std::size_t>(index)].uid);
}

void SetRuntimeOptions(RE::StaticFunctionTag*, bool dualVfx, bool requireAltar, bool strictBalance) {
    auto& s = SpecLoader::GetSingleton().Settings();
    s.enableDualVfx = dualVfx;
    s.requireAltar = requireAltar;
    s.strictBalance = strictBalance;
}

bool ReloadSpecs(RE::StaticFunctionTag*) {
    return SpecLoader::GetSingleton().LoadAll();
}

}  // namespace

bool RegisterFunctions(RE::BSScript::IVirtualMachine* a_vm) {
    if (!a_vm) return false;
    constexpr auto kScript = "SpellwrightNative";

    a_vm->RegisterFunction("PreviewTier", kScript, PreviewTier);
    a_vm->RegisterFunction("PreviewCost", kScript, PreviewCost);
    a_vm->RegisterFunction("PreviewSkillCheck", kScript, PreviewSkillCheck);
    a_vm->RegisterFunction("PreviewVfx", kScript, PreviewVfx);
    a_vm->RegisterFunction("PreviewAntiExploit", kScript, PreviewAntiExploit);
    a_vm->RegisterFunction("CraftSpell", kScript, CraftSpell);
    a_vm->RegisterFunction("CraftAndEquip", kScript, CraftAndEquip);
    a_vm->RegisterFunction("GetEffectIds", kScript, GetEffectIds);
    a_vm->RegisterFunction("GetCraftedSpells", kScript, GetCraftedSpells);
    a_vm->RegisterFunction("DeleteCraftedSpellByIndex", kScript, DeleteCraftedSpellByIndex);
    a_vm->RegisterFunction("SetRuntimeOptions", kScript, SetRuntimeOptions);
    a_vm->RegisterFunction("ReloadSpecs", kScript, ReloadSpecs);

    logger::info("Registered SpellwrightNative Papyrus functions.");
    return true;
}

}  // namespace Spellwright::PapyrusBridge
