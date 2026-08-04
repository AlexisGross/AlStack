#pragma once

// 1. Standard Library Includes
#include <string>
#include <stdexcept>

// 2. Project Includes
#include "CRTScopeGuard.h"
#include "SEHException.h"
#include "CppUnitTest.h"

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
				/// Wraps execution in CRT and SEH shields to prevent test runner teardown during raw memory corruption.
				/// Utilizes /EHa compilation to natively catch SEH within standard C++ try-catch blocks.
				/// </summary>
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
						if (seh.Code == EXCEPTION_ACCESS_VIOLATION)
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

				#pragma endregion
			}
		}
	}
}