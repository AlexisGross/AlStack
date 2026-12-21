#pragma once

// 1. Standard Library Includes
#include <string>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			/// <summary>
			/// Encapsulates state and exception information for asynchronous test operations executed on the UI thread.
			/// Captures cross-thread exceptions and safely marshals them back to the test runner.
			/// </summary>
			struct AsyncState
			{
				// ==========================================
				// 3. Fields
				// ==========================================
#pragma region 3. Fields
				public:

				/// <summary>
				/// Stores any Platform::Exception thrown during the asynchronous dispatch on the CoreDispatcher.
				/// </summary>
				Platform::Exception^ dispatchException = nullptr;

				/// <summary>
				/// Stores the error message of any standard C++ exception (std::exception) thrown during the dispatch.
				/// </summary>
				std::string cppException = "";

#pragma endregion // 3. Fields
			};
		}
	}
}