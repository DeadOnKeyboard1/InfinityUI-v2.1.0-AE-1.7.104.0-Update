#include "Hooks.h"

#include "GFxMoviePatcher.h"
#include "HookCode.h"
#include "HookPolicy.h"

namespace hooks
{
	namespace
	{
		using Branches = std::array<std::uint8_t, policy::BranchSpan>;

		bool CommitBranches(std::uint8_t* site, const Branches& original, const Branches& replacement)
		{
			MEMORY_BASIC_INFORMATION region{};
			if (!::VirtualQuery(site, &region, sizeof(region)) || region.State != MEM_COMMIT ||
				!policy::Contains(reinterpret_cast<std::uintptr_t>(region.BaseAddress), region.RegionSize,
					reinterpret_cast<std::uintptr_t>(site), original.size())) return false;

			DWORD protection{};
			if (!::VirtualProtect(site, original.size(), PAGE_EXECUTE_READWRITE, &protection)) return false;
			DWORD discarded{};
			if (std::memcmp(site, original.data(), original.size()) != 0) {
				if (!::VirtualProtect(site, original.size(), protection, &discarded))
					logger::error("InfinityUI could not restore protection at its hook sites");
				return false;
			}

			std::memcpy(site, replacement.data(), replacement.size());
			const auto process = ::GetCurrentProcess();
			if (::FlushInstructionCache(process, site, replacement.size()) &&
				::VirtualProtect(site, original.size(), protection, &discarded)) return true;

			// A failed protection change leaves the page writable for rollback.
			std::memcpy(site, original.data(), original.size());
			const bool flushed = ::FlushInstructionCache(process, site, original.size()) != FALSE;
			const bool restored = ::VirtualProtect(site, original.size(), protection, &discarded) != FALSE;
			if (!flushed || !restored) logger::error("InfinityUI could not complete hook rollback");
			return false;
		}
	}

	bool Install()
	{
		const auto& module = REL::Module::get();
		const auto text = module.segment(REL::Segment::textx);
		const auto data = module.segment(REL::Segment::rdata);
		const auto base = REL::Relocation<std::uintptr_t>{REL::RelocationID{80302,82325}}.address();
		const auto sites = policy::Offsets(REL::Module::IsSE());
		const auto length = sites.invoke + policy::InvokeSize;
		const auto isNativeEntry = [&](std::uintptr_t address, std::size_t span) {
			if (!policy::Contains(text.address(), text.size(), address, span)) return false;
			DWORD64 imageBase{};
			const auto* function = ::RtlLookupFunctionEntry(address, &imageBase, nullptr);
			return function && function->EndAddress > function->BeginAddress &&
				imageBase == module.base() && address - imageBase == function->BeginAddress &&
				policy::Contains(imageBase + function->BeginAddress, function->EndAddress - function->BeginAddress,
					address, span);
		};
		if (!isNativeEntry(base, length)) {
			logger::error("InfinityUI LoadMovie does not match the native function boundary");
			return false;
		}
		std::array<std::uint8_t, policy::Offsets(true).invoke + policy::InvokeSize> snapshot;
		std::memcpy(snapshot.data(), reinterpret_cast<const void*>(base), length);
		const auto code = std::span(snapshot).first(length);
		if (!policy::Valid(code, sites)) {
			logger::error("InfinityUI hook instruction/argument validation failed");
			return false;
		}
		std::int32_t nameDisplacement{};
		std::memcpy(&nameDisplacement, code.data() + sites.invoke - 7, sizeof(nameDisplacement));
		const auto nameAddress = base + sites.invoke - 3 + nameDisplacement;
		constexpr char method[] = "_root.InitExtensions";
		if (!policy::Contains(data.address(), data.size(), nameAddress, sizeof(method)) ||
			std::memcmp(reinterpret_cast<const void*>(nameAddress), method, sizeof(method))) {
			logger::error("InfinityUI InitExtensions method identity check failed");
			return false;
		}
		std::int32_t callDisplacement{};
		std::memcpy(&callDisplacement, code.data() + sites.invoke + 1, sizeof(callDisplacement));
		const auto originalInvoke = base + length + callDisplacement;
		if (!isNativeEntry(originalInvoke, 16)) {
			logger::error("InfinityUI Invoke does not start at a native function boundary");
			return false;
		}
		const auto source = base + sites.advance;
		Branches originalBytes;
		std::memcpy(originalBytes.data(), code.data() + sites.advance, originalBytes.size());
		const CallWithMenu advanceCode{reinterpret_cast<std::uintptr_t>(&PatchGFxMovie), source + policy::AdvanceSize};
		const CallWithMenu invokeCode{reinterpret_cast<std::uintptr_t>(&InitExtensionsAndNotify), base + length};
		const auto bytes = sizeof(std::uintptr_t) + advanceCode.getSize() + invokeCode.getSize();
		SKSE::AllocTrampoline(bytes);
		const auto slot = static_cast<std::uint8_t*>(SKSE::GetTrampoline().allocate(bytes));
		const auto advanceStub = slot + sizeof(std::uintptr_t);
		const auto invokeStub = advanceStub + advanceCode.getSize();
		const auto advancePointer = reinterpret_cast<std::uintptr_t>(advanceStub);
		const auto replacement = policy::BuildBranches(originalBytes, source, reinterpret_cast<std::uintptr_t>(slot),
			reinterpret_cast<std::uintptr_t>(invokeStub));
		if (!replacement) {
			logger::error("InfinityUI trampoline is out of range");
			return false;
		}
		std::memcpy(slot, &advancePointer, sizeof(advancePointer));
		std::memcpy(advanceStub, advanceCode.getCode(), advanceCode.getSize());
		std::memcpy(invokeStub, invokeCode.getCode(), invokeCode.getSize());
		if (!::FlushInstructionCache(::GetCurrentProcess(), slot, bytes)) {
			logger::error("InfinityUI could not flush the trampoline instruction cache");
			return false;
		}
		GFxMovieRoot::Invoke = originalInvoke;
		if (!CommitBranches(reinterpret_cast<std::uint8_t*>(source), originalBytes, *replacement)) {
			logger::error("InfinityUI could not install both validated hooks");
			return false;
		}
		return true;
	}

	float PatchGFxMovie(RE::GFxMovieRoot* a_movieRoot, float a_deltaT, std::uint32_t a_frameCatchUpCount, RE::IMenu* a_menu)
	{
		if (!a_movieRoot) return 0.0F;
		float nextFrame{};
		try {
			nextFrame = a_movieRoot->Advance(a_deltaT, a_frameCatchUpCount);
			if (!a_menu) return nextFrame;
			IUI::GFxMoviePatcher moviePatcher{ a_menu, a_movieRoot };
			const int loadedInstancesCount = moviePatcher.LoadInstancePatches();
			if (loadedInstancesCount) {
				logger::info("Patches loaded for {}: {}", moviePatcher.MovieName(), loadedInstancesCount);
			}
		} catch (const std::exception& error) {
			logger::error("Scaleform patch callback failed: {}", error.what());
		} catch (...) {
			logger::error("Scaleform patch callback failed");
		}
		return nextFrame;
	}

	const char* InitExtensionsAndNotify(RE::GFxMovieRoot* a_movieRoot, const char* a_methodName, const char* a_argFmt, RE::IMenu* a_menu)
	{
		if (!a_movieRoot) return nullptr;
		const char* result{};
		try {
			result = GFxMovieRoot::Invoke(a_movieRoot, a_methodName, a_argFmt);
			if (a_menu) IUI::API::DispatchMessage(IUI::API::PostInitExtensionsMessage{ a_menu, a_movieRoot });
		} catch (const std::exception& error) {
			logger::error("Scaleform InitExtensions callback failed: {}", error.what());
		} catch (...) {
			logger::error("Scaleform InitExtensions callback failed");
		}
		return result;
	}
}
