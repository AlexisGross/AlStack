#include "pch.h"

// 1. Related Header
#include "Benchmark/SettleStep.h"

// 2. Standard Library Includes
#include <cmath>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/ProcessMemory.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace std;

namespace
{
	/// <summary>Frames between two memory samples.</summary>
	constexpr int FramesBetweenSamples = 20;

	/// <summary>Largest change, in mebibytes, between two samples considered stable.</summary>
	constexpr double StableMegabytes = 0.5;

	/// <summary>Consecutive stable samples needed to finish.</summary>
	constexpr int StableSamplesNeeded = 4;

	/// <summary>Frames after which the step finishes even if the memory keeps changing.</summary>
	constexpr int MaximumFrames = 600;
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

SettleStep::SettleStep(MemorySample BenchmarkCaseContext::* destination)
	: _destination(destination)
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* SettleStep::OperationKey() const
{
	return L"Benchmark_Operation_Settling";
}

bool SettleStep::Advance(BenchmarkCaseContext& context)
{
	if (++_frames % FramesBetweenSamples != 0)
	{
		return false;
	}

	ProcessMemory::ReleaseUnusedHeap();
	const MemorySample current = ProcessMemory::Sample();
	const bool stable = abs(current.app - _previous.app) < StableMegabytes
		&& abs(current.heap - _previous.heap) < StableMegabytes;
	_stableSamples = stable ? _stableSamples + 1 : 0;
	_previous = current;
	if (_stableSamples < StableSamplesNeeded && _frames < MaximumFrames)
	{
		return false;
	}

	context.*_destination = current;
	return true;
}

#pragma endregion // 6. Public Methods