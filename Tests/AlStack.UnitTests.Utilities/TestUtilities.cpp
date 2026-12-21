#include "pch.h"

// 1. Related Header
#include "TestUtilities.h"

// 2. Standard Library Includes

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "AsyncState.h"
#include "Localization/LocalizationHelper.h"

// WinRT dependencies are strictly isolated within this translation unit.
using namespace AlStack::Shared;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;

namespace AlStack::UnitTests::Utilities
{
	wstring GetLoc(const wchar_t* resourceKey)
	{
		if (resourceKey == nullptr || resourceKey[0] == L'\0')
		{
			return L"(Empty Resource Key)";
		}

		try
		{
			// The test executable is the host application, so its own strings live in the primary "Resources" map.
			String^ localizedString = ::Internal::LocalizationHelper::GetString(L"Resources", resourceKey);
			if (localizedString == nullptr || localizedString->IsEmpty())
			{
				return wstring(resourceKey) + L" (Missing Key)";
			}

			return wstring(localizedString->Data(), localizedString->Length());
		}
		catch (...)
		{
			return wstring(resourceKey) + L" (Resource Exception)";
		}
	}

	void RunOnUIThread(function<void()> testCode)
	{
		CoreApplicationView^ mainView = CoreApplication::MainView;
		CoreWindow^ coreWindow = (mainView != nullptr) ? mainView->CoreWindow : nullptr;
		if (coreWindow == nullptr)
		{
			Assert::Fail(L"Test Infrastructure Failure: CoreApplication::MainView->CoreWindow is unavailable.");
		}

		CoreDispatcher^ dispatcher = coreWindow->Dispatcher;

		// Fast path: bypass event marshalling if we already own the UI thread.
		if (dispatcher->HasThreadAccess)
		{
			testCode();
			return;
		}

		HANDLE eventHandle = CreateEventEx(nullptr, nullptr, CREATE_EVENT_MANUAL_RESET, EVENT_ALL_ACCESS);
		if (!eventHandle) Assert::Fail(L"Test Infrastructure Failure: CreateEventEx failed.");

		shared_ptr<AsyncState> state = make_shared<AsyncState>();

		try
		{
			dispatcher->RunAsync(CoreDispatcherPriority::Normal, ref new DispatchedHandler([state, eventHandle, testCode]()
				{
					try
					{
						testCode();
					}
					catch (Exception^ ex)
					{
						state->dispatchException = ex;
					}
					catch (const exception& ex)
					{
						state->cppException = ex.what();
					}
					catch (...)
					{
						state->cppException = "UnknownException (Likely Access Violation)";
					}

					SetEvent(eventHandle);
				}));
		}
		catch (...)
		{
			CloseHandle(eventHandle);
			Assert::Fail(L"Test Infrastructure Failure: RunAsync failed to dispatch.");
		}

		DWORD waitResult = WaitForSingleObjectEx(eventHandle, 60000, FALSE);

		if (waitResult == WAIT_TIMEOUT)
		{
			// Intentionally leak eventHandle on fatal timeout so a late UI thread completion does not signal a closed handle.
			Assert::Fail(GetLoc(L"TestErr_FatalDeadlock").c_str());
		}

		CloseHandle(eventHandle);

		if (state->dispatchException != nullptr)
		{
			throw state->dispatchException;
		}
		if (state->cppException == "UnknownException (Likely Access Violation)")
		{
			Assert::Fail(GetLoc(L"TestErr_FatalAccessViolation").c_str());
		}
		else if (!state->cppException.empty())
		{
			Assert::Fail(wstring(state->cppException.begin(), state->cppException.end()).c_str());
		}
	}

	void AssertLatencyWithRetry(int maxRetries, int64_t maxAllowedMs, function<int64_t()> testAction, const wchar_t* errorLocKey)
	{
		int64_t duration = 0;
		for (int attempt = 0; attempt < maxRetries; attempt++)
		{
			duration = testAction();
			if (duration <= maxAllowedMs) return;
			Sleep(1500); // Backoff offloading thread contention
		}

		wstring failMsg = GetLoc(L"TestErr_RetryLimitExceeded") + L" (" + GetLoc(errorLocKey) + L": " + to_wstring(duration) + L"ms)";
		Assert::Fail(failMsg.c_str());
	}
}