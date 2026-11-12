#pragma once

#include <DearModdingUI/UI.h>

#include <cstdio>
#include <string>
#include <vector>

// Shared by the behavior tests: each file fills a UI table with stubs that log
// what the kit sends, then runs page functions against it.
namespace kit_tests
{
	inline int g_failures{};
	inline std::vector<std::string> g_calls;
	// The id the kit named for the page's failure, or empty.
	inline std::string g_failedId;

	inline void Log(std::string a_call) { g_calls.push_back(std::move(a_call)); }

	[[nodiscard]] inline std::string Calls()
	{
		std::string joined;
		for (const auto& call : g_calls)
		{
			if (!joined.empty())
				joined += " | ";
			joined += call;
		}
		return joined;
	}

	// Runs a page function the way the client's trampoline will.
	template <class Page>
	DMUI_Result Run(const DMUI_UIAPI& a_api, Page&& a_page)
	{
		g_calls.clear();
		g_failedId.clear();
		const dmui::ui::detail::ScopedContext context{ &a_api, DMUI_ClientHandle{ 1 } };
		try
		{
			a_page();
		}
		catch (...)
		{
			return DMUI_RESULT_CALLBACK_FAILED;
		}
		if (context.FailedId())
			g_failedId = context.FailedId();
		return context.Result();
	}
}

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			++kit_tests::g_failures; \
		} \
	} while (false)
