#include "pch.h"

// 1. Standard Library Includes
#include <mutex>

// 2. Project Includes
#include "CppUnitTest.h"
#include "AsyncState.h"
#include "TestUtilities.h"

// WinRT dependencies are strictly isolated within this translation unit.
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::ApplicationModel::Resources;
using namespace Windows::UI::Core;

namespace AlStack::UnitTests::Utilities
{
// ==========================================
// 1. Localization & Resource Management
// ==========================================
#pragma region 1. Localization & Resource Management

    wstring GetLoc(const wchar_t* resourceKey)
    {
        // Thread-local COM apartment cache. In C++/CX, dynamic thread_local initialization is not permitted.
        // It is replaced by a standard std::mutex that operates across the test threads.
        static mutex loaderMutex;
        lock_guard<mutex> lock(loaderMutex);

        static ResourceLoader^ loader = nullptr;
        static bool loaderFailed = false;

        if (loaderFailed) return wstring(resourceKey) + L" (Missing ResourceLoader)";

        try
        {
            if (loader == nullptr) loader = ResourceLoader::GetForViewIndependentUse();
            if (loader == nullptr)
            {
                loaderFailed = true;
                return wstring(resourceKey) + L" (Missing ResourceLoader)";
            }

            String^ localizedString = loader->GetString(ref new String(resourceKey));
            if (localizedString == nullptr || localizedString->Length() == 0) return wstring(resourceKey) + L" (Missing Key)";

            return wstring(localizedString->Data(), localizedString->Length());
        }
        catch (...)
        {
            loaderFailed = true;
            return wstring(resourceKey) + L" (Resource Exception)";
        }
    }

#pragma endregion

// ==========================================
// 2. Threading & Synchronization Primitives
// ==========================================
#pragma region 2. Threading & Synchronization Primitives
    void RunOnUIThread(function<void()> testCode)
    {
        CoreDispatcher^ dispatcher = CoreApplication::MainView->CoreWindow->Dispatcher;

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
        
        // Handle leak prevention and safe state reading
        if (waitResult == WAIT_TIMEOUT)
        {
            // Do NOT close the handle here if the lambda might still execute and call SetEvent.
            // In a real robust system, we would duplicate the handle or use a shared_ptr for it.
            // Since this is a test runner failing fatally, it's safer to leak the handle than UAF.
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
            if (duration < maxAllowedMs) return;
            Sleep(1500); // Backoff offloading thread contention
        }

        wstring failMsg = GetLoc(L"TestErr_RetryLimitExceeded") + L" (" + GetLoc(errorLocKey) + L": " + to_wstring(duration) + L"ms)";
        Assert::Fail(failMsg.c_str());
    }

#pragma endregion
}