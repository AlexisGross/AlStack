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
				/// Represents the algorithmic complexity level used to assert performance scaling characteristics.
				/// </summary>
				enum class ComplexityLevel
				{
					/// <summary>Constant time complexity O(1).</summary>
					O_1,
					
					/// <summary>Logarithmic time complexity O(log N).</summary>
					O_LogN,
					
					/// <summary>Linear time complexity O(N).</summary>
					O_N,
					
					/// <summary>Linearithmic time complexity O(N log N).</summary>
					O_N_LogN,
					
					/// <summary>Quadratic time complexity O(N^2).</summary>
					O_N2
				};

				#pragma endregion
			}
		}
	}
}