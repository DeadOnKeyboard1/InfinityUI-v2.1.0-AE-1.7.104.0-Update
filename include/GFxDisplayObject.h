#pragma once

#include "GFxObject.h"
#include "ValuePolicy.h"

#include "RE/G/GFxMovieDataDef.h"
#include "RE/G/GFxSprite.h"
#include "RE/G/GFxSpriteDef.h"

namespace IUI
{
	class GFxDisplayObject : public GFxObject
	{
	public:

		GFxDisplayObject(const RE::GFxValue& a_value)
		: GFxObject{ a_value }
		{}
		GFxDisplayObject(RE::GFxValue&& a_value) noexcept
		: GFxObject{ std::move(a_value) }
		{}

		GFxDisplayObject CreateEmptyMovieClip(const char* a_name, std::int32_t a_depth)
		{
			RE::GFxValue mc;
			if (!RE::GFxValue::CreateEmptyMovieClip(&mc, a_name, a_depth) || !mc.IsDisplayObject()) {
				mc = nullptr;
			}
			return mc;
		}

		GFxDisplayObject CreateEmptyMovieClip(std::string_view a_name, std::int32_t a_depth)
		{
			const std::string name(a_name);
			return CreateEmptyMovieClip(name.c_str(), a_depth);
		}

		std::optional<std::int32_t> GetNextHighestDepth()
		{
			const auto result=Invoke("getNextHighestDepth");
			return result.IsNumber() ? MovieClipDepth(result.GetNumber()) : std::nullopt;
		}

		std::optional<std::int32_t> GetDepth()
		{
			const auto result = Invoke("getDepth");
			return result.IsNumber() ? MovieClipDepth(result.GetNumber(), true) : std::nullopt;
		}

		bool SwapDepths(std::int32_t a_depth)
		{
			return Invoke("swapDepths", static_cast<RE::GFxValue*>(nullptr), a_depth);
		}

		bool SwapDepths(const GFxDisplayObject& a_clip)
		{
			return Invoke("swapDepths", static_cast<RE::GFxValue*>(nullptr), a_clip);
		}

		bool LoadMovie(const char* a_swfRelativePath)
		{
			return a_swfRelativePath &&
				Invoke("loadMovie", static_cast<RE::GFxValue*>(nullptr), a_swfRelativePath);
		}

		bool LoadMovie(std::string_view a_swfRelativePath)
		{
			const std::string path(a_swfRelativePath);
			return LoadMovie(path.c_str());
		}

		bool RemoveMovieClip()
		{
			return Invoke("removeMovieClip", static_cast<RE::GFxValue*>(nullptr));
		}

		bool UnloadMovie()
		{
			return Invoke("unloadMovie", static_cast<RE::GFxValue*>(nullptr));
		}

		RE::GFxMovieDefImpl* GetMovieDefinition() const
		{
			const auto* character = GetAttachedCharacter();
			return character ? character->GetResourceMovieDef() : nullptr;
		}

		bool IsAttached() const { return GetAttachedCharacter() != nullptr; }

		std::pair<RE::GFxMovieDefImpl*, RE::GFxSpriteDef*> GetDefs() const
		{
			const auto* character = GetAttachedCharacter();
			if (!character) return {nullptr,nullptr};
			auto movieDef = character->GetResourceMovieDef();
			if (auto* definition = character->GetCharacterDef();
				definition && definition->GetResourceType() == RE::GFxResource::ResourceType::kSpriteDef) {
				return {movieDef, static_cast<RE::GFxSpriteDef*>(definition)};
			}
			if (!movieDef || !movieDef->bindData || !movieDef->bindData->dataDef || !movieDef->bindData->dataDef->loadTaskData)
				return {movieDef,nullptr};

			RE::GFxMovieDataDef::LoadTaskData::ResourceHash& movieResourceSources = movieDef->bindData->dataDef->loadTaskData->resources;

			auto resourceSourceIt = movieResourceSources.Find(character->resourceID);

			if (resourceSourceIt != movieResourceSources.end() && resourceSourceIt->second.type == RE::GFxResourceSource::kNormal)
			{
				RE::GFxResource* resource = resourceSourceIt->second.data.resource;

				if (resource && resource->GetResourceType() == RE::GFxResource::ResourceType::kSpriteDef)
				{
					auto spriteDef = static_cast<RE::GFxSpriteDef*>(resource);

					return { movieDef, spriteDef };
				}
			}

			return { movieDef, nullptr };
		}

		RE::GPointF LocalToGlobal()
		{
			const auto view = GetMovieView();
			if (!IsDisplayObject() || !view) return {};
			GFxObject pt(view);
			if (!pt.IsObject() || !pt.SetMember("x", 0.0) || !pt.SetMember("y", 0.0) ||
				!Invoke("localToGlobal", static_cast<RE::GFxValue*>(nullptr), pt)) return {};
			const auto x = pt.GetMember("x");
			const auto y = pt.GetMember("y");
			if (!x.IsNumber() || !y.IsNumber()) return {};
			const double px = x.GetNumber();
			const double py = y.GetNumber();
			constexpr auto maximum = (std::numeric_limits<float>::max)();
			if (!std::isfinite(px) || !std::isfinite(py) || std::abs(px) > maximum || std::abs(py) > maximum) return {};

			return { static_cast<float>(px), static_cast<float>(py) };
		}

	private:
		const RE::GFxCharacter* GetAttachedCharacter() const
		{
			if (!IsDisplayObject() || !HasObjectData()) return nullptr;
			const auto* character = static_cast<const RE::GFxCharacterHandle*>(_value.obj)->character;
			return character && !(character->flags & (RE::GFxCharacter::kUnloaded | RE::GFxCharacter::kUnloading)) ?
				character : nullptr;
		}
	};
}
