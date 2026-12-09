# Building InfinityUI 2.1.8

Use an x64 MSVC developer shell, the Microsoft C++ toolset 14.51.36231,
Windows SDK 10.0.26100.0, CMake 3.31.8, Ninja and Git. The Vortex archive
contains the exact x64 Release DLL that passed the in-game test.

1. Check out [CommonLibSSE-NG 19.0.0](https://github.com/alandtse/CommonLibSSE-NG/tree/645723cf22c207e648db86b7170429eada48bad6) at commit `645723cf22c207e648db86b7170429eada48bad6`. Point `INFINITY_COMMONLIB_SOURCE_DIR` to it.
2. Check out [Xbyak 7.42](https://github.com/herumi/xbyak/tree/b9f2bc7e40913cc539b199936caf5487c158831b) at commit `b9f2bc7e40913cc539b199936caf5487c158831b`. Point `INFINITY_XBYAK_SOURCE_DIR` to it.
3. Bootstrap [vcpkg at the manifest baseline](https://github.com/microsoft/vcpkg/tree/9e44ec0e9f247d77c230ced0ee66c76296837807) and set `VCPKG_ROOT` to the checkout.
4. Configure and build from this directory.

```powershell
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
```

The resulting DLL is `build/release/InfinityUI.dll`. The presets enable the
SE/AE ABI, Xbyak and the SDK patch-safety build option. They use the static
dependency triplet with the dynamic MSVC CRT.

## Dependency source

CommonLib's pinned [commonlib-shared source](https://github.com/libxse/commonlib-shared/archive/def5f6c93db28d20307d8e55a62118fc1c4f0b6c.tar.gz)
and [MinHook v1.3.4 HDE64](https://github.com/TsudaKageyu/minhook/tree/v1.3.4/src/hde)
are fetched by the exact CommonLib checkout. For an offline build, point CMake
variables `FETCHCONTENT_SOURCE_DIR_COMMONLIB_SHARED` and
`FETCHCONTENT_SOURCE_DIR_HDE64` to the extracted source trees.

The vcpkg baseline records the port revisions, sources and patches for
[fmt 12.2.0](https://github.com/fmtlib/fmt/tree/12.2.0),
[spdlog 1.17.0](https://github.com/gabime/spdlog/tree/v1.17.0),
[DirectX Tool Kit May 2026](https://github.com/microsoft/DirectXTK/tree/may2026),
[DirectXMath June 2026](https://github.com/microsoft/DirectXMath/tree/jun2026)
and [rapidcsv 9.07](https://github.com/d99kris/rapidcsv/tree/v9.07).

Keep this matching source archive and these exact dependency sources accessible
alongside the binary release.
