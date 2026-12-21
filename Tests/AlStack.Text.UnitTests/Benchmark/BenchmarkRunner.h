#pragma once

// 1. Standard Library Includes
#include <functional>
#include <memory>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkCaseContext.h"
#include "Benchmark/BenchmarkDocument.h"
#include "Benchmark/BenchmarkSession.h"
#include "Benchmark/IBenchmarkStep.h"
#include "Benchmark/ITextBoxAdapter.h"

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
				/// Runs every test on each control and repeats them <c>Settings::Runs</c> times. The tests advance one step per frame of <c>CompositionTarget::Rendering</c>, so the page keeps drawing between frames.
				/// </summary>
				/// <remarks>Every member must be called on the UI thread. Each instance runs a single benchmark.</remarks>
				ref class BenchmarkRunner sealed
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Controls to compare, in the order they are tested within each run.
					/// </summary>
					std::vector<std::shared_ptr<ITextBoxAdapter>> _textBoxes;

					/// <summary>
					/// Called each time a step starts, with the localized text that describes it, and with null once the benchmark finishes.
					/// </summary>
					std::function<void(Platform::String^)> _operationChanged;

					/// <summary>
					/// Called once, with all the results, when the benchmark finishes.
					/// </summary>
					std::function<void(const BenchmarkSession&)> _finished;

					/// <summary>
					/// The document assigned to every control. Null until <c>Start</c>.
					/// </summary>
					std::unique_ptr<BenchmarkDocument> _document;

					/// <summary>
					/// Results of the cases finished so far.
					/// </summary>
					BenchmarkSession _session;

					/// <summary>
					/// State of the case in progress, shared by its steps.
					/// </summary>
					std::unique_ptr<BenchmarkCaseContext> _case;

					/// <summary>
					/// Steps of the case in progress, in the order they run.
					/// </summary>
					std::vector<std::unique_ptr<IBenchmarkStep>> _steps;

					/// <summary>
					/// Position, in <c>_steps</c>, of the step in progress.
					/// </summary>
					size_t _stepIndex = 0;

					/// <summary>
					/// True during the first frame of each step, which is only used to show its description. The step could then block the UI thread for several seconds.
					/// </summary>
					bool _announcing = false;

					/// <summary>
					/// Registration in <c>CompositionTarget::Rendering</c>, needed to stop receiving frames at the end.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _renderingToken;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				internal:
					/// <summary>
					/// Prepares a benchmark without starting it.
					/// </summary>
					/// <param name="textBoxes">Controls to compare, in the order they are tested within each run.</param>
					/// <param name="operationChanged">Called each time a step starts, with the localized text that describes it, and with null once the benchmark finishes.</param>
					/// <param name="finished">Called once, with all the results, when the benchmark finishes.</param>
					BenchmarkRunner(
						std::vector<std::shared_ptr<ITextBoxAdapter>> textBoxes,
						std::function<void(Platform::String^)> operationChanged,
						std::function<void(const BenchmarkSession&)> finished);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 10. Internal Methods
					// ==========================================
#pragma region 10. Internal Methods
				internal:
					/// <summary>
					/// Generates the document, empties every control and starts the first case. The benchmark continues by itself, frame by frame. Must be called only once.
					/// </summary>
					void Start();

#pragma endregion // 10. Internal Methods

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Advances the step in progress. When it ends, goes to the next step or to the next case.
					/// </summary>
					/// <param name="sender">Not used.</param>
					/// <param name="e">Not used.</param>
					void OnRendering(Platform::Object^ sender, Platform::Object^ e);

					/// <summary>
					/// Creates the state and the steps of the next case, or finishes the benchmark when all of them are done.
					/// </summary>
					void BeginCase();

					/// <summary>
					/// Gives the keyboard focus to the control under test and announces the step in progress. The focus is given again in each step in case the user moved it.
					/// </summary>
					void BeginStep();

					/// <summary>
					/// Reads the memory at the end of a step and updates the memory results of the case. Does nothing in the first step, whose sample is the reference for the others.
					/// </summary>
					void RecordMemory();

					/// <summary>
					/// Stops receiving frames, hides the description of the step and delivers the results.
					/// </summary>
					void Finish();

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}