#pragma once

// 1. Standard Library Includes
#include <stdexcept>
#include <string>

// 2. Platform Includes
#include "CppUnitTest.h"

// 3. Project Includes
#include "CRTScopeGuard.h"
#include "SEHException.h"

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
				/// Wraps execution in CRT and SEH shields to prevent test runner teardown during raw memory corruption.
				/// Utilizes /EHa compilation to natively catch SEH within standard C++ try-catch blocks.
				/// </summary>
				/// <typeparam name="Action">A callable type invocable with no arguments.</typeparam>
				/// <param name="action">The code under test.</param>
				/// <param name="testName">Null-terminated ASCII name of the test, used as the prefix of every failure message.</param>
				/// <exception cref="Microsoft::VisualStudio::CppUnitTestFramework::AssertFailedException">Thrown when the action raises a structured exception, a WinRT or C++ exception, or SIGABRT.</exception>
				template<typename Action>
				void RunCrashProof(Action&& action, const char* testName)
				{
					CRTScopeGuard crtGuard;
					std::wstring wTestName(testName, testName + strlen(testName));

					try
					{
						action();
						if (GlobalAbortSignalIntercepted.load())
						{
							Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] SIGABRT intercepted during execution.").c_str());
						}
					}
					catch (const SEHException& seh)
					{
						// 0xE3530001 is not a real crash: it is the internal signal that CppUnitTestFramework
						// raises on every failed Assert. Report it as an assertion failure with its actual message.
						if (seh.Code == 0xE3530001)
						{
							std::wstring detail = (seh.Message != nullptr) ? std::wstring(seh.Message) : L"Assertion failed.";
							Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] " + detail).c_str());
						}
						else if (seh.Code == EXCEPTION_ACCESS_VIOLATION)
						{
							Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] EXCEPTION_ACCESS_VIOLATION (0xC0000005) detected. Raw memory corruption prevented.").c_str());
						}
						else
						{
							Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] SEH Exception detected: " + std::to_wstring(seh.Code)).c_str());
						}
					}
					catch (Platform::Exception^ ex)
					{
						Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] WinRT HRESULT: " + std::to_wstring(ex->HResult) + L" - " + std::wstring(ex->Message->Data())).c_str());
					}
					catch (const std::exception& ex)
					{
						std::string msg = std::string("C++ Exception: ") + ex.what();
						Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail((L"[" + wTestName + L"] " + std::wstring(msg.begin(), msg.end())).c_str());
					}
					// No catch (...) here so that CppUnitTestFramework internal exceptions can propagate!
				}
			}
		}
	}
}