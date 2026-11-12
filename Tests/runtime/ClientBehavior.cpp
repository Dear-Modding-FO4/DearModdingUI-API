#include "Harness.h"

#include <DearModdingUI/Client.h>

#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// How long the client keeps a callback, and what it does when the mod's code
// throws: paths a session in the game never takes on purpose.
namespace
{
	namespace ui = dmui::ui;
	using namespace kit_tests;

	struct Host
	{
		std::vector<DMUI_PageDescriptor> pages;
		DMUI_ActionDescriptor action{};
		// The client's own observer is the first one registered.
		DMUI_FrameObserverDescriptor sweep{};
		std::vector<std::string> diagnostics;
		DMUI_Result textResult{ DMUI_RESULT_OK };

		// The dialog: text the player submitted and what became of it.
		std::string submitted;
		bool submissionWaits{};
		bool closed{};
		uint32_t accepted{ 2 };
		uint32_t cancels{};
	};

	Host* g_host{};

	DMUI_Result DMUI_CALL RegisterClient(const DMUI_ClientDescriptor*, DMUI_ClientHandle* a_client) noexcept
	{
		*a_client = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL RegisterPage(DMUI_ClientHandle, const DMUI_PageDescriptor* a_page, DMUI_PageHandle* a_handle) noexcept
	{
		g_host->pages.push_back(*a_page);
		*a_handle = g_host->pages.size();
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL RegisterFrameObserver(DMUI_ClientHandle, const DMUI_FrameObserverDescriptor* a_observer, DMUI_FrameObserverHandle* a_handle) noexcept
	{
		if (!g_host->sweep.callback)
			g_host->sweep = *a_observer;
		*a_handle = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL RegisterAction(DMUI_ClientHandle, const DMUI_ActionDescriptor* a_action, DMUI_ActionHandle* a_handle) noexcept
	{
		g_host->action = *a_action;
		*a_handle = 9;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL UnregisterAction(DMUI_ClientHandle, DMUI_ActionHandle) noexcept
	{
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL ReportDiagnostic(DMUI_ClientHandle, const DMUI_DiagnosticDescriptor* a_diagnostic) noexcept
	{
		g_host->diagnostics.emplace_back(a_diagnostic->summary);
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL RequestDialog(DMUI_ClientHandle, const DMUI_DialogDescriptor*, DMUI_DialogHandle* a_dialog) noexcept
	{
		g_host->closed = false;
		g_host->accepted = 2;
		*a_dialog = 5;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL PollDialogEvent(DMUI_ClientHandle, DMUI_DialogHandle, DMUI_DialogEvent* a_event, char* a_text, uint32_t a_capacity) noexcept
	{
		a_event->kind = g_host->closed ? DMUI_DIALOG_EVENT_COMPLETED : DMUI_DIALOG_EVENT_PENDING;
		if (!g_host->submissionWaits)
			return DMUI_RESULT_OK;
		a_event->requiredTextCapacity = static_cast<uint32_t>(g_host->submitted.size() + 1);
		if (a_capacity < a_event->requiredTextCapacity)
			return DMUI_RESULT_BUFFER_TOO_SMALL;
		std::memcpy(a_text, g_host->submitted.c_str(), a_event->requiredTextCapacity);
		a_event->kind = DMUI_DIALOG_EVENT_SUBMITTED;
		a_event->submissionId = 42;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL ResolveDialogSubmission(DMUI_ClientHandle, DMUI_DialogHandle, uint64_t a_submission, uint32_t a_accepted, const char*) noexcept
	{
		if (a_submission != 42 || !g_host->submissionWaits)
			return DMUI_RESULT_STALE_SUBMISSION;
		g_host->submissionWaits = false;
		g_host->accepted = a_accepted;
		g_host->closed = a_accepted != 0;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL CancelDialog(DMUI_ClientHandle, DMUI_DialogHandle) noexcept
	{
		if (g_host->submissionWaits)
			return DMUI_RESULT_BUSY;
		++g_host->cancels;
		g_host->closed = true;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Text(DMUI_ClientHandle, const char*, size_t, const DMUI_TextSpan*, uint32_t, const DMUI_TextOptions*) noexcept
	{
		return g_host->textResult;
	}

	const DMUI_HostAPI* DMUI_CALL GetAPI(uint32_t a_version) noexcept
	{
		static const auto ui = [] {
			DMUI_UIAPI table{};
			table.text = &Text;
			return table;
		}();
		static const auto api = [] {
			DMUI_HostAPI table{};
			table.abiMajor = DMUI_ABI_MAJOR;
			table.ui = &ui;
			table.registerClient = &RegisterClient;
			table.registerPage = &RegisterPage;
			table.registerFrameObserver = &RegisterFrameObserver;
			table.registerAction = &RegisterAction;
			table.unregisterAction = &UnregisterAction;
			table.reportDiagnostic = &ReportDiagnostic;
			table.requestDialog = &RequestDialog;
			table.pollDialogEvent = &PollDialogEvent;
			table.resolveDialogSubmission = &ResolveDialogSubmission;
			table.cancelDialog = &CancelDialog;
			return table;
		}();
		return a_version == DMUI_ABI_VERSION ? &api : nullptr;
	}

	[[nodiscard]] DMUI_Result Press(const Host& a_host)
	{
		auto event = dmui::detail::Sized<DMUI_ActionEvent>();
		event.kind = DMUI_ACTION_EVENT_PRESSED;
		event.source = DMUI_ACTION_SOURCE_KEY;
		event.action = 9;
		return a_host.action.callback(&event, a_host.action.userData);
	}

	void ARemovedActionOutlivesItsOwnCallback()
	{
		Host host;
		g_host = &host;
		dmui::Client client{ { .id = "test", .name = "Test" } };
		CHECK(client.Connect(&GetAPI));

		auto captured = std::make_shared<int>(1);
		const std::weak_ptr<int> watch{ captured };
		dmui::Action action;
		auto ran = false;
		action = client.AddAction({ .id = "test.run", .name = "Run" },
			[&, captured = std::move(captured)](const dmui::ActionEvent& a_event) {
				ran = a_event.pressed && a_event.fromKey;
				CHECK(client.RemoveAction(action));
				// Still running, so what it captured is still there.
				CHECK(!watch.expired() && *captured == 1);
			});
		CHECK(action && Press(host) == DMUI_RESULT_OK && ran);

		// The host may still be finishing the callback until its next frame.
		CHECK(!watch.expired());
		host.sweep.callback(host.sweep.userData);
		CHECK(watch.expired());
		CHECK(client.RemoveAction(action) == DMUI_RESULT_ACTION_NOT_FOUND);
	}

	void WhatTheModThrowsStaysInTheClient()
	{
		Host host;
		g_host = &host;
		dmui::Client client{ { .id = "test", .name = "Test" } };
		CHECK(client.Connect(&GetAPI));

		auto closed = false;
		CHECK(client.AddPage({ .id = "throws", .name = "Throws" }, [&] {
			// A scope open when the page throws still ends.
			struct Closes
			{
				bool& closed;
				~Closes() { closed = true; }
			} closes{ closed };
			throw std::runtime_error{ "page" };
		}));
		CHECK(client.AddPage({ .id = "fails", .name = "Fails" }, [] { ui::Text("x"); }));
		CHECK(client.AddAction({ .id = "test.throws", .name = "Throws" },
			[](const dmui::ActionEvent&) { throw std::runtime_error{ "action" }; }));
		CHECK(host.diagnostics.empty() && host.pages.size() == 2);
		if (host.pages.size() != 2)
			return;

		CHECK(host.pages[0].draw(host.pages[0].userData) == DMUI_RESULT_CALLBACK_FAILED && closed);
		CHECK(host.diagnostics.size() == 1);

		// A failed drawing call is the page's result, named for the report.
		host.textResult = DMUI_RESULT_INVALID_ARGUMENT;
		CHECK(host.pages[1].draw(host.pages[1].userData) == DMUI_RESULT_INVALID_ARGUMENT);
		CHECK(host.diagnostics.size() == 2 && host.diagnostics.back().starts_with("text returned INVALID_ARGUMENT"));

		CHECK(Press(host) == DMUI_RESULT_CALLBACK_FAILED);
		CHECK(host.diagnostics.size() == 3);
	}

	void ADialogTakesLongTextAndSurvivesAThrow()
	{
		Host host;
		g_host = &host;
		dmui::Client client{ { .id = "test", .name = "Test" } };
		CHECK(client.Connect(&GetAPI));
		const dmui::DialogInfo info{ .title = "Name", .acceptLabel = "OK", .cancelLabel = "Cancel", .textBytes = 4096 };

		// Text longer than the session's buffer arrives whole.
		dmui::DialogSession session;
		std::string received;
		CHECK(session.Open(client, info, [&](std::string_view a_text) -> std::optional<std::string> {
			received = a_text;
			return std::nullopt;
		}));
		CHECK(session.Open(client, info, [](std::string_view) { return std::nullopt; }) == DMUI_RESULT_BUSY);
		session.Poll();
		CHECK(session.Active());
		host.submitted = std::string(1000, 'x');
		host.submissionWaits = true;
		session.Poll();
		CHECK(received == host.submitted && host.accepted == 1 && !session.Active());

		// A submit function that throws refuses the text and closes the dialog,
		// so the host is not left waiting for an answer.
		CHECK(session.Open(client, info, [](std::string_view) -> std::optional<std::string> {
			throw std::runtime_error{ "submit" };
		}));
		host.submissionWaits = true;
		session.Poll();
		CHECK(host.accepted == 0 && host.cancels == 1 && !host.submissionWaits && !session.Active());
		CHECK(host.diagnostics.size() == 1);
	}
}

void RunClientBehavior()
{
	ARemovedActionOutlivesItsOwnCallback();
	WhatTheModThrowsStaysInTheClient();
	ADialogTakesLongTextAndSurvivesAThrow();
}
