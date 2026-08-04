#pragma once

// 1. Standard Library Includes
#include <functional>

// 2. Project Includes
#include "ComplexityLevel.h"

namespace AlStack
{
	namespace UnitTests
	{
		namespace Utilities
		{
			namespace Hardening
			{
				// ==========================================
				// 1. Assertions
				// ==========================================
				#pragma region 1. Assertions

				/// <summary>
				/// Evaluates the algorithmic complexity of a given operation across a geometric progression of N sizes.
				/// Runs multiple iterations per sample and takes the fastest time to filter OS scheduling noise.
				/// Ensures statistical rigor by verifying that the scaling ratio does not exceed the theoretical curve.
				/// </summary>
				void AssertBigO(ComplexityLevel expectedComplexity, int startN, int maxN, int stepMultiplier, int samplesPerN, std::function<void(int)> testAction, const wchar_t* errorLocKey);

				#pragma endregion
			}
		}
	}
}