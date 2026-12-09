#include "GFxArray.h"
#include "GFxDisplayObject.h"
#include "API.h"
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
unsigned checks{}, additions{}, releases{}, sizeQueries{}, elementQueries{};
void Check(bool condition, const char* message)
{
    ++checks;
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
struct Object { int references{1}; };
struct Array : Object { std::vector<RE::GFxValue> values; bool failRead{}; };
struct Value : RE::GFxValue {
    Value(ObjectInterface& context, Object& object, ValueType type = ValueType::kObject)
    {
        _objectInterface = &context;
        _type = type;
        _type.set(ValueType::kManagedBit);
        _value.obj = &object;
    }
};
struct ManagedString : RE::GFxValue {
    const char* narrow{};
    const wchar_t* wide{};
    ManagedString(ObjectInterface& context, const char* text) : narrow(text)
    {
        _objectInterface = &context;
        _type = ValueType::kString;
        _type.set(ValueType::kManagedBit);
        _value.managedString = &narrow;
    }
    ManagedString(ObjectInterface& context, const wchar_t* text) : wide(text)
    {
        _objectInterface = &context;
        _type = ValueType::kStringW;
        _type.set(ValueType::kManagedBit);
        _value.managedWideString = &wide;
    }
};
}

// Replace only the native engine boundary in this test target; the value
// constructors, assignments, destructors and array wrapper are production code.
namespace RE {
void GFxValue::ObjectInterface::ObjectAddRef(GFxValue* value, void* object)
{
    ++additions;
    if (value->IsString() || value->IsStringW()) return;
    ++static_cast<Object*>(object)->references;
}
void GFxValue::ObjectInterface::ObjectRelease(GFxValue* value, void* object)
{
    ++releases;
    if (value->IsString() || value->IsStringW()) return;
    Check(static_cast<Object*>(object)->references > 0, "Reference released twice");
    --static_cast<Object*>(object)->references;
}
std::uint32_t GFxValue::ObjectInterface::GetArraySize(void* object) const
{
    ++sizeQueries;
    return static_cast<std::uint32_t>(static_cast<Array*>(object)->values.size());
}
bool GFxValue::ObjectInterface::GetElement(void* object, std::uint32_t index, GFxValue* output) const
{
    ++elementQueries;
    const auto& array = *static_cast<Array*>(object);
    if (array.failRead || index >= array.values.size()) return false;
    *output = array.values[index];
    return true;
}
}

int main()
{
    RE::GFxValue::ObjectInterface context(nullptr);
    Object first, second;
    {
        Value target(context, first), source(context, second);
        static_cast<RE::GFxValue&>(target) = std::move(static_cast<RE::GFxValue&>(source));
        Check(first.references == 0, "Move assignment leaked the previously managed value");
        Check(second.references == 1 && source.IsUndefined(), "Move failed to transfer ownership");
        static_cast<RE::GFxValue&>(target) = std::move(static_cast<RE::GFxValue&>(target));
        Check(second.references == 1, "Self move released the owned value");
    }
    Check(second.references == 0 && releases == 2, "Moved ownership was not released exactly once");
    Object original;
    {
        Value source(context, original);
        RE::GFxValue copy(source);
        Check(original.references == 2 && additions == 1, "Managed copy did not acquire a reference");
        RE::GFxValue moved(std::move(copy));
        Check(copy.IsUndefined() && original.references == 2, "Move constructor changed reference count");
        moved = 7.0;
        Check(original.references == 1 && moved.GetNumber() == 7.0, "Replacing a managed value did not release it");
        source = source;
        Check(original.references == 1, "Self copy changed reference count");
    }
    Check(original.references == 0, "Managed source destructor did not release");
    RE::GFxValue reset(42.0);
    reset.SetUndefined();
    Check(reset == RE::GFxValue{}, "Undefined equality depends on stale payload bits");
    reset = 17.0;
    reset.SetNull();
    Check(reset == RE::GFxValue(nullptr), "Null equality depends on stale payload bits");
    RE::GFxValue convertLeft(42.0), convertRight(7.0);
    convertLeft.SetConvertString();
    convertRight.SetConvertString();
    Check(convertLeft == convertRight && !(convertLeft == RE::GFxValue("text")),
          "String conversion sentinels must compare without reading string payloads");
    convertLeft.SetConvertStringW();
    convertRight.SetConvertStringW();
    Check(convertLeft == convertRight, "Wide conversion sentinel read a stale string payload");
    Check(RE::GFxValue(std::numeric_limits<double>::quiet_NaN()).GetSInt() == 0 &&
          RE::GFxValue((std::numeric_limits<double>::infinity)()).GetSInt() == (std::numeric_limits<std::ptrdiff_t>::max)() &&
          RE::GFxValue(-(std::numeric_limits<double>::infinity)()).GetSInt() == (std::numeric_limits<std::ptrdiff_t>::min)(),
          "Non-finite signed conversions are not bounded");
    Check(RE::GFxValue(std::ldexp(1.0, std::numeric_limits<std::size_t>::digits)).GetUInt() ==
          (std::numeric_limits<std::size_t>::max)() && RE::GFxValue(-2.0).GetUInt() == 0 &&
          RE::GFxValue(2.5).GetUInt() == 3, "Unsigned scaleform conversion overflowed or changed valid rounding");
    Check(!reset.HasMember("member") && !reset.GetMember("member",&reset) && reset.GetArraySize() == 0 &&
          !reset.PushBack(1.0), "Primitive or aliasing access entered the native object interface");
    using Type = RE::GFxValue::ValueType;
    Check(RE::GFxValue(Type::kNumber).GetNumber() == 0.0 && !RE::GFxValue(Type::kBoolean).GetBool(),
          "Zero-initialized primitive values have invalid payloads");
    Check(RE::GFxValue(Type::kObject).IsUndefined() && RE::GFxValue(Type::kManagedBit).IsUndefined(),
          "A native value was constructed without a native object");
    Check(!reset.GetString() && !reset.GetStringW() && reset.GetNumber() == 0.0 && !reset.GetBool(),
          "Primitive getter read an inactive payload");
    RE::GFxValue::DisplayInfo info;
    using Flag = RE::GFxValue::DisplayInfo::Flag;
    const auto initialize = [&](Flag flag, const RE::GMatrix3D* view) {
        info.Initialize(flag, 5.0, 0.0, 0.0, 0.0, 0.0, 0.0, true, 0.0, 0.0, 0.0, 0.0, 0.0, view, nullptr);
    };
    RE::GMatrix3D matrix{};
    initialize(Flag::kViewMatrix3D, &matrix);
    Check(info.GetViewMatrix3D() != nullptr, "Provided view matrix was discarded");
    initialize(Flag::kViewMatrix3D, nullptr);
    Check(!info.GetViewMatrix3D() && !info.GetPerspectiveMatrix3D(), "A missing view matrix was treated as available");
    initialize(Flag::kX, nullptr);
    Check(info.IsFlagSet(Flag::kX) && info.GetX() == 5.0, "Missing matrices disabled a valid 2D value");
    initialize(Flag::kPerspMatrix3D, nullptr);
    Check(!info.GetPerspectiveMatrix3D(), "A missing perspective matrix was treated as available");
    Check(!reset.GetDisplayInfo(&info) && !reset.SetDisplayInfo(info) && !reset.SetText("text") &&
        !reset.SetTextHTML("text"), "Display calls accepted a primitive receiver");
    Check(!reset.CreateEmptyMovieClip(&reset, "clip") && !reset.AttachMovie(&reset, "asset", "clip") &&
        !reset.GotoAndPlay(1u) && !reset.GotoAndStop("label"), "Timeline calls accepted a primitive receiver");
    Object replaced;
    {
        Value target(context, replaced);
        RE::GFxValue number(-2.5);
        static_cast<RE::GFxValue&>(target) = std::move(number);
        Check(replaced.references == 0 && target.IsNumber() && target.GetNumber() == -2.5 && number.IsUndefined(),
              "Move from primitive failed to release/replace a managed destination");
    }
    Check(RE::GFxValue(static_cast<const char*>(nullptr)) == RE::GFxValue(static_cast<const char*>(nullptr)),
          "Null narrow-string equality failed");
    Check(!(RE::GFxValue(static_cast<const char*>(nullptr)) == RE::GFxValue("text")), "Null string equals nonnull string");
    Check(RE::GFxValue(static_cast<const wchar_t*>(nullptr)) == RE::GFxValue(static_cast<const wchar_t*>(nullptr)),
          "Null wide-string equality failed");
    Check(RE::GFxValue(L"same") == RE::GFxValue(L"same"), "Equal wide strings compare unequal");
    ManagedString narrow(context, "same"), wide(context, L"same");
    ManagedString nullNarrow(context, static_cast<const char*>(nullptr));
    ManagedString nullWide(context, static_cast<const wchar_t*>(nullptr));
    Check(nullNarrow == RE::GFxValue(static_cast<const char*>(nullptr)) &&
          nullWide == RE::GFxValue(static_cast<const wchar_t*>(nullptr)), "Managed null strings compare incorrectly");
    Check(narrow == RE::GFxValue("same") && RE::GFxValue("same") == narrow, "Managed and borrowed narrow strings compare unequal");
    Check(wide == RE::GFxValue(L"same") && RE::GFxValue(L"same") == wide, "Managed and borrowed wide strings compare unequal");
    const auto beforeRelease = releases;
    narrow.SetString(narrow.GetString());
    wide.SetStringW(wide.GetStringW());
    Check(releases == beforeRelease && narrow == RE::GFxValue("same") && wide == RE::GFxValue(L"same"),
          "Reassigning the same managed string released its storage");
    Check(!(narrow == RE::GFxValue("different")), "Different strings compare equal");
    Check(context.IsSameContext(&context) && !context.IsSameContext(nullptr), "Null context comparison failed");
    RE::GFxValue::ObjectInterface otherContext(nullptr);
    Object sharedPayload{2};
    {
        Value left(context, sharedPayload), right(otherContext, sharedPayload);
        Check(!(left == right) && !context.IsSameContext(&otherContext), "Object identity leaked across detached movie contexts");
    }
    Object detached;
    {
        Value owner(context, detached, RE::GFxValue::ValueType::kDisplayObject);
        IUI::GFxDisplayObject display(owner);
        const auto position = display.LocalToGlobal();
        Check(display.GetMovieView() == nullptr && position.x == 0 && position.y == 0,
              "Detached movie context did not return a safe position");
        Check(!display.GetDisplayInfo(nullptr) && !display.SetText(nullptr) && !display.SetTextHTML(nullptr) &&
            !display.RE::GFxValue::CreateEmptyMovieClip(&display, "clip") &&
            !display.AttachMovie(&display, "asset", "clip") && !display.GotoAndPlay(static_cast<const char*>(nullptr)),
            "Invalid display argument reached the native engine");
    }
    Check(detached.references == 0, "Detached display reference leaked");
    Array array;
    array.values = {1.0, 2.0, 3.0};
    {
        Value owner(context, array, RE::GFxValue::ValueType::kArray);
        IUI::GFxArray wrapped(owner);
        sizeQueries = elementQueries = 0;
        Check(wrapped.FindElement(3.0) == 2, "Array lookup missed its last element");
        Check(sizeQueries == 1 && elementQueries == 3, "Array lookup repeated the native size query");
        array.failRead = true;
        Check(wrapped.FindElement(RE::GFxValue{}) == -1, "Failed element read falsely matched undefined");
        array.failRead = false;
        Check(wrapped.FindElement(4.0) == -1, "Missing element was found");
        const auto before = elementQueries;
        Check(wrapped.GetElement(99).IsUndefined() && elementQueries == before, "Out-of-range array access reached engine");
        Check(!wrapped.RemoveElements(0, -2), "Invalid signed element count reached the native engine");
    }
    Check(array.references == 0, "Array reference was leaked");
    namespace API = IUI::API;
    API::FinishLoadInstancesMessage done{nullptr, nullptr, 3};
    using Message = SKSE::MessagingInterface::Message;
    Message payload{"InfinityUI", API::FinishLoadInstancesMessage::type, sizeof(done), &done};
    Check(API::TranslateAs<API::FinishLoadInstancesMessage>(&payload) == &done &&
        API::TranslateAs<API::Message>(&payload) == &done, "Valid API payload was rejected");
    payload.sender = "DifferentPlugin";
    Check(!API::TranslateAs<API::FinishLoadInstancesMessage>(&payload), "Foreign SKSE message was accepted");
    payload.sender = nullptr;
    Check(!API::TranslateAs<API::Message>(&payload), "Null sender was accepted");
    payload.sender = "InfinityUI";
    payload.type = 99;
    Check(!API::TranslateAs<API::Message>(&payload), "Unknown InfinityUI message type was accepted");
    payload.type = API::FinishLoadInstancesMessage::type;
    --payload.dataLen;
    Check(!API::TranslateAs<API::FinishLoadInstancesMessage>(&payload), "Truncated InfinityUI message was accepted");
    ++payload.dataLen;
    alignas(API::FinishLoadInstancesMessage) std::byte bytes[sizeof(done) + 1]{};
    payload.data = bytes + 1;
    Check(!API::TranslateAs<API::FinishLoadInstancesMessage>(&payload), "Misaligned InfinityUI message was accepted");
    std::cout << "InfinityUI value/reference/array tests passed: " << checks << " checks\n";
}
