#pragma once

#include "PCH.h"
#include "SpecLoader.h"

namespace Spellwright {

struct SpellSlotInput {
    std::string effectId;
    float magnitude = 8.0f;
    int duration = 1;
    int areaFeet = 0;
};

struct SpellRecipe {
    std::string name;
    std::string delivery = "concentration";
    std::vector<SpellSlotInput> slots;
};

struct CostPreview {
    bool valid = false;
    std::string errorReason;
    std::string dominantSchool = "Destruction";
    std::string tierLabel = "Novice";
    int requiredSkill = 0;
    int playerSkill = 15;
    int baseMagickaCost = 0;
    int effectiveMagickaCost = 0;
    std::string vfxSummary;
};

struct SecondaryVisualLayer {
    std::string effectId;
    RE::FormID sourceSpellFormId = 0;
    std::string pluginName = "Skyrim.esm";
    RE::BGSArtObject* castingArt = nullptr;
    RE::TESEffectShader* effectShader = nullptr;
    RE::BGSProjectile* projectile = nullptr;
    RE::SpellItem* sourceSpell = nullptr;
    float magnitude = 8.0f;
    int duration = 1;
};

struct CraftedSpellRecord {
    std::uint32_t uid = 0;
    SpellRecipe recipe;
    RE::SpellItem* runtimeSpell = nullptr;
    int baseCost = 0;
    std::vector<SecondaryVisualLayer> secondaryLayers;
};

class SpellBuilder {
public:
    static SpellBuilder& GetSingleton();

    CostPreview PreviewRecipe(const SpellRecipe& recipe) const;
    RE::SpellItem* CraftSpell(const SpellRecipe& recipe, bool equipRightHand, std::string* outError = nullptr);
    bool DeleteCraftedSpell(std::uint32_t uid);
    bool DeleteCraftedSpellByForm(RE::SpellItem* spell);

    const CraftedSpellRecord* FindBySpell(RE::FormID spellFormId) const;
    std::vector<CraftedSpellRecord> GetAllCrafted() const;
    void ClearAll();

    // Used by Serialization on savegame load to recreate runtime spells
    RE::SpellItem* RebuildFromSave(std::uint32_t uid, const SpellRecipe& recipe);

private:
    SpellBuilder() = default;
    static RE::EffectSetting* ResolveEffectSetting(const EffectSpec& spec, RE::SpellItem** outSourceSpell = nullptr);
    static RE::ActorValue SchoolToActorValue(const std::string& school);
    static std::string CapitalizeSchool(const std::string& school);
    static RE::MagicSystem::CastingType ParseCastingType(const std::string& delivery, const EffectSpec& primary);
    static RE::MagicSystem::Delivery ParseDelivery(const std::string& delivery);

    mutable std::mutex mutex_;
    std::uint32_t nextUid_ = 1;
    std::vector<CraftedSpellRecord> crafted_;
};

}  // namespace Spellwright
