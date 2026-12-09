#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <intrin.h>
#include "HookPolicy.h"
#include "HookCode.h"
#include "PatchFiles.h"
#include "SettingsFile.h"
#include "ValuePolicy.h"

namespace {
unsigned checks{};
void Check(bool value,const char* message) {
    ++checks;
    if (!value) { std::cerr<<message<<'\n'; std::exit(1); }
}
void* bridge{};
void* receivedRoot{};
void* receivedMenu{};
float receivedDelta{};
std::uint32_t receivedCount{};
bool aligned{};
extern "C" __declspec(noinline) std::uintptr_t Callback(void* root,float delta,std::uint32_t count,void* menu) {
    receivedRoot=root; receivedDelta=delta; receivedCount=count; receivedMenu=menu;
    aligned=(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress())&15)==8;
    return 0x12345678;
}
}

int main() {
    using namespace IUI;
    for (bool se:{false,true}) {
        const auto sites=hooks::policy::Offsets(se);
        std::vector<std::uint8_t> code(sites.invoke+5);
        const std::array<std::uint8_t,6> advance{0xff,0x90,0x28,1,0,0};
        const std::array<std::uint8_t,7> loadMenu{0x48,0x8b,0xbd,0x58,0x01,0,0};
        const std::array<std::uint8_t,4> saveMenu{0x48,0x89,0x50,0x10};
        const std::array<std::uint8_t,7> frameBase{0x48,0x8d,0xa8,0xb8,0xfe,0xff,0xff};
        const std::array<std::uint8_t,3> receiver{0x48,0x8b,0xcb},zero{0x0f,se ? std::uint8_t{0x28} : std::uint8_t{0x57},se ? std::uint8_t{0xce} : std::uint8_t{0xc9}},format{0x45,0x33,0xc0},name{0x48,0x8d,0x15};
        std::copy(advance.begin(),advance.end(),code.begin()+sites.advance);
        std::copy(loadMenu.begin(),loadMenu.end(),code.begin()+0x37d);
        std::copy(saveMenu.begin(),saveMenu.end(),code.begin()+0x7);
        std::copy(frameBase.begin(),frameBase.end(),code.begin()+0x19);
        std::copy(receiver.begin(),receiver.end(),code.begin()+sites.advance-3);
        std::copy(zero.begin(),zero.end(),code.begin()+sites.advance-6);
        std::copy(format.begin(),format.end(),code.begin()+sites.invoke-13);
        std::copy(name.begin(),name.end(),code.begin()+sites.invoke-10);
        std::copy(receiver.begin(),receiver.end(),code.begin()+sites.invoke-3);
        code[sites.invoke]=0xe8;
        Check(hooks::policy::Valid(code,sites),"Valid native call policy rejected");
        code[sites.advance-5]=se ? 0x57 : 0x28;
        code[sites.advance-4]=se ? 0xc9 : 0xce;
        Check(!hooks::policy::Valid(code,sites),"Wrong runtime's float argument instruction accepted");
        std::copy(zero.begin(),zero.end(),code.begin()+sites.advance-6);
        for (auto position:{sites.advance,sites.advance+2,sites.advance-3,sites.advance-6,sites.invoke,sites.invoke-13,sites.invoke-10,
                sites.invoke-3,std::size_t{0x37d},std::size_t{0x7},std::size_t{0x19}}) {
            code[position]^=0x80;
            Check(!hooks::policy::Valid(code,sites),"Changed instruction/argument setup accepted");
            code[position]^=0x80;
        }
        Check(!hooks::policy::Valid(std::span(code.data(),sites.invoke),sites),"Truncated instruction span accepted");
        for (std::size_t tail=1;tail<5;++tail)
            Check(!hooks::policy::Valid(std::span(code.data(),sites.invoke+tail),sites),"Partial CALL displacement accepted");
    }
    Check(hooks::policy::Contains(10,20,10,20),"Valid image range rejected");
    Check(!hooks::policy::Contains(10,20,9,1) && !hooks::policy::Contains(10,20,25,6),"Out-of-range image memory accepted");
    Check(!hooks::policy::Contains(10,20,UINTPTR_MAX,1),"Overflowing image address accepted");
    namespace hook = hooks::policy;
    Check(hook::Displacement(10,10) == 0 && hook::Displacement(100,45) == -55,
          "Zero or backwards branch displacement was calculated incorrectly");
    Check(hook::Displacement(0,0x7fffffffu) == INT32_MAX && hook::Displacement(0x80000000u,0) == INT32_MIN,
          "Valid near-branch range limit was rejected");
    Check(!hook::Displacement(0,0x80000000u) && !hook::Displacement(0x80000001u,0) &&
          !hook::Displacement(0,UINTPTR_MAX), "Out-of-range branch displacement was accepted");
    std::array<std::uint8_t, hook::BranchSpan> originalBranches{};
    originalBranches.fill(0x90);
    Check(!hook::BuildBranches(originalBranches, UINTPTR_MAX, 0, 0), "Wrapping source address was accepted");
    Check(!hook::BuildBranches(originalBranches, 0x100, UINTPTR_MAX, 0x200) &&
          !hook::BuildBranches(originalBranches, 0x100, 0x200, UINTPTR_MAX),
          "A branch pair with one unreachable target was accepted");
    Xbyak::CodeGenerator branchFixture;
    const auto* slot = branchFixture.getCurr();
    branchFixture.dq(0);
    const auto* branchStart = branchFixture.getCurr();
    branchFixture.nop(hook::BranchSpan);
    const auto* targetAdvance = branchFixture.getCurr();
    branchFixture.mov(branchFixture.eax, 17); branchFixture.ret();
    const auto* targetInvoke = branchFixture.getCurr();
    branchFixture.mov(branchFixture.eax, 34); branchFixture.ret();
    branchFixture.ready();
    const auto address = reinterpret_cast<std::uintptr_t>(targetAdvance);
    std::memcpy(const_cast<std::uint8_t*>(slot), &address, sizeof(address));
    const auto pair = hook::BuildBranches(originalBranches, reinterpret_cast<std::uintptr_t>(branchStart),
        reinterpret_cast<std::uintptr_t>(slot), reinterpret_cast<std::uintptr_t>(targetInvoke));
    Check(pair.has_value(), "Local hook branch pair could not be generated");
    Check(std::equal(pair->begin() + hook::AdvanceSize, pair->end() - hook::InvokeSize,
        originalBranches.begin() + hook::AdvanceSize), "Hook branch pair changed instructions between sites");
    std::memcpy(const_cast<std::uint8_t*>(branchStart), pair->data(), pair->size());
    const auto* secondBranch = branchStart + hook::BranchSpan - hook::InvokeSize;
    using BranchProbe = unsigned(*)();
    Check(reinterpret_cast<BranchProbe>(branchStart)() == 17 &&
          reinterpret_cast<BranchProbe>(secondBranch)() == 34, "Native branch encodings jumped to the wrong targets");
    Check(PatchFiles::MovieName("Interface/Exported/HUDMenu.swf")=="HUDMenu","Movie URL basename extraction failed");
    Check(PatchFiles::MovieName("Interface\\HUDMenu.swf")=="HUDMenu","Windows movie URL separator failed");
    Check(PatchFiles::MovieName("Interface/HUDMenu.custom.swf")=="HUDMenu.custom","Dotted movie name truncated");
    Check(PatchFiles::MovieName("../").empty(),"Empty movie filename accepted");
    Check(PatchFiles::MovieName("Interface/...swf").empty(),"Parent directory accepted as a movie name");
    Check(PatchFiles::MovieName("Interface/C:foo.swf").empty(),"Drive-relative movie name accepted");
    Check(PatchFiles::MovieDirectory("INTERFACE\\EXPORTED\\HUDMenu.swf") == "Data/Interface/EXPORTED",
          "Exported movie base directory was lost");
    Check(PatchFiles::MovieDirectory("Interface/HUDMenu.swf") == "Data/Interface" &&
        PatchFiles::MovieDirectory("HUDMenu.swf") == "Data/Interface", "Root movie path changed");
    Check(PatchFiles::MovieDirectory("/Skyrim/Data/Interface/Mod\\Sub/HUDMenu.swf") == "Data/Interface/Mod/Sub",
          "Nested movie URL lost a directory");
    Check(PatchFiles::MovieDirectory("/Interface/Game/Data/Interface/Mod/HUDMenu.swf") == "Data/Interface/Mod",
          "An earlier Interface component overrode the game Data/Interface directory");
    Check(PatchFiles::MovieDirectory("Data/Interface/Mod/Data/Interface/HUDMenu.swf") == "Data/Interface/Mod/Data/Interface",
          "A nested Data/Interface component replaced the game directory");
    Check(PatchFiles::MovieDirectory("Data/YourInterface/Mod/HUDMenu.swf") == "Data/Interface",
          "Interface substring was accepted as a directory component");
    Check(PatchFiles::MovieDirectory("Data/Interface/Mod/../HUDMenu.swf") == "Data/Interface" &&
        PatchFiles::MovieDirectory("Data/Interface/C:/HUDMenu.swf") == "Data/Interface", "Unsafe movie base directory accepted");
    Check(PatchFiles::MemberPath("root","root/a/b.SWF")=="a.b","Uppercase SWF member path failed");
    Check(PatchFiles::MemberPath("root","root/a..b.SWF").empty(),"Empty ActionScript path component accepted");
    Check(PatchFiles::MemberPath("root","other/a.swf").empty(),"Parent traversal accepted as AS member path");
    Check(PatchFiles::MemberPath("root","root/_root/a.swf") == "a" &&
        PatchFiles::MemberPath("root","root/_root.a.swf") == "a","Root aliases resolve to distinct targets");
    Check(PatchFiles::MemberPath("root","root/_root.swf").empty(),"Attempt to replace the entire movie root was accepted");
    Check(PatchFiles::MemberName("a.b")=="b" && PatchFiles::ParentName("a.b")=="a","Nested member extraction failed");
    Check(PatchFiles::ParentName("a")=="_root","Top-level movie parent changed");
    Check(MovieClipDepth(0)==0 && MovieClipDepth(42)==42,"Valid movie depth rejected");
    Check(MovieClipDepth(-16383, true)==-16383 && !MovieClipDepth(-16383),"Timeline depth accepted in the dynamic clip range");
    Check(!MovieClipDepth(-2147483649., true),"Out-of-range timeline depth accepted");
    const std::array<unsigned char, 8> plainMovie{'F','W','S',8,20,0,0,0};
    const std::array<unsigned char, 10> zippedMovie{'C','W','S',8,40,0,0,0,0x78,0x9c};
    const std::array<unsigned char, 17> lzmaMovie{'Z','W','S',13,40,0,0,0,15,0,0,0,0x5d,0,0,0x80,0};
    Check(PatchFiles::ValidMovieHeader(plainMovie,20) && !PatchFiles::ValidMovieHeader(plainMovie,19),
          "Uncompressed SWF length was not checked");
    Check(PatchFiles::ValidMovieHeader(zippedMovie,15) && !PatchFiles::ValidMovieHeader(zippedMovie,13),
          "Compressed SWF was rejected or a truncated stream was accepted");
    Check(PatchFiles::ValidMovieHeader(lzmaMovie,32) && !PatchFiles::ValidMovieHeader(lzmaMovie,17),
          "LZMA SWF header or minimum size validation failed");
    auto invalidZlib = zippedMovie;
    invalidZlib[9] = 0xff;
    Check(!PatchFiles::ValidMovieHeader(invalidZlib,40),"Invalid zlib header accepted");
    invalidZlib = zippedMovie;
    invalidZlib[3] = 5;
    Check(!PatchFiles::ValidMovieHeader(invalidZlib,40),"A zlib SWF version earlier than 6 was accepted");
    Check(!PatchFiles::ValidMovieHeader(std::span(zippedMovie).first(9),40),"Incomplete zlib header accepted");
    Check(!PatchFiles::ValidMovieHeader(lzmaMovie,26),"Truncated declared LZMA payload accepted");
    auto invalidLzma = lzmaMovie;
    invalidLzma[12] = 225;
    Check(!PatchFiles::ValidMovieHeader(invalidLzma,32),"Invalid LZMA properties accepted");
    invalidLzma = lzmaMovie;
    invalidLzma[3] = 12;
    Check(!PatchFiles::ValidMovieHeader(invalidLzma,32),"A LZMA SWF version earlier than 13 was accepted");
    auto shortMovie = plainMovie;
    shortMovie[4] = 14;
    Check(!PatchFiles::ValidMovieHeader(shortMovie,40),"Impossible uncompressed SWF length accepted");
    auto invalidHeader = plainMovie;
    invalidHeader[2] = 'Z';
    Check(!PatchFiles::ValidMovieHeader(invalidHeader,40),"Unknown SWF signature accepted");
    invalidHeader = plainMovie;
    invalidHeader[3] = 0;
    Check(!PatchFiles::ValidMovieHeader(invalidHeader,40),"Zero SWF version accepted");
    for (double number:{-1.,.5,2147483648.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        Check(!MovieClipDepth(number),"Invalid numeric movie depth accepted");

    Check(ValidLogLevel(0,6) && ValidLogLevel(6,6),"Valid log severity rejected");
    Check(!ValidLogLevel(7,6) && !ValidLogLevel(UINT32_MAX,6),"Invalid log severity accepted");
    using SettingsFile::LogLevel;
    Check(LogLevel("[Debug]\r\nuLogLevel=0\r\n",6) == 0, "Default-form INI was not parsed");
    Check(LogLevel("[Debug]\ruLogLevel=3\r[Other]\ruLogLevel=5",6) == 3, "CR-only INI did not preserve section boundaries");
    Check(LogLevel("\xEF\xBB\xBF [ DEBUG ] ; comment\nuLoGLeVeL = +6 # comment",6) == 6,
        "UTF-8 BOM, case or whitespace prevented reading the log level");
    for (bool littleEndian : {false,true}) {
        std::string utf16 = littleEndian ? "\xFF\xFE" : "\xFE\xFF";
        for (char c : std::string_view("[Debug]\r\nuLogLevel=2")) {
            utf16.push_back(littleEndian ? c : '\0');
            utf16.push_back(littleEndian ? '\0' : c);
        }
        Check(LogLevel(utf16,6) == 2, "UTF-16 log level was not parsed");
        utf16.push_back('\0');
        Check(!LogLevel(utf16,6), "Truncated UTF-16 accepted");
    }
    Check(LogLevel("[Debug]\nuLogLevel=1\n[Else]\nuLogLevel=6",6) == 1, "Unrelated section changed the log level");
    Check(!LogLevel("uLogLevel=6\n[Debug\nuLogLevel=0",6), "Malformed section activated the debug key");
    for (auto bad : {"", "-1", "3extra", "7", "42949672960", "++2"})
        Check(!LogLevel(std::string("[Debug]\nuLogLevel=") + bad,6), "Invalid INI log level accepted");
    Check(LogLevel("[Debug]\nuLogLevel=bad\nuLogLevel=1",6) == 1 &&
        !LogLevel("[Debug]\nuLogLevel=1\nuLogLevel=bad",6), "Duplicate INI key did not use the last entry");
    Check(!LogLevel(std::string(SettingsFile::MaxSize + 1, ' '),6), "Oversized INI accepted");
    const auto parent=std::filesystem::absolute("build/ng19/test-fixtures");
    const auto fixture=parent/("infinity-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!std::filesystem::create_directories(fixture)) { std::cerr<<"Fixture already exists\n"; return 1; }
    const auto expectedParent=std::filesystem::weakly_canonical(parent);
    std::filesystem::create_directories(fixture/"a");
    std::ofstream(fixture/"a/b.swf")<<"fixture";
    std::ofstream(fixture/"a/c.SWF")<<"fixture";
    std::ofstream(fixture/"a.swf")<<"fixture";
    std::ofstream(fixture/"z.swf")<<"fixture";
    std::ofstream(fixture/"ignore.txt")<<"fixture";
    {
        std::ofstream movie(fixture/"valid.header",std::ios::binary);
        movie.write(reinterpret_cast<const char*>(plainMovie.data()),plainMovie.size());
        movie << std::string(12, '\0');
    }
    Check(PatchFiles::HasMovieHeader(fixture/"valid.header") && !PatchFiles::HasMovieHeader(fixture/"a.swf") &&
        !PatchFiles::HasMovieHeader(fixture/"missing.swf"),"Real file header probe accepted invalid or unreadable data");
    std::vector<std::filesystem::path> files;
    unsigned errors{};
    PatchFiles::Visit(fixture,[&](const auto& file) { files.push_back(file); },[&](auto) { ++errors; });
    Check(files.size()==4 && errors==0,"Patch traversal includes wrong files or fails on ordinary folders");
    Check(files==std::vector<std::filesystem::path>{fixture/"a.swf",fixture/"z.swf",fixture/"a/b.swf",fixture/"a/c.SWF"},
          "Patch traversal is not deterministic and parent-before-child");
    PatchFiles::Visit(fixture/"missing",[](const auto&) {},[&](auto) { ++errors; });
    Check(errors==1,"Missing optional path must report an error without throwing");
    std::error_code symlinkError;
    std::filesystem::create_directory_symlink(fixture,fixture/"a/loop",symlinkError);
    if (!symlinkError) {
        errors=0; files.clear();
        PatchFiles::Visit(fixture,[&](const auto& file) { files.push_back(file); },[&](auto) { ++errors; });
        Check(files.size()==4 && errors==1,"Directory link cycle was not bounded");
    } else std::cout<<"Directory symlink fixture skipped: privilege unavailable\n";
    std::ofstream(fixture/"a.before.swf") << "fixture";
    std::ofstream(fixture/"_root.a.swf") << "fixture";
    const auto patches = PatchFiles::Collect(fixture, [](std::error_code) {});
    Check(patches.size() == 6, "Dotted or root-qualified file was lost during discovery");
    Check(patches[0].target == "a" && patches[1].target == "a" && patches[2].target == "z" &&
        patches[3].target == "a.before", "Dot-separated target was not ordered after its parent");
    Check(patches[0].file == fixture/"_root.a.swf" && patches[1].file == fixture/"a.swf",
        "Existing ordering between aliases of the same target was lost");
    Check(std::filesystem::weakly_canonical(fixture).parent_path()==expectedParent,"Fixture cleanup escaped its dedicated directory");
    std::filesystem::remove_all(fixture);

    Xbyak::CodeGenerator caller;
    Xbyak::Label resume;
    const std::uintptr_t root=0x11223344,menu=0x55667788,sentinel=0x10203040;
    caller.push(caller.rdi);
    caller.sub(caller.rsp,0x40);
    caller.mov(caller.qword[caller.rsp+0x20],static_cast<std::uint32_t>(sentinel));
    caller.mov(caller.rdi,menu); caller.mov(caller.rcx,root);
    caller.mov(caller.eax,0x3fa00000); caller.movd(caller.xmm1,caller.eax);
    caller.mov(caller.r8d,2); caller.mov(caller.r9,0xdeadbeef);
    caller.mov(caller.rax,reinterpret_cast<std::uintptr_t>(&bridge)); caller.jmp(caller.ptr[caller.rax]);
    caller.L(resume);
    caller.mov(caller.rdx,caller.qword[caller.rsp+0x20]);
    caller.cmp(caller.rdx,static_cast<std::uint32_t>(sentinel));
    Xbyak::Label intact;
    caller.je(intact); caller.xor_(caller.eax,caller.eax); caller.L(intact);
    caller.add(caller.rsp,0x40); caller.pop(caller.rdi); caller.ret(); caller.ready();
    hooks::CallWithMenu stub{reinterpret_cast<std::uintptr_t>(&Callback),reinterpret_cast<std::uintptr_t>(resume.getAddress())};
    bridge=const_cast<std::uint8_t*>(stub.getCode());
    const auto result=caller.getCode<std::uintptr_t(*)()>()();
    Check(result==0x12345678,"Callback return or engine caller's fifth stack slot corrupted");
    Check(aligned && receivedRoot==reinterpret_cast<void*>(root) && receivedMenu==reinterpret_cast<void*>(menu) &&
        receivedDelta==1.25f && receivedCount==2,"Hook bridge register, float, menu or stack alignment mismatch");
    std::cout<<"InfinityUI policy/native bridge tests passed: "<<checks<<" checks\n";
}
