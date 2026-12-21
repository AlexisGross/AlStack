#pragma once

// 1. Standard Library Includes
#include <functional>

// 2. Platform Includes

// 3. Project Includes
#include "ComplexityLevel.h"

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
				/// Evaluates the algorithmic complexity of a given operation across a geometric progression of N sizes.
				/// Runs multiple iterations per sample and takes the fastest time to filter OS scheduling noise.
				/// Ensures statistical rigor by verifying that the scaling ratio does not exceed the theoretical curve.
				/// </summary>
				/// <param name="expectedComplexity">The upper complexity bound that the measured scaling must not exceed.</param>
				/// <param name="startN">The first input size. Must be positive.</param>
				/// <param name="maxN">The inclusive largest input size.</param>
				/// <param name="stepMultiplier">The factor applied to N between samples. Must be greater than 1.</param>
				/// <param name="samplesPerN">The number of timed runs per size; the fastest one is kept.</param>
				/// <param name="testAction">The operation to measure, invoked with the current N.</param>
				/// <param name="errorLocKey">The localization key of the failure message.</param>
				/// <exception cref="Microsoft::VisualStudio::CppUnitTestFramework::AssertFailedException">Thrown when the measured scaling exceeds <paramref name="expectedComplexity"/>.</exception>
				void AssertBigO(
					AlStack::UnitTests::Utilities::Hardening::ComplexityLevel expectedComplexity,
					int startN,
					int maxN,
					int stepMultiplier,
					int samplesPerN,
					std::function<void(int)> testAction,
					const wchar_t* errorLocKey);
			}
		}
	}
}