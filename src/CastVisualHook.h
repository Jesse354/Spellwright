#pragma once

#include "PCH.h"
#include "SpellBuilder.h"

namespace Spellwright {

// Native SKSE cast-event sink that layers secondary VisualEffects on the casting hand
// and launches secondary projectiles along the player's live aim vector (e.g., Flames + Sparks).
class CastVisualHook : public RE::BSTEventSink<RE::TESSpellCastEvent> {
public:
    static CastVisualHook& GetSingleton();

    void Install();

    RE::BSEventNotifyControl ProcessEvent(
        const RE::TESSpellCastEvent* a_event,
        RE::BSTEventSource<RE::TESSpellCastEvent>* a_eventSource) override;

private:
    CastVisualHook() = default;

    static void ApplySecondaryHandVisuals(RE::Actor* caster, const SecondaryVisualLayer& layer);
    static void FireSecondaryAimProjectile(RE::Actor* caster, const SecondaryVisualLayer& layer);
    static RE::NiPoint3 GetCastOrigin(RE::Actor* caster);
};

}  // namespace Spellwright
