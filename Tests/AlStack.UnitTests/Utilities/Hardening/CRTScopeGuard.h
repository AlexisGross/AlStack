#pragma once

// 1. Standard Library Includes
#include <crtdbg.h>
#include <signal.h>
#include <atomic>
#include <eh.h>

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			namespace Hardening
			{
				// ==========================================
				// 1. Global Interception State
				// ==========================================
				#pragma region 1. Global Interception State

				/// <summary>
				/// Tracks whether a global abort signal (SIGABRT) was intercepted during the current test execution.
				/// </summary>
				extern std::atomic<bool> GlobalAbortSignalIntercepted;

				#pragma endregion

				// ==========================================
				// 2. Scope Guard
				// ==========================================
				#pragma region 2. Scope Guard

				/// <summary>
				/// An RAII guard that temporarily intercepts and redirects critical C runtime and OS-level exceptions (like SIGABRT, invalid parameters, and SEH exceptions)
				/// to prevent the test runner process from crashing outright during unit tests.
				/// </summary>
				struct CRTScopeGuard
				{
					/// <summary>The previous abort behavior state.</summary>
					unsigned int prevAbort;
					
					/// <summary>The previous invalid parameter handler.</summary>
					_invalid_parameter_handler prevHandler;
					
					/// <summary>The previous CRT assert report mode.</summary>
					int prevAssertMode;
					
					/// <summary>The previous CRT error report mode.</summary>
					int prevErrorMode;
					
					/// <summary>The previous SIGABRT signal handler.</summary>
					void(*prevSignal)(int);
					
					/// <summary>The previous SEH translator function.</summary>
					_se_translator_function prevTranslator;

					/// <summary>
					/// Initializes the scope guard and installs the custom interception handlers.
					/// </summary>
					CRTScopeGuard();
					
					/// <summary>
					/// Restores the original C runtime and OS handlers that were active before the guard was created.
					/// </summary>
					~CRTScopeGuard();

				#pragma endregion
				};
			}
		}
	}
}