#include "CastVisualHook.h"

namespace Spellwright {

CastVisualHook& CastVisualHook::GetSingleton() {
    static CastVisualHook instance;
    return instance;
}

void CastVisualHook::Install() {
    if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
        holder->AddEventSink<RE::TESSpellCastEvent>(this);
        logger::info("CastVisualHook installed on TESSpellCastEvent.");
    }
}

RE::NiPoint3 CastVisualHook::GetCastOrigin(RE::Actor* caster) {
    if (auto* root = caster->Get3D()) {
        if (auto* rHand = root->GetObjectByName("NPC R MagicNode [RMag]")) {
            return rHand->world.translate;
        }
        if (auto* lHand = root->GetObjectByName("NPC L MagicNode [LMag]")) {
            return lHand->world.translate;
        }
    }
    auto pos = caster->GetPosition();
    pos.z += 110.0f;  // Fallback chest/hand height
    return pos;
}

void CastVisualHook::ApplySecondaryHandVisuals(RE::Actor* caster, const SecondaryVisualLayer& layer) {
    if (!caster) return;
    const float vfxDuration = std::clamp(static_cast<float>(layer.duration), 0.65f, 3.0f);

    if (layer.castingArt) {
        caster->ApplyArtObject(layer.castingArt, vfxDuration, nullptr, false, false, nullptr, false);
    }
    if (layer.effectShader) {
        caster->ApplyEffectShader(layer.effectShader, vfxDuration);
    }
}

void CastVisualHook::FireSecondaryAimProjectile(RE::Actor* caster, const SecondaryVisualLayer& layer) {
    if (!caster || !layer.projectile || !layer.sourceSpell) return;

    const auto origin = GetCastOrigin(caster);
    RE::Projectile::LaunchData launchData(
        caster,
        origin,
        RE::Projectile::ProjectileRot{caster->GetAimAngle(), caster->GetAngleZ()},
        layer.sourceSpell);

    launchData.projectileBase = layer.projectile;
    launchData.desiredTarget = nullptr;
    launchData.castingSource = RE::MagicSystem::CastingSource::kRightHand;
    launchData.autoAim = false;

    RE::ProjectileHandle handle;
    RE::Projectile::Launch(&handle, launchData);
}

RE::BSEventNotifyControl CastVisualHook::ProcessEvent(
    const RE::TESSpellCastEvent* a_event,
    RE::BSTEventSource<RE::TESSpellCastEvent>*) {
    if (!a_event || !a_event->object) {
        return RE::BSEventNotifyControl::kContinue;
    }

    if (!SpecLoader::GetSingleton().Settings().enableDualVfx) {
        return RE::BSEventNotifyControl::kContinue;
    }

    auto* caster = a_event->object->As<RE::Actor>();
    if (!caster || !caster->IsPlayerRef()) {
        return RE::BSEventNotifyControl::kContinue;
    }

    const auto* record = SpellBuilder::GetSingleton().FindBySpell(a_event->spell);
    if (!record || record->secondaryLayers.empty()) {
        return RE::BSEventNotifyControl::kContinue;
    }

    for (const auto& layer : record->secondaryLayers) {
        ApplySecondaryHandVisuals(caster, layer);
        FireSecondaryAimProjectile(caster, layer);
    }

    return RE::BSEventNotifyControl::kContinue;
}

}  // namespace Spellwright
