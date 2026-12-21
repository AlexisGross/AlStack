#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Views/MainPage.g.h"

// 4. Forward Declarations
namespace AlStack { namespace Text { namespace UnitTests { namespace Benchmark { ref class BenchmarkRunner; } } } }
namespace AlStack { namespace Text { namespace UnitTests { namespace Views { ref class UiMonitor; } } } }

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Views
			{
				/// <summary>
				/// The main testing page of the application used for visual benchmarks.
				/// </summary>
				[Windows::Foundation::Metadata::WebHostHidden]
				public ref class MainPage sealed
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// The last benchmark started. Null until the first one.
					/// </summary>
					AlStack::Text::UnitTests::Benchmark::BenchmarkRunner^ _benchmark;

					/// <summary>
					/// Keeps the information of the screen and the frames per second up to date. Null in the unit test configurations.
					/// </summary>
					AlStack::Text::UnitTests::Views::UiMonitor^ _uiMonitor;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Initializes the main page.
					/// </summary>
					MainPage();

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Starts the monitor and then the benchmark, or loads a text to try both controls by hand when <c>Settings::AutoStart</c> is false. Does nothing in the unit test configurations.
					/// </summary>
					/// <param name="sender">Not used.</param>
					/// <param name="e">Not used.</param>
					void Page_Loaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);

					/// <summary>
					/// Starts the benchmark.
					/// </summary>
					/// <param name="sender">Not used.</param>
					/// <param name="e">Not used.</param>
					void AppBarButtonBenchmark_Click(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);

					/// <summary>
					/// Reads the last results saved, even those of a previous session, and shows them in a dialog.
					/// </summary>
					/// <param name="sender">Not used.</param>
					/// <param name="e">Not used.</param>
					void AppBarButtonShowMetrics_Click(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);

					/// <summary>
					/// Runs the benchmark on both text boxes and saves its results. The buttons stay disabled until the results are saved.
					/// </summary>
					void StartBenchmark();

					/// <summary>
					/// Enables or disables the buttons that start the benchmark and show its results.
					/// </summary>
					/// <param name="enabled">True to enable both buttons and false to disable them.</param>
					void SetButtonsEnabled(bool enabled);

					/// <summary>
					/// Shows on the page what the benchmark is doing.
					/// </summary>
					/// <param name="operation">The localized description, or null to hide the box.</param>
					void ShowOperation(Platform::String^ operation);

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}