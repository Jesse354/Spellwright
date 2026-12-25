#pragma once

#include "PCH.h"

namespace Spellwright {

struct EffectSpec {
    std::string id;
    std::string displayName;
    std::string school;          // "destruction", "restoration", "alteration", "conjuration", "illusion"
    std::string castType;        // "concentration" or "fire_and_forget"
    std::string delivery;        // "concentration", "aimed_projectile", "self", "touch", "target_location_aoe"
    std::string archetype;       // deduplication key (e.g. "fire_damage", "shock_damage")
    std::string pluginName = "Skyrim.esm";
    RE::FormID sourceSpellFormId = 0;   // Vanilla SPEL FormID to pull baseEffect, castingArt, projectileBase
    RE::FormID effectSettingFormId = 0; // Optional explicit MGEF FormID override
    float baseCost = 1.75f;
    float defaultMagnitude = 8.0f;
    int defaultDuration = 1;
    int defaultAreaFeet = 0;
    bool isCc = false;
    bool isFortifyAttribute = false;
    std::string visualLabel;     // e.g. "Flames Hand", "Sparks Arc"
};

struct SchoolTier {
    std::string tier;
    std::string label;
    int minSkill = 0;
    int maxSkill = 19;
    int maxEffects = 2;
    float maxMagnitudeMult = 1.25f;
    int maxDurationSec = 15;
    int maxAreaFeet = 0;
    int maxBaseMagickaCost = 80;
    int maxCcDurationSec = 0;
    std::string soulGemTier = "petty";
};

struct BalanceConfig {
    float magnitudeExponent = 1.1f;
    float durationExponent = 0.85f;
    float areaDivisorFeet = 15.0f;
    float areaPerStepBonus = 0.45f;
    std::unordered_map<std::string, float> deliveryMultipliers{
        {"self", 0.85f},
        {"touch", 0.95f},
        {"aimed_projectile", 1.0f},
        {"concentration", 1.0f},
        {"target_location_aoe", 1.2f}
    };
    int minFireAndForgetCost = 5;
    int minConcentrationCostPerSec = 3;
    float maxEnchantmentReduction = 0.80f;

    // Anti-exploit rules (Michael's balance_formulas.json v0.1.0)
    int maxCopiesPerEffectArchetype = 1;
    bool enforceMinCostFloor = true;
    std::vector<std::string> blockedEffects{"fortify_alchemy", "fortify_enchanting", "fortify_smithing", "fortify_speech"};
    int fortifyAttributeMinDurationSec = 15;
    float ccCombinedWithDamageCostMult = 2.2f;
    bool allowMixingCastTypes = false;
    int maxCustomSpells = 32;
    bool mcmQuickTestBypassDefault = false;

    std::vector<SchoolTier> tiers;
};

struct RuntimeSettings {
    bool enableDualVfx = true;
    bool requireAltar = false;
    bool strictBalance = true;
};

class SpecLoader {
public:
    static SpecLoader& GetSingleton();

    bool LoadAll();
    const BalanceConfig& GetBalance() const { return balance_; }
    const EffectSpec* FindEffect(const std::string& id) const;
    std::vector<std::string> GetEffectIds() const;
    RuntimeSettings& Settings() { return settings_; }
    const RuntimeSettings& Settings() const { return settings_; }

    const SchoolTier& GetTierForSkill(int skillLevel) const;

private:
    SpecLoader() = default;
    void InitBuiltInDefaults();
    bool LoadBalanceJson(const std::filesystem::path& path);
    bool LoadEffectsJson(const std::filesystem::path& path);
    static RE::FormID ParseHexFormId(const nlohmann::json& val);

    BalanceConfig balance_;
    std::unordered_map<std::string, EffectSpec> effects_;
    std::vector<std::string> effectOrder_;
    RuntimeSettings settings_;
};

}  // namespace Spellwright
