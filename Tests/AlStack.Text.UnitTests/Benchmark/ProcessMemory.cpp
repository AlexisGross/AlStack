#include "pch.h"

// 1. Related Header
#include "Benchmark/ProcessMemory.h"

// 2. Standard Library Includes

// 3. Platform Includes
#include <Windows.h>

// 4. Project Includes

// UWP apps are allowed to call HeapSummary, but WindowsApp.lib, the library UWP projects link by default, does not include it.
#pragma comment(lib, "kernel32.lib")

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace Platform;
using namespace Windows::System;

namespace
{
	/// <summary>Bytes in a mebibyte (MiB). It is a double so that dividing by it keeps the decimals.</summary>
	constexpr double BytesPerMebibyte = 1024.0 * 1024.0;

	/// <summary>Throws the matching exception when a system call failed.</summary>
	/// <param name="result">Result of the call.</param>
	/// <exception cref="Platform::COMException">Thrown if <paramref name="result"/> is a failure.</exception>
	void ThrowIfFailed(HRESULT result)
	{
		if (FAILED(result))
		{
			throw Exception::CreateException(result);
		}
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

void ProcessMemory::ReleaseUnusedHeap()
{
	HEAP_OPTIMIZE_RESOURCES_INFORMATION information = { HEAP_OPTIMIZE_RESOURCES_CURRENT_VERSION, 0 };
	if (!HeapSetInformation(nullptr, HeapOptimizeResources, &information, sizeof(information)))
	{
		ThrowIfFailed(HRESULT_FROM_WIN32(GetLastError()));
	}
}

MemorySample ProcessMemory::Sample()
{
	MemorySample sample;
	sample.app = static_cast<double>(MemoryManager::AppMemoryUsage) / BytesPerMebibyte;

	HEAP_SUMMARY heap = {};
	heap.cb = sizeof(heap);
	if (!HeapSummary(GetProcessHeap(), 0, &heap))
	{
		ThrowIfFailed(HRESULT_FROM_WIN32(GetLastError()));
	}
	sample.heap = static_cast<double>(heap.cbAllocated) / BytesPerMebibyte;
	return sample;
}

#pragma endregion // 6. Public Methods