#include "SpecLoader.h"

namespace Spellwright {

SpecLoader& SpecLoader::GetSingleton() {
    static SpecLoader instance;
    return instance;
}

RE::FormID SpecLoader::ParseHexFormId(const nlohmann::json& val) {
    if (val.is_number_unsigned()) {
        return static_cast<RE::FormID>(val.get<std::uint32_t>());
    }
    if (val.is_string()) {
        auto s = val.get<std::string>();
        try {
            return static_cast<RE::FormID>(std::stoul(s, nullptr, 16));
        } catch (...) {
            return 0;
        }
    }
    return 0;
}

void SpecLoader::InitBuiltInDefaults() {
    balance_ = BalanceConfig{};
    // Jesse's Spellwright per-aspect skill bands: 0-19, 20-39, 40-59, 60-79, 80-100
    balance_.tiers = {
        {"novice", "Novice", 0, 19, 2, 1.25f, 15, 0, 80, 0, "petty"},
        {"apprentice", "Apprentice", 20, 39, 2, 1.75f, 30, 10, 160, 2, "lesser"},
        {"adept", "Adept", 40, 59, 3, 2.5f, 60, 20, 300, 4, "common"},
        {"expert", "Expert", 60, 79, 3, 3.5f, 120, 30, 520, 6, "greater"},
        {"master", "Master", 80, 100, 4, 5.0f, 300, 45, 900, 10, "grand"}
    };

    effects_.clear();
    effectOrder_.clear();

    // Verified vanilla Skyrim.esm SPEL FormIDs (UESP)
    const std::vector<EffectSpec> defaults = {
        {"flames", "Flames", "destruction", "concentration", "concentration", "fire_damage", "Skyrim.esm", 0x00012FCD, 0, 1.75f, 8.0f, 1, 0, false, false, "Flames Hand"},
        {"sparks", "Sparks", "destruction", "concentration", "concentration", "shock_damage", "Skyrim.esm", 0x0002DD2A, 0, 2.00f, 8.0f, 1, 0, false, false, "Sparks Arc"},
        {"frostbite", "Frostbite", "destruction", "concentration", "concentration", "frost_damage", "Skyrim.esm", 0x0002B96B, 0, 1.85f, 8.0f, 1, 0, false, false, "Frostbite Mist"},
        {"firebolt", "Firebolt", "destruction", "fire_and_forget", "aimed_projectile", "fire_damage", "Skyrim.esm", 0x00012FD0, 0, 1.40f, 25.0f, 1, 0, false, false, "Firebolt Lance"},
        {"healing", "Healing", "restoration", "concentration", "self", "restore_health", "Skyrim.esm", 0x00012FCC, 0, 1.20f, 10.0f, 1, 0, false, false, "Restoration Glow"},
        {"fast_healing", "Fast Healing", "restoration", "fire_and_forget", "self", "restore_health", "Skyrim.esm", 0x0002F3B8, 0, 1.50f, 50.0f, 1, 0, false, false, "Sunburst Mend"},
        {"oakflesh", "Oakflesh", "alteration", "fire_and_forget", "self", "armor_flesh", "Skyrim.esm", 0x0005AD5C, 0, 1.35f, 40.0f, 60, 0, false, false, "Oakflesh Ward"},
        {"stoneflesh", "Stoneflesh", "alteration", "fire_and_forget", "self", "armor_flesh", "Skyrim.esm", 0x0005AD5D, 0, 1.60f, 60.0f, 60, 0, false, false, "Stoneflesh Ward"},
        {"candlelight", "Candlelight", "alteration", "fire_and_forget", "self", "light", "Skyrim.esm", 0x00043324, 0, 0.80f, 5.0f, 60, 0, false, false, "Candlelight Orb"}
    };

    for (const auto& spec : defaults) {
        effects_[spec.id] = spec;
        effectOrder_.push_back(spec.id);
    }
}

bool SpecLoader::LoadAll() {
    InitBuiltInDefaults();

    const std::filesystem::path baseDir = "Data/SKSE/Plugins/Spellwright/specs";
    bool okBalance = LoadBalanceJson(baseDir / "balance_formulas.json");
    bool okEffects = LoadEffectsJson(baseDir / "spell_effects.json");

    logger::info("Spellwright specs loaded (balance_json={}, effects_json={}, total_effects={})",
                 okBalance, okEffects, effects_.size());
    return okBalance || okEffects;
}

bool SpecLoader::LoadBalanceJson(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        logger::warn("Balance spec not found at {}, using built-in defaults.", path.string());
        return false;
    }

    try {
        std::ifstream f(path);
        nlohmann::json j = nlohmann::json::parse(f);

        if (j.contains("magickaCostFormula")) {
            const auto& mcf = j["magickaCostFormula"];
            if (mcf.contains("exponents")) {
                balance_.magnitudeExponent = mcf["exponents"].value("magnitudeExponent", balance_.magnitudeExponent);
                balance_.durationExponent = mcf["exponents"].value("durationExponent", balance_.durationExponent);
            }
            if (mcf.contains("areaMultiplier")) {
                balance_.areaDivisorFeet = mcf["areaMultiplier"].value("radiusDivisorFeet", balance_.areaDivisorFeet);
                balance_.areaPerStepBonus = mcf["areaMultiplier"].value("perStepBonus", balance_.areaPerStepBonus);
            }
            if (mcf.contains("deliveryMultipliers") && mcf["deliveryMultipliers"].is_object()) {
                for (auto& [k, v] : mcf["deliveryMultipliers"].items()) {
                    if (v.is_number()) {
                        balance_.deliveryMultipliers[k] = v.get<float>();
                    }
                }
            }
            if (mcf.contains("effectiveCost")) {
                const auto& ec = mcf["effectiveCost"];
                balance_.minFireAndForgetCost = ec.value("minFireAndForgetCost", balance_.minFireAndForgetCost);
                balance_.minConcentrationCostPerSec = ec.value("minConcentrationCostPerSec", balance_.minConcentrationCostPerSec);
                balance_.maxEnchantmentReduction = ec.value("maxEnchantmentReduction", balance_.maxEnchantmentReduction);
            }
        }

        if (j.contains("schoolTiers") && j["schoolTiers"].is_array() && !j["schoolTiers"].empty()) {
            balance_.tiers.clear();
            for (const auto& t : j["schoolTiers"]) {
                SchoolTier tier;
                tier.tier = t.value("tier", "novice");
                tier.label = t.value("label", "Novice");
                tier.minSkill = t.value("minSkill", 0);
                tier.maxSkill = t.value("maxSkill", std::min(100, tier.minSkill + 19));
                tier.maxEffects = t.value("maxEffects", 2);
                tier.maxMagnitudeMult = t.value("maxMagnitudeMult", 1.25f);
                tier.maxDurationSec = t.value("maxDurationSec", 15);
                tier.maxAreaFeet = t.value("maxAreaFeet", 0);
                tier.maxBaseMagickaCost = t.value("maxBaseMagickaCost", 80);
                tier.maxCcDurationSec = t.value("maxCcDurationSec", 0);
                tier.soulGemTier = t.value("soulGemTier", "petty");
                balance_.tiers.push_back(std::move(tier));
            }
        }

        if (j.contains("antiExploitRules")) {
            const auto& ae = j["antiExploitRules"];
            balance_.maxCopiesPerEffectArchetype = ae.value("maxCopiesPerEffectArchetype", balance_.maxCopiesPerEffectArchetype);
            balance_.enforceMinCostFloor = ae.value("enforceMinCostFloor", balance_.enforceMinCostFloor);
            if (ae.contains("disallowCraftingLoopFortify")) {
                const auto& cf = ae["disallowCraftingLoopFortify"];
                balance_.fortifyAttributeMinDurationSec = cf.value("fortifyAttributeMinDurationSec", balance_.fortifyAttributeMinDurationSec);
                if (cf.contains("blockedEffects") && cf["blockedEffects"].is_array()) {
                    balance_.blockedEffects.clear();
                    for (const auto& item : cf["blockedEffects"]) {
                        if (item.is_string()) balance_.blockedEffects.push_back(item.get<std::string>());
                    }
                }
            }
            if (ae.contains("crowdControlGuard")) {
                balance_.ccCombinedWithDamageCostMult = ae["crowdControlGuard"].value("combinedWithDamageCostMult", balance_.ccCombinedWithDamageCostMult);
            }
            if (ae.contains("mixedCastTypeRule")) {
                balance_.allowMixingCastTypes = ae["mixedCastTypeRule"].value("allowMixingConcentrationAndFireAndForget", false);
            }
            if (ae.contains("saveSafety")) {
                balance_.maxCustomSpells = ae["saveSafety"].value("maxCustomSpells", balance_.maxCustomSpells);
                balance_.mcmQuickTestBypassDefault = ae["saveSafety"].value("mcmQuickTestBypassDefault", false);
            }
        }

        return true;
    } catch (const std::exception& e) {
        logger::error("Failed parsing {}: {}", path.string(), e.what());
        return false;
    }
}

bool SpecLoader::LoadEffectsJson(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        logger::warn("Effects spec not found at {}, using built-in vanilla Skyrim.esm catalog.", path.string());
        return false;
    }

    try {
        std::ifstream f(path);
        nlohmann::json j = nlohmann::json::parse(f);

        const nlohmann::json* arr = nullptr;
        if (j.contains("effects") && j["effects"].is_array()) {
            arr = &j["effects"];
        } else if (j.contains("components") && j["components"].is_array()) {
            arr = &j["components"];
        }
        if (!arr) return false;

        for (const auto& item : *arr) {
            if (!item.is_object() || !item.contains("id")) continue;
            std::string id = item["id"].get<std::string>();
            EffectSpec spec = effects_.contains(id) ? effects_[id] : EffectSpec{};
            spec.id = id;
            spec.displayName = item.value("name", item.value("displayName", spec.displayName.empty() ? id : spec.displayName));
            spec.school = item.value("school", spec.school.empty() ? "destruction" : spec.school);
            std::transform(spec.school.begin(), spec.school.end(), spec.school.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            spec.castType = item.value("castType", item.value("castingType", spec.castType.empty() ? "concentration" : spec.castType));
            spec.delivery = item.value("delivery", item.value("deliveryType", spec.delivery.empty() ? "concentration" : spec.delivery));
            spec.archetype = item.value("archetype", spec.archetype.empty() ? id : spec.archetype);
            spec.pluginName = item.value("plugin", spec.pluginName);
            if (item.contains("sourceSpellFormId")) {
                auto fid = ParseHexFormId(item["sourceSpellFormId"]);
                if (fid != 0) spec.sourceSpellFormId = fid;
            }
            if (item.contains("effectSettingFormId")) {
                auto fid = ParseHexFormId(item["effectSettingFormId"]);
                if (fid != 0) spec.effectSettingFormId = fid;
            } else if (item.contains("mgefFormId")) {
                auto fid = ParseHexFormId(item["mgefFormId"]);
                if (fid != 0) spec.effectSettingFormId = fid;
            }
            spec.baseCost = item.value("baseCost", spec.baseCost);
            if (item.contains("defaults") && item["defaults"].is_object()) {
                spec.defaultMagnitude = item["defaults"].value("magnitude", spec.defaultMagnitude);
                spec.defaultDuration = item["defaults"].value("duration", spec.defaultDuration);
                spec.defaultAreaFeet = item["defaults"].value("area", spec.defaultAreaFeet);
            } else {
                spec.defaultMagnitude = item.value("defaultMagnitude", spec.defaultMagnitude);
                spec.defaultDuration = item.value("defaultDuration", spec.defaultDuration);
                spec.defaultAreaFeet = item.value("defaultAreaFeet", spec.defaultAreaFeet);
            }
            spec.isCc = item.value("isCc", spec.isCc);
            spec.isFortifyAttribute = item.value("isFortifyAttribute", spec.isFortifyAttribute);
            spec.visualLabel = item.value("visualLabel", spec.visualLabel.empty() ? spec.displayName : spec.visualLabel);

            if (!effects_.contains(id)) {
                effectOrder_.push_back(id);
            }
            effects_[id] = std::move(spec);
        }
        return true;
    } catch (const std::exception& e) {
        logger::error("Failed parsing {}: {}", path.string(), e.what());
        return false;
    }
}

const EffectSpec* SpecLoader::FindEffect(const std::string& id) const {
    auto it = effects_.find(id);
    return it != effects_.end() ? &it->second : nullptr;
}

std::vector<std::string> SpecLoader::GetEffectIds() const {
    return effectOrder_;
}

const SchoolTier& SpecLoader::GetTierForSkill(int skillLevel) const {
    const SchoolTier* best = &balance_.tiers.front();
    for (const auto& t : balance_.tiers) {
        if (skillLevel >= t.minSkill) {
            best = &t;
        }
    }
    return *best;
}

}  // namespace Spellwright
