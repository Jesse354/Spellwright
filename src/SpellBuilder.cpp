#include "SpellBuilder.h"

namespace Spellwright {

SpellBuilder& SpellBuilder::GetSingleton() {
    static SpellBuilder instance;
    return instance;
}

RE::ActorValue SpellBuilder::SchoolToActorValue(const std::string& school) {
    if (school == "restoration") return RE::ActorValue::kRestoration;
    if (school == "alteration") return RE::ActorValue::kAlteration;
    if (school == "conjuration") return RE::ActorValue::kConjuration;
    if (school == "illusion") return RE::ActorValue::kIllusion;
    return RE::ActorValue::kDestruction;
}

std::string SpellBuilder::CapitalizeSchool(const std::string& school) {
    if (school.empty()) return "Destruction";
    std::string out = school;
    out[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[0])));
    return out;
}

RE::MagicSystem::CastingType SpellBuilder::ParseCastingType(const std::string& delivery, const EffectSpec& primary) {
    if (delivery == "concentration" || primary.castType == "concentration") {
        return RE::MagicSystem::CastingType::kConcentration;
    }
    return RE::MagicSystem::CastingType::kFireAndForget;
}

RE::MagicSystem::Delivery SpellBuilder::ParseDelivery(const std::string& delivery) {
    if (delivery == "self") return RE::MagicSystem::Delivery::kSelf;
    if (delivery == "touch") return RE::MagicSystem::Delivery::kTouch;
    if (delivery == "target_location_aoe") return RE::MagicSystem::Delivery::kTargetLocation;
    return RE::MagicSystem::Delivery::kAimed;
}

RE::EffectSetting* SpellBuilder::ResolveEffectSetting(const EffectSpec& spec, RE::SpellItem** outSourceSpell) {
    auto* dataHandler = RE::TESDataHandler::GetSingleton();
    if (!dataHandler) return nullptr;

    RE::SpellItem* srcSpell = nullptr;
    if (spec.sourceSpellFormId != 0) {
        srcSpell = dataHandler->LookupForm<RE::SpellItem>(spec.sourceSpellFormId, spec.pluginName);
    }
    if (outSourceSpell) {
        *outSourceSpell = srcSpell;
    }

    if (spec.effectSettingFormId != 0) {
        if (auto* mgef = dataHandler->LookupForm<RE::EffectSetting>(spec.effectSettingFormId, spec.pluginName)) {
            return mgef;
        }
    }

    if (srcSpell && !srcSpell->effects.empty() && srcSpell->effects[0]) {
        return srcSpell->effects[0]->baseEffect;
    }
    return nullptr;
}

CostPreview SpellBuilder::PreviewRecipe(const SpellRecipe& recipe) const {
    CostPreview preview;
    const auto& loader = SpecLoader::GetSingleton();
    const auto& bal = loader.GetBalance();
    const bool strict = loader.Settings().strictBalance;

    if (recipe.slots.empty()) {
        preview.errorReason = "Select at least one spell component.";
        return preview;
    }

    if (static_cast<int>(crafted_.size()) >= bal.maxCustomSpells) {
        preview.errorReason = "Max custom spell limit reached (" + std::to_string(bal.maxCustomSpells) + ").";
        return preview;
    }

    // Validate components, anti-exploit rules, and per-aspect school skill caps (0-19/20-39/40-59/60-79/80-100)
    std::unordered_map<std::string, int> archetypeCounts;
    std::string firstCastType;
    bool hasCc = false;
    bool hasDamage = false;
    float highestEffectCost = -1.0f;
    std::string dominantSchool = "destruction";
    double sumCost = 0.0;
    std::string vfxDesc;

    auto* player = RE::PlayerCharacter::GetSingleton();
    const SchoolTier* highestAspectTier = nullptr;
    int highestAspectSkill = 0;

    for (std::size_t i = 0; i < recipe.slots.size(); ++i) {
        const auto& slot = recipe.slots[i];
        const auto* spec = loader.FindEffect(slot.effectId);
        if (!spec) {
            preview.errorReason = "Unknown component: " + slot.effectId;
            return preview;
        }

        // Blocked crafting-loop fortify effects
        if (strict && std::find(bal.blockedEffects.begin(), bal.blockedEffects.end(), spec->id) != bal.blockedEffects.end()) {
            preview.errorReason = "Blocked by anti-exploit rule: " + spec->displayName;
            return preview;
        }

        // Duplicate archetype cap
        archetypeCounts[spec->archetype]++;
        if (strict && archetypeCounts[spec->archetype] > bal.maxCopiesPerEffectArchetype) {
            preview.errorReason = "Cannot stack duplicate archetype: " + spec->archetype;
            return preview;
        }

        // Mixed cast-type guard (prevents concentration ticking full fire-and-forget projectiles)
        if (i == 0) {
            firstCastType = spec->castType;
        } else if (strict && !bal.allowMixingCastTypes && spec->castType != firstCastType) {
            preview.errorReason = "Cannot mix Concentration and Fire-and-Forget effects.";
            return preview;
        }

        if (strict && spec->isFortifyAttribute && slot.duration < bal.fortifyAttributeMinDurationSec) {
            preview.errorReason = "Fortify attributes require at least " + std::to_string(bal.fortifyAttributeMinDurationSec) + "s duration.";
            return preview;
        }

        if (spec->isCc) hasCc = true;
        if (spec->school == "destruction") hasDamage = true;

        // Per-aspect skill tier (each aspect is capped by its own school's skill)
        int aspectSkill = 15;
        if (player) {
            aspectSkill = static_cast<int>(player->AsActorValueOwner()->GetActorValue(SchoolToActorValue(spec->school)));
        }
        const auto& aspectTier = loader.GetTierForSkill(aspectSkill);

        if (!highestAspectTier || aspectTier.minSkill > highestAspectTier->minSkill) {
            highestAspectTier = &aspectTier;
            highestAspectSkill = aspectSkill;
        } else if (aspectTier.minSkill == highestAspectTier->minSkill && aspectSkill > highestAspectSkill) {
            highestAspectSkill = aspectSkill;
        }

        // Per-aspect cost
        const double mag = std::max<double>(slot.magnitude, 1.0);
        const double dur = std::max<double>(slot.duration, 1.0);
        const double areaMult = 1.0 + (static_cast<double>(std::max(slot.areaFeet, 0)) / bal.areaDivisorFeet) * bal.areaPerStepBonus;

        float deliveryMult = 1.0f;
        if (auto it = bal.deliveryMultipliers.find(recipe.delivery); it != bal.deliveryMultipliers.end()) {
            deliveryMult = it->second;
        }

        const double effCost = static_cast<double>(spec->baseCost) *
                               std::pow(mag, bal.magnitudeExponent) *
                               std::pow(dur, bal.durationExponent) *
                               areaMult *
                               static_cast<double>(deliveryMult);

        // Enforce per-aspect caps against that aspect's own school tier
        if (strict) {
            const float maxAllowedMag = std::max(1.0f, spec->defaultMagnitude * aspectTier.maxMagnitudeMult);
            if (slot.magnitude > maxAllowedMag + 0.01f) {
                preview.errorReason = spec->displayName + " magnitude exceeds " + CapitalizeSchool(spec->school) +
                                      " " + aspectTier.label + " cap (" + std::to_string(static_cast<int>(std::round(maxAllowedMag))) + ").";
                return preview;
            }
            if (slot.duration > aspectTier.maxDurationSec) {
                preview.errorReason = spec->displayName + " duration exceeds " + CapitalizeSchool(spec->school) +
                                      " " + aspectTier.label + " cap (" + std::to_string(aspectTier.maxDurationSec) + "s).";
                return preview;
            }
            if (spec->isCc && slot.duration > aspectTier.maxCcDurationSec) {
                preview.errorReason = spec->displayName + " CC duration exceeds " + CapitalizeSchool(spec->school) +
                                      " " + aspectTier.label + " cap (" + std::to_string(aspectTier.maxCcDurationSec) + "s).";
                return preview;
            }
            if (slot.areaFeet > aspectTier.maxAreaFeet) {
                preview.errorReason = spec->displayName + " area exceeds " + CapitalizeSchool(spec->school) +
                                      " " + aspectTier.label + " cap (" + std::to_string(aspectTier.maxAreaFeet) + "ft).";
                return preview;
            }
            if (static_cast<int>(std::round(effCost)) > aspectTier.maxBaseMagickaCost) {
                preview.errorReason = spec->displayName + " cost exceeds " + CapitalizeSchool(spec->school) +
                                      " " + aspectTier.label + " cap (" + std::to_string(aspectTier.maxBaseMagickaCost) + ").";
                return preview;
            }
        }

        sumCost += effCost;
        if (static_cast<float>(effCost) > highestEffectCost) {
            highestEffectCost = static_cast<float>(effCost);
            dominantSchool = spec->school;
        }

        if (!vfxDesc.empty()) vfxDesc += " + ";
        vfxDesc += spec->visualLabel;
    }

    // Jesse's Spellwright cost formula: baseMagickaCost = avg(aspectCosts) * 2^(N - 1)
    // (1 aspect = avg * 1, 2 aspects = avg * 2 = sum, 3 aspects = avg * 4, 4 aspects = avg * 8)
    const int count = static_cast<int>(recipe.slots.size());
    const double avgCost = sumCost / static_cast<double>(count);
    double combinedCost = avgCost * std::pow(2.0, static_cast<double>(count - 1));
    if (strict && hasCc && hasDamage) {
        combinedCost *= bal.ccCombinedWithDamageCostMult;
    }

    int baseCost = static_cast<int>(std::round(combinedCost));
    const bool isConc = (recipe.delivery == "concentration" || firstCastType == "concentration");
    const int minFloor = isConc ? bal.minConcentrationCostPerSec : bal.minFireAndForgetCost;
    if (bal.enforceMinCostFloor) {
        baseCost = std::max(baseCost, minFloor);
    }

    // Combined spell's overall tier/cap takes the highest cap among the included aspects
    const SchoolTier& combinedCapTier = highestAspectTier ? *highestAspectTier : bal.tiers.front();

    int dominantSkill = 15;
    if (player) {
        dominantSkill = static_cast<int>(player->AsActorValueOwner()->GetActorValue(SchoolToActorValue(dominantSchool)));
    }
    const double skillMult = std::max(0.42, 1.0 - std::pow(std::min(dominantSkill, 100) / 100.0, 0.65) * 0.41);
    const int effectiveCost = std::max(minFloor, static_cast<int>(std::round(baseCost * skillMult)));

    preview.dominantSchool = CapitalizeSchool(dominantSchool);
    preview.tierLabel = combinedCapTier.label;
    preview.requiredSkill = combinedCapTier.minSkill;
    preview.playerSkill = highestAspectSkill;
    preview.baseMagickaCost = baseCost;
    preview.effectiveMagickaCost = effectiveCost;
    preview.vfxSummary = vfxDesc;

    if (strict && count > combinedCapTier.maxEffects) {
        preview.valid = false;
        preview.errorReason = "Exceeds max aspects for " + combinedCapTier.label + " cap (" + std::to_string(combinedCapTier.maxEffects) + ").";
        return preview;
    }
    if (strict && baseCost > combinedCapTier.maxBaseMagickaCost) {
        preview.valid = false;
        preview.errorReason = "Combined cost (" + std::to_string(baseCost) + ") exceeds highest aspect cap (" +
                              combinedCapTier.label + ": " + std::to_string(combinedCapTier.maxBaseMagickaCost) + ").";
        return preview;
    }

    preview.valid = true;
    return preview;
}

RE::SpellItem* SpellBuilder::CraftSpell(const SpellRecipe& recipe, bool equipRightHand, std::string* outError) {
    auto preview = PreviewRecipe(recipe);
    if (!preview.valid) {
        if (outError) *outError = preview.errorReason;
        return nullptr;
    }

    std::uint32_t uid = 0;
    {
        std::scoped_lock lock(mutex_);
        uid = nextUid_++;
    }

    auto* spell = RebuildFromSave(uid, recipe);
    if (!spell) {
        if (outError) *outError = "Failed to allocate runtime SpellItem.";
        return nullptr;
    }

    if (auto* player = RE::PlayerCharacter::GetSingleton()) {
        player->AddSpell(spell);
        if (equipRightHand) {
            if (auto* equipMgr = RE::ActorEquipManager::GetSingleton()) {
                equipMgr->EquipSpell(player, spell, nullptr);
            }
        }
    }

    logger::info("Crafted Spellwright spell '{}' (UID={}, FormID={:08X}, BaseCost={})",
                 recipe.name, uid, spell->GetFormID(), preview.baseMagickaCost);
    return spell;
}

RE::SpellItem* SpellBuilder::RebuildFromSave(std::uint32_t uid, const SpellRecipe& recipe) {
    const auto& loader = SpecLoader::GetSingleton();
    if (recipe.slots.empty()) return nullptr;

    const auto* primarySpec = loader.FindEffect(recipe.slots[0].effectId);
    if (!primarySpec) return nullptr;

    auto* factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::SpellItem>();
    if (!factory) {
        logger::error("Unable to get SpellItem concrete form factory.");
        return nullptr;
    }

    auto* spell = factory->Create();
    if (!spell) return nullptr;

    const auto preview = PreviewRecipe(recipe);
    spell->fullName = recipe.name.empty() ? "Spellwright Custom Spell" : recipe.name;
    spell->data.spellType = RE::MagicSystem::SpellType::kSpell;
    spell->data.castingType = ParseCastingType(recipe.delivery, *primarySpec);
    spell->data.delivery = ParseDelivery(recipe.delivery);
    spell->data.costOverride = preview.baseMagickaCost;
    spell->data.flags.set(RE::SpellItem::SpellFlag::kCostOverride);
    spell->data.chargeTime = (spell->data.castingType == RE::MagicSystem::CastingType::kConcentration) ? 0.0f : 0.5f;

    CraftedSpellRecord rec;
    rec.uid = uid;
    rec.recipe = recipe;
    rec.runtimeSpell = spell;
    rec.baseCost = preview.baseMagickaCost;

    for (std::size_t i = 0; i < recipe.slots.size(); ++i) {
        const auto& slot = recipe.slots[i];
        const auto* spec = loader.FindEffect(slot.effectId);
        if (!spec) continue;

        RE::SpellItem* srcSpell = nullptr;
        auto* mgef = ResolveEffectSetting(*spec, &srcSpell);
        if (!mgef) {
            logger::warn("Could not resolve EffectSetting for '{}'", slot.effectId);
            continue;
        }

        // Copy equip slot from primary source spell so player can equip in either hand
        if (i == 0 && srcSpell && srcSpell->equipSlot) {
            spell->equipSlot = srcSpell->equipSlot;
        }

        auto* eff = new RE::Effect();
        eff->baseEffect = mgef;
        eff->effectItem.magnitude = slot.magnitude;
        eff->effectItem.duration = static_cast<std::uint32_t>(std::max(slot.duration, 0));
        eff->effectItem.area = static_cast<std::uint32_t>(std::max(slot.areaFeet, 0));
        eff->cost = static_cast<float>(preview.baseMagickaCost) / static_cast<float>(recipe.slots.size());
        spell->effects.push_back(eff);

        // Register secondary visual & projectile layers for CastVisualHook
        if (i >= 1) {
            SecondaryVisualLayer layer;
            layer.effectId = spec->id;
            layer.sourceSpellFormId = spec->sourceSpellFormId;
            layer.pluginName = spec->pluginName;
            layer.castingArt = mgef->data.castingArt;
            layer.effectShader = mgef->data.effectShader;
            layer.projectile = mgef->data.projectileBase;
            layer.sourceSpell = srcSpell;
            layer.magnitude = slot.magnitude;
            layer.duration = std::max(slot.duration, 1);
            rec.secondaryLayers.push_back(std::move(layer));
        }
    }

    if (spell->effects.empty()) {
        logger::error("No valid EffectSettings resolved for spell '{}'.", recipe.name);
        return nullptr;
    }

    std::scoped_lock lock(mutex_);
    if (uid >= nextUid_) {
        nextUid_ = uid + 1;
    }
    crafted_.push_back(std::move(rec));
    return spell;
}

bool SpellBuilder::DeleteCraftedSpell(std::uint32_t uid) {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(crafted_.begin(), crafted_.end(), [uid](const auto& r) { return r.uid == uid; });
    if (it == crafted_.end()) return false;

    if (auto* player = RE::PlayerCharacter::GetSingleton(); player && it->runtimeSpell) {
        player->RemoveSpell(it->runtimeSpell);
    }
    crafted_.erase(it);
    return true;
}

bool SpellBuilder::DeleteCraftedSpellByForm(RE::SpellItem* spell) {
    if (!spell) return false;
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(crafted_.begin(), crafted_.end(), [spell](const auto& r) { return r.runtimeSpell == spell; });
    if (it == crafted_.end()) return false;

    if (auto* player = RE::PlayerCharacter::GetSingleton()) {
        player->RemoveSpell(spell);
    }
    crafted_.erase(it);
    return true;
}

const CraftedSpellRecord* SpellBuilder::FindBySpell(RE::FormID spellFormId) const {
    std::scoped_lock lock(mutex_);
    for (const auto& rec : crafted_) {
        if (rec.runtimeSpell && rec.runtimeSpell->GetFormID() == spellFormId) {
            return &rec;
        }
    }
    return nullptr;
}

std::vector<CraftedSpellRecord> SpellBuilder::GetAllCrafted() const {
    std::scoped_lock lock(mutex_);
    return crafted_;
}

void SpellBuilder::ClearAll() {
    std::scoped_lock lock(mutex_);
    crafted_.clear();
    nextUid_ = 1;
}

}  // namespace Spellwright
