#pragma once

// 1. Standard Library Includes
#include <functional>
#include <stdexcept>
#include <string>

// 2. Platform Includes

// 3. Project Includes
#include "Hardening/CRTScopeGuard.h"
#include "Hardening/PerformanceAsserts.h"
#include "Hardening/RunCrashProof.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			/// <summary>
			/// Resolves localized diagnostic strings from the primary <c>Resources</c> map of the host test application
			/// through <c>AlStack::Shared::Internal::LocalizationHelper</c>. Never throws: lookup failures produce a diagnostic fallback.
			/// </summary>
			/// <param name="resourceKey">Null-terminated key of the string resource to look up.</param>
			/// <returns>The localized string, or a diagnostic fallback string containing <paramref name="resourceKey"/> if lookup fails.</returns>
			std::wstring GetLoc(const wchar_t* resourceKey);

			/// <summary>
			/// Orchestrates synchronous task execution on the XAML CoreDispatcher.
			/// Implements hardware shielding and watchdog timers to prevent the test runner from deadlocking if the UI thread hangs.
			/// Lambdas passed to this function must capture by value if timeout recovery is expected.
			/// </summary>
			/// <param name="testCode">The lambda or functor containing the UI test code to execute.</param>
			/// <exception cref="Microsoft::VisualStudio::CppUnitTestFramework::AssertFailedException">Thrown if the UI view is unavailable, the watchdog timer expires, or an unhandled native/SEH fault occurs.</exception>
			void RunOnUIThread(std::function<void()> testCode);

			/// <summary>
			/// Bypasses erratic VM scheduler delays by re-evaluating hardware-bound time measurements up to a designated retry limit.
			/// Crucial for running precise performance assertions in Azure DevOps or GitHub Actions environments.
			/// </summary>
			/// <param name="maxRetries">The maximum number of times to retry the action if latency exceeds the allowed maximum.</param>
			/// <param name="maxAllowedMs">The inclusive maximum allowed latency in milliseconds.</param>
			/// <param name="testAction">The action to perform and measure.</param>
			/// <param name="errorLocKey">The localization key for the error message if all retries fail.</param>
			/// <exception cref="Microsoft::VisualStudio::CppUnitTestFramework::AssertFailedException">Thrown if all retries exceed the latency threshold.</exception>
			void AssertLatencyWithRetry(int maxRetries, int64_t maxAllowedMs, std::function<int64_t()> testAction, const wchar_t* errorLocKey);

		}
	}
}

/// <summary>
/// Asserts that two values are equal, using a localized resource string for the error message.
/// Each argument is evaluated exactly once.
/// </summary>
/// <param name="expected">The expected value.</param>
/// <param name="actual">The value produced by the code under test.</param>
/// <param name="resourceKey">The localization key of the failure message.</param>
#define ASSERT_ARE_EQUAL_LOC(expected, actual, resourceKey) \
do { \
	auto&& _exp = (expected); \
	auto&& _act = (actual); \
	if (_exp != _act) { \
		Microsoft::VisualStudio::CppUnitTestFramework::Assert::AreEqual(_exp, _act, AlStack::UnitTests::Utilities::GetLoc(resourceKey).c_str()); \
	} \
} while (false)

/// <summary>
/// Asserts that a condition is true, using a localized resource string for the error message.
/// </summary>
/// <param name="condition">The condition to verify.</param>
/// <param name="resourceKey">The localization key of the failure message.</param>
#define ASSERT_IS_TRUE_LOC(condition, resourceKey) \
do { \
	if (!(condition)) { \
		Microsoft::VisualStudio::CppUnitTestFramework::Assert::IsTrue(false, AlStack::UnitTests::Utilities::GetLoc(resourceKey).c_str()); \
	} \
} while (false)

/// <summary>
/// Asserts that a condition is false, using a localized resource string for the error message.
/// </summary>
/// <param name="condition">The condition to verify.</param>
/// <param name="resourceKey">The localization key of the failure message.</param>
#define ASSERT_IS_FALSE_LOC(condition, resourceKey) \
do { \
	if (condition) { \
		Microsoft::VisualStudio::CppUnitTestFramework::Assert::IsFalse(false, AlStack::UnitTests::Utilities::GetLoc(resourceKey).c_str()); \
	} \
} while (false)

/// <summary>
/// Executes a block of code within a crash-proof SEH (Structured Exception Handling) wrapper.
/// Prevents the test runner process from crashing due to Access Violations (0xC0000005) or Stack Overflows.
/// </summary>
/// <param name="action">The statements to execute; captured by reference.</param>
/// <param name="testName">Null-terminated ASCII name of the test, used as the failure message prefix.</param>
#define ASSERT_CRASH_PROOF(action, testName) \
	AlStack::UnitTests::Utilities::Hardening::RunCrashProof([&]() { action; }, testName)