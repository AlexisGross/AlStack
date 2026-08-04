#include "pch.h"

// 1. Standard Library Includes
#include <stdexcept>

// 2. Project Includes
#include "CRTScopeGuard.h"
#include "SEHException.h"

using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace std;

// ==========================================
// 1. Global Interception State
// ==========================================
#pragma region 1. Global Interception State

namespace AlStack::UnitTests::Utilities::Hardening
{
    atomic<bool> GlobalAbortSignalIntercepted{ false };
}

#pragma endregion

// ==========================================
// 2. Internal Callbacks
// ==========================================
#pragma region 2. Internal Callbacks

// Intercepts invalid parameters passed to the STL or CRT to prevent silent crashes during testing.
void __cdecl InterceptInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
{
    throw out_of_range("STL invalid parameter intercepted.");
}

// Catches abort signals, allowing the test runner to gracefully detect and report catastrophic failures.
void __cdecl InterceptAbortSignal(int)
{
    AlStack::UnitTests::Utilities::Hardening::GlobalAbortSignalIntercepted.store(true);
}

// Translates raw Windows SEH exceptions (e.g., Access Violations) into standard C++ exceptions for the test framework.
void __cdecl SEHTranslator(unsigned int code, struct _EXCEPTION_POINTERS*)
{
    throw SEHException(code);
}

#pragma endregion

// ==========================================
// 3. Scope Guard
// ==========================================
#pragma region 3. Scope Guard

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

#pragma endregion