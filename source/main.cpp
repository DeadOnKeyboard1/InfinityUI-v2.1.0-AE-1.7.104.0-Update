#include "Hooks.h"
#include "Settings.h"

#include "utils/Logger.h"

SKSEPluginInfo(
    .Version = REL::Version{2, 1, 8, 0},
    .Name = "InfinityUI"sv,
    .Author = "alexsylex"sv,
    .StructCompatibility = SKSE::StructCompatibility::Dependent,
    .RuntimeCompatibility = {SKSE::VersionIndependence::AddressLibrary, true},
    .MinimumSKSEVersion = REL::Version{0, 0, 0, 0}
)

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	if (!a_skse || a_skse->IsEditor()) return false;
	const auto runtime = a_skse->RuntimeVersion();
	if (runtime[0] == 1 && runtime[1] == 4) return false;
	const SKSE::PluginDeclaration* plugin = SKSE::PluginDeclaration::GetSingleton();

	// SKSE encodes RUNTIME_TYPE_GOG (1) in the low nibble of runtimeVersion.
	constexpr std::uint16_t gogRuntimeType = 1;
	if (!logger::init(plugin->GetName(), runtime[3] == gogRuntimeType))
		logger::warn("InfinityUI could not open its log file");

	logger::info("Loading {} {} on Skyrim {}...", plugin->GetName(), plugin->GetVersion(), runtime);

	SKSE::Init(a_skse, SKSE::InitInfo{ .log = false });

	settings::Init(std::string(plugin->GetName()) + ".ini");

	logger::set_level(settings::debug::logLevel, settings::debug::logLevel);

	if (!hooks::Install()) return false;

	logger::set_level(logger::level::info, logger::level::info);
	logger::info("Successfully loaded!");

	logger::set_level(settings::debug::logLevel, settings::debug::logLevel);

	return true;
}
