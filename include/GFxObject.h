#pragma once

#include "RE/G/GFxMovieRoot.h"
#include "RE/G/GFxValue.h"

namespace IUI
{
	class GFxObject : public RE::GFxValue
	{
	protected:

		template <typename... Args>
		GFxObject(RE::GFxMovieView* a_movieView, const char* a_className, Args&&... args)
		{
			if (!a_movieView) return;
			std::array<RE::GFxValue, sizeof...(Args)> gfxArgs{ std::forward<Args>(args)... };

			a_movieView->CreateObject(this, a_className, sizeof...(Args) ? &gfxArgs[0] : nullptr, sizeof...(Args));

		}

	public:

		static GFxObject GetFrom(RE::GFxMovieView* a_movieView, const std::string_view& a_pathToObject)
		{
			RE::GFxValue object;
			if (!a_movieView) return object;
			const std::string path(a_pathToObject);
			if (!a_movieView->GetVariable(&object, path.c_str()) || !object.IsObject()) object.SetUndefined();

			return object;
		}

		template <typename... Args>
		GFxObject(RE::GFxMovieView* a_movieView, Args&&... args)
		{
			if (!a_movieView) return;
			std::array<RE::GFxValue, sizeof...(Args)> gfxArgs{ std::forward<Args>(args)... };

			a_movieView->CreateObject(this, nullptr, sizeof...(Args) ? &gfxArgs[0] : nullptr, sizeof...(Args));

		}

		GFxObject(const RE::GFxValue& a_value) : RE::GFxValue(a_value) {}
		GFxObject(RE::GFxValue&& a_value) noexcept : RE::GFxValue(std::move(a_value)) {}

		RE::GFxValue GetMember(const char* a_memberName) const
		{
			RE::GFxValue value;
			RE::GFxValue::GetMember(a_memberName, &value);
			return value;
		}

		RE::GFxMovieView* GetMovieView()
		{
			return _objectInterface ? _objectInterface->GetMovieRoot() : nullptr;
		}

		RE::GFxValue GetMember(const std::string_view& a_memberName) const
		{
			const std::string name(a_memberName);
			return GetMember(name.c_str());
		}

		bool SetMember(const char* a_memberName, const RE::GFxValue& a_value)
		{
			return RE::GFxValue::SetMember(a_memberName, a_value);
		}
	 
		bool SetMember(const std::string_view& a_memberName, const RE::GFxValue& a_value)
		{
			const std::string name(a_memberName);
			return SetMember(name.c_str(), a_value);
		}

		template <typename... Args>
		RE::GFxValue Invoke(const char* a_functionName, Args&&... args)
		{
			RE::GFxValue result;
			Invoke(a_functionName, &result, std::forward<Args>(args)...);
			return result;
		}

		template <typename... Args>
		RE::GFxValue Invoke(const std::string_view& a_functionName, Args&&... args)
		{
			const std::string name(a_functionName);
			return Invoke(name.c_str(), std::forward<Args>(args)...);
		}

		template <typename... Args>
		bool Invoke(const char* a_functionName, RE::GFxValue* a_result, Args&&... args)
		{
			if (!HasObjectData()) return false;
			std::array<RE::GFxValue, sizeof...(Args)> gfxArgs{ std::forward<Args>(args)... };

			return RE::GFxValue::Invoke(a_functionName, a_result,
				sizeof...(Args) ? gfxArgs.data() : nullptr, sizeof...(Args));
		}

		template <typename... Args>
		bool Invoke(const std::string_view& a_functionName, RE::GFxValue* a_result, Args&&... args)
		{
			const std::string name(a_functionName);
			return Invoke(name.c_str(), a_result, std::forward<Args>(args)...);
		}
	};
}
