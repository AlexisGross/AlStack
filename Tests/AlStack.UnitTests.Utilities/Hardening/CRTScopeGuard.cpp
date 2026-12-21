#include "pch.h"

// 1. Related Header
#include "CRTScopeGuard.h"

// 2. Standard Library Includes
#include <stdexcept>

// 3. Platform Includes

// 4. Project Includes
#include "SEHException.h"

using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace std;

namespace AlStack::UnitTests::Utilities::Hardening
{
	atomic<bool> GlobalAbortSignalIntercepted{ false };
}

namespace
{
	/// <summary>
	/// Converts an invalid parameter reported by the STL or the CRT into a <c>std::out_of_range</c> exception so the
	/// test fails instead of terminating the process. Installed by <c>CRTScopeGuard</c> for the calling thread.
	/// </summary>
	/// <exception cref="T:std::out_of_range">Always thrown.</exception>
	void __cdecl InterceptInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
	{
		throw out_of_range("STL invalid parameter intercepted.");
	}

	/// <summary>
	/// Records that <c>SIGABRT</c> was raised by setting <c>GlobalAbortSignalIntercepted</c>, so the test runner can
	/// report the failure instead of terminating.
	/// </summary>
	void __cdecl InterceptAbortSignal(int)
	{
		GlobalAbortSignalIntercepted.store(true);
	}

	/// <summary>
	/// Translates a Windows structured exception (for example, an access violation) into an <c>SEHException</c> that the
	/// test framework can catch. Assertion failures raised by CppUnitTestFramework keep their message.
	/// </summary>
	/// <param name="code">The structured exception code.</param>
	/// <param name="info">The exception record and context supplied by the operating system. May be null.</param>
	/// <exception cref="T:AlStack.UnitTests.Utilities.Hardening.SEHException">Always thrown.</exception>
	void __cdecl SEHTranslator(unsigned int code, struct _EXCEPTION_POINTERS* info)
	{
		// The CppUnitTestFramework signals assertion failures by raising the custom code 0xE3530001,
		// carrying a pointer to the assertion message in ExceptionInformation[0].
		if (code == 0xE3530001 && info != nullptr && info->ExceptionRecord != nullptr && info->ExceptionRecord->NumberParameters > 0)
		{
			throw SEHException(code, reinterpret_cast<const wchar_t*>(info->ExceptionRecord->ExceptionInformation[0]));
		}
		throw SEHException(code);
	}

}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

CRTScopeGuard::CRTScopeGuard()
{
	// Capture the existing CRT state and inject our custom interceptors to harden the test environment.
	prevAbort = _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	prevHandler = _set_thread_local_invalid_parameter_handler(InterceptInvalidParameter);
	prevAssertMode = _CrtSetReportMode(_CRT_ASSERT, 0);
	prevErrorMode = _CrtSetReportMode(_CRT_ERROR, 0);
	prevSignal = signal(SIGABRT, InterceptAbortSignal);
	prevTranslator = _set_se_translator(SEHTranslator);
	GlobalAbortSignalIntercepted.store(false);
}

CRTScopeGuard::~CRTScopeGuard()
{
	// Restore the CRT environment to its original configuration to prevent side effects in subsequent tests.
	_set_se_translator(prevTranslator);
	if (prevSignal != SIG_ERR) signal(SIGABRT, prevSignal);
	_CrtSetReportMode(_CRT_ASSERT, prevAssertMode);
	_CrtSetReportMode(_CRT_ERROR, prevErrorMode);
	_set_thread_local_invalid_parameter_handler(prevHandler);
	_set_abort_behavior(prevAbort, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}

#pragma endregion // 4. Lifecycle