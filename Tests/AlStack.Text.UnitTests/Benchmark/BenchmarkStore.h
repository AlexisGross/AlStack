#pragma once

// 1. Standard Library Includes

// 2. Platform Includes
#include <ppltasks.h>

// 3. Project Includes
#include "Benchmark/BenchmarkSession.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Benchmark
			{
				/// <summary>
				/// Saves and reads the results of the last benchmark. They are kept as "benchmark-results.json" in the local folder of the app (<c>ApplicationData::LocalFolder</c>), so they survive closing the app but not uninstalling it.
				/// </summary>
				class BenchmarkStore final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					BenchmarkStore() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Saves the results and replaces the ones of the previous benchmark.
					/// </summary>
					/// <param name="session">The results to save. They are copied before the method returns.</param>
					/// <returns>A task that completes once the file is written. Waiting on it throws <c>Platform::COMException</c> if the file cannot be written.</returns>
					static concurrency::task<void> SaveAsync(const BenchmarkSession& session);

					/// <summary>
					/// Reads the results of the last benchmark saved.
					/// </summary>
					/// <returns>A task with the results, whose <c>cases</c> list is empty when nothing was saved yet. Waiting on it throws <c>Platform::COMException</c> if the file cannot be read or is not valid JSON.</returns>
					static concurrency::task<BenchmarkSession> LoadAsync();

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}