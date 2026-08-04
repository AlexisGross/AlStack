#pragma once

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			namespace Hardening
			{
				// ==========================================
				// 1. Hardening
				// ==========================================
				#pragma region 1. Hardening

				/// <summary>
				/// A standard C++ exception wrapper used to encapsulate native Windows Structured Exception Handling (SEH) errors,
				/// allowing them to be safely caught and reported by the C++ unit testing framework without terminating the process.
				/// </summary>
				class SEHException
				{
				public:
					/// <summary>
					/// The native Windows exception code (e.g., EXCEPTION_ACCESS_VIOLATION).
					/// </summary>
					unsigned int Code;
					
					/// <summary>
					/// Initializes a new instance of the SEHException class with the specified native exception code.
					/// </summary>
					/// <param name="code">The native Windows exception code.</param>
					SEHException(unsigned int code) : Code(code) {}
				};

				#pragma endregion
			}
		}
	}
}