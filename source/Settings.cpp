#include "Settings.h"

#include "SettingsFile.h"

#include <fstream>

namespace settings
{
	void Init(const std::string& a_iniFileName)
	{
		std::ifstream stream(std::filesystem::path("Data/SKSE/Plugins") / a_iniFileName,
			std::ios::binary | std::ios::ate);
		const auto size = stream.tellg();
		if (size <= 0 || size > static_cast<std::streamoff>(IUI::SettingsFile::MaxSize)) return;
		std::string contents(static_cast<std::size_t>(size), '\0');
		stream.seekg(0);
		if (!stream.read(contents.data(), static_cast<std::streamsize>(contents.size()))) return;
		if (const auto level = IUI::SettingsFile::LogLevel(contents, static_cast<unsigned>(logger::level::off)))
			debug::logLevel = static_cast<logger::level>(*level);
	}
}
