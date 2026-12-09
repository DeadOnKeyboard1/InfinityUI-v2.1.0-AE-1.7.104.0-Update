#include "RE/G/GFxValue.h"

namespace RE
{
	GFxValue::DisplayInfo::DisplayInfo() :
		_x(0.0),
		_y(0.0),
		_rotation(0.0),
		_xScale(0.0),
		_yScale(0.0),
		_alpha(0.0),
		_visible(false),
		_pad31(0),
		_pad32(0),
		_pad34(0),
		_z(0.0),
		_xRotation(0.0),
		_yRotation(0.0),
		_zScale(0.0),
		_fov(0.0),
		_viewMatrix3D(),
		_perspMatrix3D(),
		_flags(Flag::kNone),
		_padD2(0),
		_padD4(0)
	{}

	GFxValue::DisplayInfo::DisplayInfo(double a_x, double a_y) :
		_x(a_x),
		_y(a_y),
		_rotation(0.0),
		_xScale(0.0),
		_yScale(0.0),
		_alpha(0.0),
		_visible(false),
		_pad31(0),
		_pad32(0),
		_pad34(0),
		_z(0.0),
		_xRotation(0.0),
		_yRotation(0.0),
		_zScale(0.0),
		_fov(0.0),
		_viewMatrix3D(),
		_perspMatrix3D(),
		_flags(Flag::kX, Flag::kY),
		_padD2(0),
		_padD4(0)
	{}

	GFxValue::DisplayInfo::DisplayInfo(double a_rotation) :
		_x(0.0),
		_y(0.0),
		_rotation(a_rotation),
		_xScale(0.0),
		_yScale(0.0),
		_alpha(0.0),
		_visible(false),
		_pad31(0),
		_pad32(0),
		_pad34(0),
		_z(0.0),
		_xRotation(0.0),
		_yRotation(0.0),
		_zScale(0.0),
		_fov(0.0),
		_viewMatrix3D(),
		_perspMatrix3D(),
		_flags(Flag::kRotation),
		_padD2(0),
		_padD4(0)
	{}

	GFxValue::DisplayInfo::DisplayInfo(bool a_visible) :
		_x(0.0),
		_y(0.0),
		_rotation(0.0),
		_xScale(0.0),
		_yScale(0.0),
		_alpha(0.0),
		_visible(a_visible),
		_pad31(0),
		_pad32(0),
		_pad34(0),
		_z(0.0),
		_xRotation(0.0),
		_yRotation(0.0),
		_zScale(0.0),
		_fov(0.0),
		_viewMatrix3D(),
		_perspMatrix3D(),
		_flags(Flag::kVisible),
		_padD2(0),
		_padD4(0)
	{}

	void GFxValue::DisplayInfo::Clear()
	{
		_flags = Flag::kNone;
	}

	double GFxValue::DisplayInfo::GetAlpha() const
	{
		return _alpha;
	}

	double GFxValue::DisplayInfo::GetFOV() const
	{
		return _fov;
	}

	double GFxValue::DisplayInfo::GetRotation() const
	{
		return _rotation;
	}

	bool GFxValue::DisplayInfo::GetVisible() const
	{
		return _visible;
	}

	const GMatrix3D* GFxValue::DisplayInfo::GetPerspectiveMatrix3D() const
	{
		return IsFlagSet(Flag::kPerspMatrix3D) ? &_perspMatrix3D : nullptr;
	}

	const GMatrix3D* GFxValue::DisplayInfo::GetViewMatrix3D() const
	{
		return IsFlagSet(Flag::kViewMatrix3D) ? &_viewMatrix3D : nullptr;
	}

	double GFxValue::DisplayInfo::GetX() const
	{
		return _x;
	}

	double GFxValue::DisplayInfo::GetY() const
	{
		return _y;
	}

	double GFxValue::DisplayInfo::GetZ() const
	{
		return _z;
	}

	double GFxValue::DisplayInfo::GetXRotation() const
	{
		return _xRotation;
	}

	double GFxValue::DisplayInfo::GetYRotation() const
	{
		return _yRotation;
	}

	double GFxValue::DisplayInfo::GetXScale() const
	{
		return _xScale;
	}

	double GFxValue::DisplayInfo::GetYScale() const
	{
		return _yScale;
	}

	double GFxValue::DisplayInfo::GetZScale() const
	{
		return _zScale;
	}

	bool GFxValue::DisplayInfo::IsFlagSet(Flag a_flag) const
	{
		return _flags.all(a_flag);
	}

	void GFxValue::DisplayInfo::Initialize(Flag a_varsSet, double a_x, double a_y, double a_rotation, double a_xScale, double a_yScale, double a_alpha, bool a_visible, double a_z, double a_xRotation, double a_yRotation, double a_zScale, double a_fov, const GMatrix3D* a_viewM, const GMatrix3D* a_perspM)
	{
		_flags = a_varsSet;
		_x = a_x;
		_y = a_y;
		_rotation = a_rotation;
		_xScale = a_xScale;
		_yScale = a_yScale;
		_alpha = a_alpha;
		_visible = a_visible;
		_z = a_z;
		_xRotation = a_xRotation;
		_yRotation = a_yRotation;
		_zScale = a_zScale;
		_fov = a_fov;
		if (a_viewM) _viewMatrix3D = *a_viewM;
		else ClearFlags(Flag::kViewMatrix3D);
		if (a_perspM) _perspMatrix3D = *a_perspM;
		else ClearFlags(Flag::kPerspMatrix3D);
	}

	void GFxValue::DisplayInfo::SetVisible(bool a_visible)
	{
		_flags.set(Flag::kVisible);
		_visible = a_visible;
	}

	void GFxValue::DisplayInfo::SetPerspectiveMatrix3D(const GMatrix3D* a_mat)
	{
		if (a_mat) {
			_flags.set(Flag::kPerspMatrix3D);
			_perspMatrix3D = *a_mat;
		} else {
			ClearFlags(Flag::kPerspMatrix3D);
		}
	}

	void GFxValue::DisplayInfo::Set(double a_x, double a_y, double a_rotation, double a_xScale, double a_yScale, double a_alpha, bool a_visible)
	{
		_flags.set(Flag::kX, Flag::kY, Flag::kRotation, Flag::kXScale, Flag::kYScale, Flag::kAlpha, Flag::kVisible);
		_x = a_x;
		_y = a_y;
		_rotation = a_rotation;
		_xScale = a_xScale;
		_yScale = a_yScale;
		_alpha = a_alpha;
		_visible = a_visible;
	}

	void GFxValue::DisplayInfo::Set(double a_x, double a_y, double a_rotation, double a_xScale, double a_yScale, double a_alpha, bool a_visible, double a_z, double a_xRotation, double a_yRotation, double a_zScale)
	{
		_flags.set(Flag::kX, Flag::kY, Flag::kRotation, Flag::kXScale, Flag::kYScale, Flag::kAlpha, Flag::kVisible, Flag::kZ, Flag::kXRotation, Flag::kYRotation, Flag::kZScale);
		_x = a_x;
		_y = a_y;
		_rotation = a_rotation;
		_xScale = a_xScale;
		_yScale = a_yScale;
		_alpha = a_alpha;
		_visible = a_visible;
		_z = a_z;
		_xRotation = a_xRotation;
		_yRotation = a_yRotation;
		_zScale = a_zScale;
	}

	void GFxValue::DisplayInfo::SetViewMatrix3D(const GMatrix3D* a_mat)
	{
		if (a_mat) {
			_flags.set(Flag::kViewMatrix3D);
			_viewMatrix3D = *a_mat;
		} else {
			ClearFlags(Flag::kViewMatrix3D);
		}
	}

	void GFxValue::DisplayInfo::SetAlpha(double a_alpha)
	{
		_flags.set(Flag::kAlpha);
		_alpha = a_alpha;
	}

	void GFxValue::DisplayInfo::SetFOV(double a_fov)
	{
		_flags.set(Flag::kFOV);
		_fov = a_fov;
	}

	void GFxValue::DisplayInfo::SetPosition(double a_x, double a_y)
	{
		_flags.set(Flag::kX, Flag::kY);
		_x = a_x;
		_y = a_y;
	}

	void GFxValue::DisplayInfo::SetRotation(double a_degrees)
	{
		_flags.set(Flag::kRotation);
		_rotation = a_degrees;
	}

	void GFxValue::DisplayInfo::SetScale(double a_xScale, double a_yScale)
	{
		_flags.set(Flag::kXScale, Flag::kYScale);
		_xScale = a_xScale;
		_yScale = a_yScale;
	}

	void GFxValue::DisplayInfo::SetX(double a_x)
	{
		_flags.set(Flag::kX);
		_x = a_x;
	}

	void GFxValue::DisplayInfo::SetXRotation(double a_degrees)
	{
		_flags.set(Flag::kXRotation);
		_xRotation = a_degrees;
	}

	void GFxValue::DisplayInfo::SetXScale(double a_xScale)
	{
		_flags.set(Flag::kXScale);
		_xScale = a_xScale;
	}

	void GFxValue::DisplayInfo::SetY(double a_y)
	{
		_flags.set(Flag::kY);
		_y = a_y;
	}

	void GFxValue::DisplayInfo::SetYRotation(double a_degrees)
	{
		_flags.set(Flag::kYRotation);
		_yRotation = a_degrees;
	}

	void GFxValue::DisplayInfo::SetYScale(double a_yScale)
	{
		_flags.set(Flag::kYScale);
		_yScale = a_yScale;
	}

	void GFxValue::DisplayInfo::SetZ(double a_z)
	{
		_flags.set(Flag::kZ);
		_z = a_z;
	}

	void GFxValue::DisplayInfo::SetZScale(double a_zScale)
	{
		_flags.set(Flag::kZScale);
		_zScale = a_zScale;
	}

	void GFxValue::DisplayInfo::SetFlags(Flag a_flags)
	{
		_flags.set(a_flags);
	}

	void GFxValue::DisplayInfo::ClearFlags(Flag a_flags)
	{
		_flags.reset(a_flags);
	}

	GFxValue::ObjectInterface::ObjVisitor::~ObjVisitor()
	{}

	GFxValue::ObjectInterface::ArrVisitor::~ArrVisitor()
	{}

	GFxValue::ObjectInterface::ObjectInterface(GFxMovieRoot* a_movieRoot) :
		_movieRoot(a_movieRoot)
	{}

#ifndef INFINITY_VALUE_TESTS
	void GFxValue::ObjectInterface::ObjectAddRef(GFxValue* a_val, void* a_obj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::ObjectAddRef);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80244, 82269) };
		return func(this, a_val, a_obj);
	}

	void GFxValue::ObjectInterface::ObjectRelease(GFxValue* a_val, void* a_obj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::ObjectRelease);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80245, 82270) };
		return func(this, a_val, a_obj);
	}
#endif

	bool GFxValue::ObjectInterface::HasMember(void* a_data, const char* a_name, bool a_isDObj) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::HasMember);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80231, 82254) };
		return func(this, a_data, a_name, a_isDObj);
	}

	bool GFxValue::ObjectInterface::GetMember(void* a_data, const char* a_name, GFxValue* a_val, bool a_isDObj) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::GetMember);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80222, 82245) };
		return func(this, a_data, a_name, a_val, a_isDObj);
	}

	bool GFxValue::ObjectInterface::SetMember(void* a_data, const char* a_name, const GFxValue& a_value, bool a_isDObj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::SetMember);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80268, 82292) };
		return func(this, a_data, a_name, a_value, a_isDObj);
	}

	bool GFxValue::ObjectInterface::Invoke(void* a_data, GFxValue* a_result, const char* a_name, const GFxValue* a_args, UPInt a_numArgs, bool isDObj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::Invoke);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80233, 82256) };
		return func(this, a_data, a_result, a_name, a_args, a_numArgs, isDObj);
	}

	bool GFxValue::ObjectInterface::DeleteMember(void* a_data, const char* a_name, bool a_isDObj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::DeleteMember);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80207, 82230) };
		return func(this, a_data, a_name, a_isDObj);
	}

	void GFxValue::ObjectInterface::VisitMembers(void* a_data, ObjVisitor* a_visitor, bool a_isDObj) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::VisitMembers);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80279, 82302) };
		return func(this, a_data, a_visitor, a_isDObj);
	}

#ifndef INFINITY_VALUE_TESTS
	std::uint32_t GFxValue::ObjectInterface::GetArraySize(void* a_data) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::GetArraySize);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80214, 82237) };
		return func(this, a_data);
	}
#endif

	bool GFxValue::ObjectInterface::SetArraySize(void* a_data, std::uint32_t a_size)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::SetArraySize);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80261, 82285) };
		return func(this, a_data, a_size);
	}

#ifndef INFINITY_VALUE_TESTS
	bool GFxValue::ObjectInterface::GetElement(void* a_data, std::uint32_t a_idx, GFxValue* a_val) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::GetElement);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80218, 82241) };
		return func(this, a_data, a_idx, a_val);
	}
#endif

	bool GFxValue::ObjectInterface::SetElement(void* a_data, std::uint32_t a_idx, const GFxValue& a_val)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::SetElement);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80265, 82289) };
		return func(this, a_data, a_idx, a_val);
	}

	void GFxValue::ObjectInterface::VisitElements(void* a_data, ArrVisitor* a_visitor, std::uint32_t a_idx, std::int32_t a_count) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::VisitElements);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80278, 82301) };
		return func(this, a_data, a_visitor, a_idx, a_count);
	}

	bool GFxValue::ObjectInterface::PushBack(void* a_data, const GFxValue& a_value)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::PushBack);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80248, 82273) };
		return func(this, a_data, a_value);
	}

	bool GFxValue::ObjectInterface::RemoveElements(void* a_data, std::uint32_t a_idx, std::int32_t a_count)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::RemoveElements);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80252, 82280) };
		return func(this, a_data, a_idx, a_count);
	}

	bool GFxValue::ObjectInterface::GetDisplayInfo(void* a_data, DisplayInfo* a_info) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::GetDisplayInfo);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80216, 82239) };
		return func(this, a_data, a_info);
	}

	bool GFxValue::ObjectInterface::SetDisplayInfo(void* a_data, const DisplayInfo& a_info)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::SetDisplayInfo);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80263, 82287) };
		return func(this, a_data, a_info);
	}

	bool GFxValue::ObjectInterface::SetText(void* a_data, const char* a_text, bool a_isHTML)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::SetText);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80270, 82293) };
		return func(this, a_data, a_text, a_isHTML);
	}

	bool GFxValue::ObjectInterface::CreateEmptyMovieClip(void* a_data, GFxValue* a_movieClip, const char* a_instanceName, std::int32_t a_depth)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::CreateEmptyMovieClip);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80201, 82224) };
		return func(this, a_data, a_movieClip, a_instanceName, a_depth);
	}

	bool GFxValue::ObjectInterface::AttachMovie(void* a_data, GFxValue* a_movieClip, const char* a_symbolName, const char* a_instanceName, std::int32_t a_depth, const GFxValue* a_initObj)
	{
		using func_t = decltype(&GFxValue::ObjectInterface::AttachMovie);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80197, 82219) };
		return func(this, a_data, a_movieClip, a_symbolName, a_instanceName, a_depth, a_initObj);
	}

	bool GFxValue::ObjectInterface::GotoAndPlay(void* a_data, const char* a_frame, bool a_stop)
	{
		using func_t = bool (ObjectInterface::*)(void*, const char*, bool);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80230, 82253) };
		return func(this, a_data, a_frame, a_stop);
	}

	bool GFxValue::ObjectInterface::GotoAndPlay(void* a_data, std::uint32_t a_frame, bool a_stop)
	{
		using func_t = bool (ObjectInterface::*)(void*, std::uint32_t, bool);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80229, 82252) };
		return func(this, a_data, a_frame, a_stop);
	}

	bool GFxValue::ObjectInterface::IsSameContext(const ObjectInterface* a_rhs) const
	{
		return this == a_rhs || (_movieRoot && a_rhs && _movieRoot == a_rhs->_movieRoot);
	}

	void GFxValue::ObjectInterface::ToString(GString* a_pstr, const GFxValue& a_thisVal) const
	{
		using func_t = decltype(&GFxValue::ObjectInterface::ToString);
		static REL::Relocation<func_t> func{ RELOCATION_ID(80275, 82298) };
		return func(this, a_pstr, a_thisVal);
	}

	GFxValue::GFxValue() :
		_objectInterface(nullptr),
		_type(ValueType::kUndefined),
		_pad0C(0),
		_value()
	{}

	GFxValue::GFxValue(ValueType a_type) : GFxValue()
	{
		switch (a_type) {
		case ValueType::kBoolean: SetBoolean(false); break;
		case ValueType::kNumber: SetNumber(0.0); break;
		case ValueType::kString: SetString(static_cast<const char*>(nullptr)); break;
		case ValueType::kStringW: SetStringW(static_cast<const wchar_t*>(nullptr)); break;
		case ValueType::kNull:
		case ValueType::kConvertBoolean:
		case ValueType::kConvertNumber:
		case ValueType::kConvertString:
		case ValueType::kConvertStringW:
			_type = a_type;
			break;
		default: break;
		}
	}

	GFxValue::GFxValue([[maybe_unused]] std::nullptr_t) :
		_objectInterface(nullptr),
		_type(ValueType::kNull),
		_pad0C(0),
		_value()
	{
		SetNull();
	}

	GFxValue::GFxValue(double a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kNumber),
		_pad0C(0),
		_value()
	{
		_value.number = a_rhs;
	}

	GFxValue::GFxValue(bool a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kBoolean),
		_pad0C(0),
		_value()
	{
		_value.boolean = a_rhs;
	}

	GFxValue::GFxValue(const char* a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kString),
		_pad0C(0),
		_value()
	{
		_value.string = a_rhs;
	}

	GFxValue::GFxValue(std::string_view a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kString),
		_pad0C(0),
		_value()
	{
		_value.string = a_rhs.data();
	}

	GFxValue::GFxValue(const wchar_t* a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kStringW),
		_pad0C(0),
		_value()
	{
		_value.wideString = a_rhs;
	}

	GFxValue::GFxValue(std::wstring_view a_rhs) :
		_objectInterface(nullptr),
		_type(ValueType::kStringW),
		_pad0C(0),
		_value()
	{
		_value.wideString = a_rhs.data();
	}

	GFxValue::GFxValue(const GFxValue& a_rhs) :
		_objectInterface(nullptr),
		_type(a_rhs._type),
		_pad0C(0),
		_value()
	{
		_value = a_rhs._value;
		if (a_rhs.IsManagedValue()) {
			AcquireManagedValue(a_rhs);
		}
	}

	GFxValue::GFxValue(GFxValue&& a_rhs) noexcept :
		_objectInterface(std::exchange(a_rhs._objectInterface, nullptr)),
		_type(std::exchange(a_rhs._type, ValueType::kUndefined)),
		_pad0C(0),
		_value(std::exchange(a_rhs._value, ValueUnion{}))
	{}

	GFxValue::~GFxValue()
	{
		if (IsManagedValue()) {
			ReleaseManagedValue();
		}
	}

	GFxValue& GFxValue::operator=([[maybe_unused]] std::nullptr_t)
	{
		SetNull();
		return *this;
	}

	GFxValue& GFxValue::operator=(double a_rhs)
	{
		SetNumber(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(bool a_rhs)
	{
		SetBoolean(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(const char* a_rhs)
	{
		SetString(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(std::string_view a_rhs)
	{
		SetString(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(const wchar_t* a_rhs)
	{
		SetStringW(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(std::wstring_view a_rhs)
	{
		SetStringW(a_rhs);
		return *this;
	}

	GFxValue& GFxValue::operator=(const GFxValue& a_rhs)
	{
		if (this != std::addressof(a_rhs)) {
			if (IsManagedValue()) {
				ReleaseManagedValue();
			}

			_type = a_rhs._type;
			_value = a_rhs._value;

			if (a_rhs.IsManagedValue()) {
				AcquireManagedValue(a_rhs);
			} else {
				_objectInterface = nullptr;
			}
		}
		return *this;
	}

	GFxValue& GFxValue::operator=(GFxValue&& a_rhs) noexcept
	{
		if (this != std::addressof(a_rhs)) {
			if (IsManagedValue()) {
				ReleaseManagedValue();
			}
			_objectInterface = std::exchange(a_rhs._objectInterface, nullptr);
			_type = std::exchange(a_rhs._type, ValueType::kUndefined);
			_value = std::exchange(a_rhs._value, ValueUnion{});
		}
		return *this;
	}

	bool GFxValue::operator==(const GFxValue& a_rhs) const
	{
		const auto type = GetType();
		if (type != a_rhs.GetType()) return false;
		switch (type) {
		case ValueType::kUndefined:
		case ValueType::kNull:
		case ValueType::kConvertBoolean:
		case ValueType::kConvertNumber:
		case ValueType::kConvertString:
		case ValueType::kConvertStringW:
			return true;
		case ValueType::kBoolean:
			return _value.boolean == a_rhs._value.boolean;
		case ValueType::kNumber:
			return _value.number == a_rhs._value.number;
		case ValueType::kString: {
			const auto lhs = GetString();
			const auto rhs = a_rhs.GetString();
			return lhs == rhs || (lhs && rhs && std::strcmp(lhs, rhs) == 0);
		}
		case ValueType::kStringW: {
			const auto lhs = GetStringW();
			const auto rhs = a_rhs.GetStringW();
			return lhs == rhs || (lhs && rhs && std::wcscmp(lhs, rhs) == 0);
		}
		case ValueType::kObject:
		case ValueType::kArray:
		case ValueType::kDisplayObject:
			return _value.obj == a_rhs._value.obj &&
				(_objectInterface == a_rhs._objectInterface ||
					(_objectInterface && _objectInterface->IsSameContext(a_rhs._objectInterface)));
		default:
			return false;
		}
	}

	GString GFxValue::ToString() const
	{
		using func_t = GString* (GFxValue::*)(GString*) const;
		static REL::Relocation<func_t> func{ REL::VariantID{ 80274, 82297, 0xF29AB0 } };

		GString retVal;
		func(this, &retVal);
		return retVal;
	}

	GFxValue::ValueType GFxValue::GetType() const
	{
		return *(_type & ValueType::kTypeMask);
	}

	bool GFxValue::IsUndefined() const
	{
		return GetType() == ValueType::kUndefined;
	}

	bool GFxValue::IsNull() const
	{
		return GetType() == ValueType::kNull;
	}

	bool GFxValue::IsBool() const
	{
		return GetType() == ValueType::kBoolean;
	}

	bool GFxValue::IsNumber() const
	{
		return GetType() == ValueType::kNumber;
	}

	bool GFxValue::IsString() const
	{
		return GetType() == ValueType::kString;
	}

	bool GFxValue::IsStringW() const
	{
		return GetType() == ValueType::kStringW;
	}

	bool GFxValue::IsObject() const
	{
		switch (GetType()) {
		case ValueType::kObject:
		case ValueType::kArray:
		case ValueType::kDisplayObject:
			return true;
		default:
			return false;
		}
	}

	bool GFxValue::IsArray() const
	{
		return GetType() == ValueType::kArray;
	}

	bool GFxValue::IsDisplayObject() const
	{
		return GetType() == ValueType::kDisplayObject;
	}

	bool GFxValue::GetBool() const
	{
		return IsBool() && _value.boolean;
	}

	double GFxValue::GetNumber() const
	{
		return IsNumber() ? _value.number : 0.0;
	}

	namespace
	{
		template <class Int>
		Int RoundInteger(double value)
		{
			if (std::isnan(value)) return 0;
			const auto rounded = std::round(value);
			const auto minimum = (std::numeric_limits<Int>::min)();
			if (rounded <= static_cast<double>(minimum)) return minimum;
			if (rounded >= std::ldexp(1.0, std::numeric_limits<Int>::digits)) {
				return (std::numeric_limits<Int>::max)();
			}
			return static_cast<Int>(rounded);
		}
	}

	std::ptrdiff_t GFxValue::GetSInt() const
	{
		return RoundInteger<std::ptrdiff_t>(GetNumber());
	}

	std::size_t GFxValue::GetUInt() const
	{
		return RoundInteger<std::size_t>(GetNumber());
	}

	const char* GFxValue::GetString() const
	{
		if (!IsString()) return nullptr;
		if (!IsManagedValue()) return _value.string;
		return _value.managedString ? *_value.managedString : nullptr;
	}

	const wchar_t* GFxValue::GetStringW() const
	{
		if (!IsStringW()) return nullptr;
		if (!IsManagedValue()) return _value.wideString;
		return _value.managedWideString ? *_value.managedWideString : nullptr;
	}

	void GFxValue::SetUndefined()
	{
		ChangeType(ValueType::kUndefined);
	}

	void GFxValue::SetNull()
	{
		ChangeType(ValueType::kNull);
	}

	void GFxValue::SetBoolean(bool a_val)
	{
		ChangeType(ValueType::kBoolean);
		_value.boolean = a_val;
	}

	void GFxValue::SetNumber(double a_val)
	{
		ChangeType(ValueType::kNumber);
		_value.number = a_val;
	}

	void GFxValue::SetString(const char* a_str)
	{
		if (IsManagedValue() && IsString() && a_str == GetString()) return;
		ChangeType(ValueType::kString);
		_value.string = a_str;
	}

	void GFxValue::SetString(std::string_view a_str)
	{
		SetString(a_str.data());
	}

	void GFxValue::SetStringW(const wchar_t* a_str)
	{
		if (IsManagedValue() && IsStringW() && a_str == GetStringW()) return;
		ChangeType(ValueType::kStringW);
		_value.wideString = a_str;
	}

	void GFxValue::SetStringW(std::wstring_view a_str)
	{
		SetStringW(a_str.data());
	}

	void GFxValue::SetConvertBoolean()
	{
		ChangeType(ValueType::kConvertBoolean);
	}

	void GFxValue::SetConvertNumber()
	{
		ChangeType(ValueType::kConvertNumber);
	}

	void GFxValue::SetConvertString()
	{
		ChangeType(ValueType::kConvertString);
	}

	void GFxValue::SetConvertStringW()
	{
		ChangeType(ValueType::kConvertStringW);
	}

	bool GFxValue::HasMember(const char* a_name) const
	{
		return a_name && HasObjectData() && _objectInterface->HasMember(_value.obj, a_name, IsDisplayObject());
	}

	bool GFxValue::GetMember(const char* a_name, GFxValue* a_val) const
	{
		return a_name && a_val && a_val != this && HasObjectData() &&
			_objectInterface->GetMember(_value.obj, a_name, a_val, IsDisplayObject());
	}

	bool GFxValue::SetMember(const char* a_name, const GFxValue& a_val)
	{
		return a_name && HasObjectData() && _objectInterface->SetMember(_value.obj, a_name, a_val, IsDisplayObject());
	}

	bool GFxValue::Invoke(const char* a_name, GFxValue* a_result, const GFxValue* a_args, UPInt a_numArgs)
	{
		return a_name && (!a_numArgs || a_args) && a_result != this && HasObjectData() &&
			_objectInterface->Invoke(_value.obj, a_result, a_name, a_args, a_numArgs, IsDisplayObject());
	}

	bool GFxValue::Invoke(const char* a_name, GFxValue* a_result)
	{
		return Invoke(a_name, a_result, nullptr, 0);
	}

	void GFxValue::VisitMembers(ObjectVisitor* a_visitor) const
	{
		if (a_visitor && HasObjectData()) _objectInterface->VisitMembers(_value.obj, a_visitor, IsDisplayObject());
	}

	bool GFxValue::DeleteMember(const char* a_name)
	{
		return a_name && HasObjectData() && _objectInterface->DeleteMember(_value.obj, a_name, IsDisplayObject());
	}

	std::uint32_t GFxValue::GetArraySize() const
	{
		return IsArray() && HasObjectData() ? _objectInterface->GetArraySize(_value.obj) : 0;
	}

	bool GFxValue::SetArraySize(std::uint32_t a_size)
	{
		return IsArray() && HasObjectData() && _objectInterface->SetArraySize(_value.obj, a_size);
	}

	bool GFxValue::GetElement(std::uint32_t a_idx, GFxValue* a_val) const
	{
		return a_val && a_val != this && IsArray() && HasObjectData() &&
			_objectInterface->GetElement(_value.obj, a_idx, a_val);
	}

	bool GFxValue::SetElement(std::uint32_t a_idx, const GFxValue& a_val)
	{
		return IsArray() && HasObjectData() && _objectInterface->SetElement(_value.obj, a_idx, a_val);
	}

	void GFxValue::VisitElements(ArrayVisitor* a_visitor, std::uint32_t a_idx, std::int32_t a_count) const
	{
		if (a_visitor && (a_count == -1 || a_count > 0) && IsArray() && HasObjectData())
			_objectInterface->VisitElements(_value.obj, a_visitor, a_idx, a_count);
	}

	void GFxValue::VisitElements(ArrayVisitor* a_visitor) const
	{
		VisitElements(a_visitor, 0);
	}

	bool GFxValue::PushBack(const GFxValue& a_val)
	{
		return IsArray() && HasObjectData() && _objectInterface->PushBack(_value.obj, a_val);
	}

	bool GFxValue::RemoveElements(std::uint32_t a_idx, std::int32_t a_count)
	{
		return a_count >= -1 && IsArray() && HasObjectData() &&
			_objectInterface->RemoveElements(_value.obj, a_idx, a_count);
	}

	bool GFxValue::RemoveElement(std::uint32_t a_idx)
	{
		return RemoveElements(a_idx, 1);
	}

	bool GFxValue::ClearElements()
	{
		return RemoveElements(0);
	}

	bool GFxValue::GetDisplayInfo(DisplayInfo* a_info) const
	{
		return a_info && IsDisplayObject() && HasObjectData() && _objectInterface->GetDisplayInfo(_value.obj, a_info);
	}

	bool GFxValue::SetDisplayInfo(const DisplayInfo& a_info)
	{
		return IsDisplayObject() && HasObjectData() && _objectInterface->SetDisplayInfo(_value.obj, a_info);
	}

	bool GFxValue::SetText(const char* a_text)
	{
		return a_text && IsDisplayObject() && HasObjectData() && _objectInterface->SetText(_value.obj, a_text, false);
	}

	bool GFxValue::SetTextHTML(const char* a_html)
	{
		return a_html && IsDisplayObject() && HasObjectData() && _objectInterface->SetText(_value.obj, a_html, true);
	}

	bool GFxValue::CreateEmptyMovieClip(GFxValue* a_movieClip, const char* a_instanceName, std::int32_t a_depth)
	{
		return a_movieClip && a_movieClip != this && a_instanceName && *a_instanceName &&
			IsDisplayObject() && HasObjectData() &&
			_objectInterface->CreateEmptyMovieClip(_value.obj, a_movieClip, a_instanceName, a_depth);
	}

	bool GFxValue::AttachMovie(GFxValue* a_movieClip, const char* a_symbolName, const char* a_instanceName, std::int32_t a_depth, const GFxValue* a_initObj)
	{
		return a_movieClip && a_movieClip != this && a_movieClip != a_initObj &&
			a_symbolName && *a_symbolName && a_instanceName && *a_instanceName &&
			IsDisplayObject() && HasObjectData() &&
			_objectInterface->AttachMovie(_value.obj, a_movieClip, a_symbolName, a_instanceName, a_depth, a_initObj);
	}

	bool GFxValue::GotoAndPlay(const char* a_frame)
	{
		return a_frame && IsDisplayObject() && HasObjectData() && _objectInterface->GotoAndPlay(_value.obj, a_frame, false);
	}

	bool GFxValue::GotoAndStop(const char* a_frame)
	{
		return a_frame && IsDisplayObject() && HasObjectData() && _objectInterface->GotoAndPlay(_value.obj, a_frame, true);
	}

	bool GFxValue::GotoAndPlay(std::uint32_t a_frame)
	{
		return IsDisplayObject() && HasObjectData() && _objectInterface->GotoAndPlay(_value.obj, a_frame, false);
	}

	bool GFxValue::GotoAndStop(std::uint32_t a_frame)
	{
		return IsDisplayObject() && HasObjectData() && _objectInterface->GotoAndPlay(_value.obj, a_frame, true);
	}

	bool GFxValue::IsManagedValue() const
	{
		return _type.all(ValueType::kManagedBit);
	}

	void GFxValue::AcquireManagedValue(const GFxValue& a_rhs)
	{
		if (!a_rhs._value.obj || !a_rhs._objectInterface) {
			_type = ValueType::kUndefined;
			_value = ValueUnion{};
			return;
		}
		_objectInterface = a_rhs._objectInterface;
		_objectInterface->ObjectAddRef(this, _value.obj);
	}

	void GFxValue::ReleaseManagedValue()
	{
		if (_value.obj && _objectInterface) _objectInterface->ObjectRelease(this, _value.obj);
		_objectInterface = nullptr;
	}

	void GFxValue::ChangeType(ValueType a_type)
	{
		if (IsManagedValue()) {
			ReleaseManagedValue();
		}
		_objectInterface = nullptr;
		_type = a_type;
		_value = ValueUnion{};
	}
}
