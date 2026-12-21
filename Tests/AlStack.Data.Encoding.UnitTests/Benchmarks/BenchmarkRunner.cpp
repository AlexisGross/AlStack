#include "pch.h"

// 1. Related Header
#include "BenchmarkRunner.h"

// 2. Standard Library Includes
#include <chrono>
#include <string>

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "TestUtilities.h"

using namespace AlStack::Data::Encoding;
using namespace AlStack::Data::Encoding::UnitTests::Benchmarks;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace std::chrono;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

void BenchmarkRunner::RunComparisonBenchmark()
{
	// Build a 5 MB payload.
	wstring payload(5 * 1024 * 1024, L'A');
	String^ input = ref new String(payload.c_str());

	IBaseNProvider^ nativeProvider = ref new WinRTCryptographicProvider();
	IBaseNProvider^ customProvider = ref new AlStackBaseNProvider();

	wstring msgStartEncode = GetLoc(L"BenchStartEncode5MB") + L"\n";
	// Native provider timings.
	high_resolution_clock::time_point startNative = high_resolution_clock::now();
	String^ encodedNative = nativeProvider->Encode(input, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
	high_resolution_clock::time_point endNative = high_resolution_clock::now();
	long long durationNative = duration_cast<milliseconds>(endNative - startNative).count();

	high_resolution_clock::time_point startCustom = high_resolution_clock::now();
	String^ encodedCustom = customProvider->Encode(input, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
	high_resolution_clock::time_point endCustom = high_resolution_clock::now();
	long long durationCustom = duration_cast<milliseconds>(endCustom - startCustom).count();

	wstring msgNativeEncode = GetLoc(L"BenchNativeEncode") + L": " + to_wstring(durationNative) + L" ms\n";
	Logger::WriteMessage(msgNativeEncode.c_str());

	wstring msgCustomEncode = GetLoc(L"BenchCustomEncode") + L": " + to_wstring(durationCustom) + L" ms\n";
	Logger::WriteMessage(msgCustomEncode.c_str());

	wstring msgStartDecode = GetLoc(L"BenchStartDecode5MB") + L"\n";
	Logger::WriteMessage(msgStartDecode.c_str());

	startNative = high_resolution_clock::now();
	String^ decodedNative = nativeProvider->Decode(encodedNative, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
	endNative = high_resolution_clock::now();
	durationNative = duration_cast<milliseconds>(endNative - startNative).count();

	startCustom = high_resolution_clock::now();
	String^ decodedCustom = customProvider->Decode(encodedCustom, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
	endCustom = high_resolution_clock::now();
	durationCustom = duration_cast<milliseconds>(endCustom - startCustom).count();

	wstring msgNativeDecode = GetLoc(L"BenchNativeDecode") + L": " + to_wstring(durationNative) + L" ms\n";
	Logger::WriteMessage(msgNativeDecode.c_str());

	wstring msgCustomDecode = GetLoc(L"BenchCustomDecode") + L": " + to_wstring(durationCustom) + L" ms\n";
	Logger::WriteMessage(msgCustomDecode.c_str());
}

#pragma endregion // 6. Public Methods