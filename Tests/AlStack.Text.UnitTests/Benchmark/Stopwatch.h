#pragma once

// 1. Standard Library Includes
#include <chrono>

// 2. Platform Includes

// 3. Project Includes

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
				/// Measures elapsed time with <c>std::chrono::steady_clock</c>, which on Windows uses <c>QueryPerformanceCounter</c> and never goes back. It starts when it is created.
				/// </summary>
				class Stopwatch final
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Moment the current measurement started: the creation of the object or the last call to <c>Restart</c>.
					/// </summary>
					std::chrono::steady_clock::time_point _start = std::chrono::steady_clock::now();

#pragma endregion // 3. Fields

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Discards the time accumulated and starts measuring again from zero.
					/// </summary>
					void Restart() noexcept { _start = std::chrono::steady_clock::now(); }

					/// <summary>
					/// Returns the time since the object was created or last restarted. It does not stop the measurement.
					/// </summary>
					/// <returns>Elapsed time in milliseconds, with fractions.</returns>
					double ElapsedMs() const noexcept { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - _start).count(); }

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}