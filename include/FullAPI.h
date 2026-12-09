#pragma once

#include "API.h"

#undef DispatchMessage

namespace IUI::API
{
	template <typename MessageT> requires valid_message<MessageT>
	void DispatchMessage(MessageT a_message)
	{
		try {
			if (const auto messaging = SKSE::GetMessagingInterface())
				messaging->Dispatch(MessageT::type, &a_message, static_cast<std::uint32_t>(sizeof(MessageT)), nullptr);
		} catch (const std::exception& error) {
			SKSE::log::error("InfinityUI listener failed for message {}: {}", static_cast<unsigned>(MessageT::type), error.what());
		} catch (...) {
			SKSE::log::error("InfinityUI listener failed for message {}", static_cast<unsigned>(MessageT::type));
		}
	}
}
