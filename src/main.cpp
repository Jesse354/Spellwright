#include "PCH.h"
#include "CastVisualHook.h"
#include "PapyrusBridge.h"
#include "Serialization.h"
#include "SpecLoader.h"

namespace {

void SetupLog() {
    auto path = SKSE::log::log_directory();
    if (!path) return;
    *path /= "Spellwright.log";
    auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
    auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
    log->set_level(spdlog::level::info);
    log->flush_on(spdlog::level::info);
    spdlog::set_default_logger(std::move(log));
    spdlog::set_pattern("[%H:%M:%S] [%l] %v");
}

void OnMessage(SKSE::MessagingInterface::Message* a_msg) {
    if (!a_msg) return;
    if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
        Spellwright::SpecLoader::GetSingleton().LoadAll();
        Spellwright::CastVisualHook::GetSingleton().Install();
        logger::info("Spellwright v0.1.0 initialized on kDataLoaded.");
    }
}

}  // namespace

SKSEPluginLoad(const SKSE::LoadInterface* a_skse) {
    SetupLog();
    SKSE::Init(a_skse);

    logger::info("Spellwright SKSE plugin loading (CommonLibSSE-NG SE/AE)...");

    if (auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnMessage);
    }

    if (auto* papyrus = SKSE::GetPapyrusInterface()) {
        papyrus->Register(Spellwright::PapyrusBridge::RegisterFunctions);
    }

    Spellwright::Serialization::Register();
    return true;
}
