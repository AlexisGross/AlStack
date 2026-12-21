#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			namespace UnitTests
			{
				namespace Benchmarks
				{
					/// <summary>
					/// Benchmark utility providing comparative performance measurement across BaseN provider implementations.
					/// </summary>
					public ref class BenchmarkRunner sealed
					{
						// ==========================================
						// 6. Public Methods
						// ==========================================
#pragma region 6. Public Methods
					public:
						/// <summary>
						/// Executes comparative throughput benchmarks for encoding and decoding between WinRTCryptographicProvider and AlStackBaseNProvider.
						/// </summary>
						static void RunComparisonBenchmark();

#pragma endregion // 6. Public Methods
					};
				}
			}
		}
	}
}