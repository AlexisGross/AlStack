#pragma once

// 1. Standard Library Includes
#include <string>
#include <stdexcept>
#include <functional>

// 2. Project Includes
#include "Hardening/CRTScopeGuard.h"
#include "Hardening/RunCrashProof.h"
#include "Hardening/PerformanceAsserts.h"

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			// ==========================================
			// 1. Localization & Resource Management
			// ==========================================
			#pragma region 1. Localization & Resource Management


			/// <summary>
			/// Resolves localized strings using a thread-local COM cache.
			/// Prevents MRT (Modern Resource Technology) deadlocks and avoids cross-apartment COM violations during concurrent testing.
			/// </summary>
			/// <param name="resourceKey">The key of the string resource to look up.</param>
			/// <returns>The localized string.</returns>
			/// <exception cref="Platform::COMException">Thrown if the resource manager cannot be instantiated on the current thread.</exception>
			std::wstring GetLoc(const wchar_t* resourceKey);

			#pragma endregion

			// ==========================================
			// 2. Threading & Synchronization Primitives
			// ==========================================
			#pragma region 2. Threading & Synchronization Primitives


			/// <summary>
			/// Orchestrates synchronous task execution on the XAML CoreDispatcher.
			/// Implements hardware shielding and watchdog timers to prevent the test runner from deadlocking if the UI thread hangs.
			/// </summary>
			/// <param name="testCode">The lambda or functor containing the UI test code to execute.</param>
			/// <exception cref="std::runtime_error">Thrown if the watchdog timer expires before the UI thread yields.</exception>
			void RunOnUIThread(std::function<void()> testCode);

			/// <summary>
			/// Bypasses erratic VM scheduler delays by re-evaluating hardware-bound time measurements up to a designated retry limit.
			/// Crucial for running precise performance assertions in Azure DevOps or GitHub Actions environments.
			/// </summary>
			/// <param name="maxRetries">The maximum number of times to retry the action if latency exceeds the allowed maximum.</param>
			/// <param name="maxAllowedMs">The strict maximum allowed latency in milliseconds.</param>
			/// <param name="testAction">The action to perform and measure.</param>
			/// <param name="errorLocKey">The localization key for the error message if all retries fail.</param>
			/// <exception cref="Microsoft::VisualStudio::CppUnitTestFramework::AssertFailedException">Thrown if all retries exceed the latency threshold.</exception>
			void AssertLatencyWithRetry(int maxRetries, int64_t maxAllowedMs, std::function<int64_t()> testAction, const wchar_t* errorLocKey);
		}
	}
}

// ==========================================
// 3. Global Optimized Assertion Macros
// ==========================================
#pragma region 3. Global Optimized Assertion Macros


/// <summary>
/// Asserts that two values are equal, using a localized resource string for the error message.
/// </summary>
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
#define ASSERT_IS_TRUE_LOC(condition, resourceKey) \
	do { \
		if (!(condition)) { \
			Microsoft::VisualStudio::CppUnitTestFramework::Assert::IsTrue(false, AlStack::UnitTests::Utilities::GetLoc(resourceKey).c_str()); \
		} \
	} while (false)

/// <summary>
/// Asserts that a condition is false, using a localized resource string for the error message.
/// </summary>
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
#define ASSERT_CRASH_PROOF(action, testName) \
	AlStack::UnitTests::Utilities::Hardening::RunCrashProof([&]() { action; }, testName)
#pragma endregion