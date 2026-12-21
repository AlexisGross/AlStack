#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkSession.h"
#include "Views/BenchmarkResultsDialog.g.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Views
			{
				/// <summary>
				/// Dialog with a table that compares the results of both text boxes.
				/// </summary>
				[Windows::Foundation::Metadata::WebHostHidden]
				public ref class BenchmarkResultsDialog sealed
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				internal:
					/// <summary>
					/// Creates the dialog and fills the table.
					/// </summary>
					/// <param name="session">The results to show. Without cases, a message explains how to get them.</param>
					BenchmarkResultsDialog(const Benchmark::BenchmarkSession& session);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Adds a row at the end of the table.
					/// </summary>
					/// <param name="label">Name of the measurement. Null in the header row.</param>
					/// <param name="nativeValue">Value of the native control, or the title of its column.</param>
					/// <param name="alStackValue">Value of the AlStack control, or the title of its column.</param>
					/// <param name="weight">Font weight of the whole row.</param>
					void AddRow(Platform::String^ label, Platform::String^ nativeValue, Platform::String^ alStackValue, Windows::UI::Text::FontWeight weight);

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}