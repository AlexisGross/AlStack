#pragma once

// 1. Standard Library Includes
#include <atomic>
#include <cstdlib>
#include <signal.h>

// 2. Platform Includes
#include <crtdbg.h>
#include <eh.h>

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			namespace Hardening
			{
				/// <summary>
				/// Tracks whether a global abort signal (SIGABRT) was intercepted during the current test execution.
				/// </summary>
				extern std::atomic<bool> GlobalAbortSignalIntercepted;

				/// <summary>
				/// An RAII guard that temporarily intercepts and redirects critical C runtime and OS-level exceptions (like SIGABRT, invalid parameters, and SEH exceptions)
				/// to prevent the test runner process from crashing outright during unit tests.
				/// </summary>
				struct CRTScopeGuard
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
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

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Initializes the scope guard and installs the custom interception handlers.
					/// </summary>
					CRTScopeGuard();

					/// <summary>
					/// Restores the original C runtime and OS handlers that were active before the guard was created.
					/// </summary>
					~CRTScopeGuard();

#pragma endregion // 4. Lifecycle
				};
			}
		}
	}
}