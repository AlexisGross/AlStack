#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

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
				/// A standard C++ exception wrapper used to encapsulate native Windows Structured Exception Handling (SEH) errors,
				/// allowing them to be safely caught and reported by the C++ unit testing framework without terminating the process.
				/// </summary>
				class SEHException
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// The native Windows exception code (e.g., EXCEPTION_ACCESS_VIOLATION).
					/// </summary>
					unsigned int Code;

					/// <summary>
					/// Optional message associated with the exception (e.g., the assertion text carried
					/// by the CppUnitTestFramework's internal 0xE3530001 assertion signal). May be null.
					/// </summary>
					const wchar_t* Message;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Initializes a new instance of the SEHException class with the specified native exception code.
					/// </summary>
					/// <param name="code">The native Windows exception code.</param>
					/// <param name="message">Optional message associated with the exception.</param>
					SEHException(unsigned int code, const wchar_t* message = nullptr) : Code(code), Message(message) {}

#pragma endregion // 4. Lifecycle
				};
			}
		}
	}
}