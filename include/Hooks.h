#pragma once

namespace hooks {
class GFxMovieRoot {
public:
    // The native direct call is a variadic Invoke wrapper, not InvokeArgs.
    static inline REL::Relocation<const char*(*)(RE::GFxMovieRoot*, const char*, const char*, ...)> Invoke;
};

float PatchGFxMovie(RE::GFxMovieRoot*, float, std::uint32_t, RE::IMenu*);
const char* InitExtensionsAndNotify(RE::GFxMovieRoot*, const char*, const char*, RE::IMenu*);
bool Install();
}
