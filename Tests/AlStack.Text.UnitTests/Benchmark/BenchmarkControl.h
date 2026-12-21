#pragma once

// 1. Standard Library Includes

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
				/// Identifies which of the two compared controls a test or a result belongs to.
				/// </summary>
				enum class BenchmarkControl
				{
					/// <summary>
					/// The text box included in UWP: <c>Windows::UI::Xaml::Controls::TextBox</c>.
					/// </summary>
					Native,

					/// <summary>
					/// The text box of this repository: <c>AlStack::UI::Xaml::Controls::TextBox</c>.
					/// </summary>
					AlStack
				};
			}
		}
	}
}