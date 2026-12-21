#include "pch.h"

// 1. Related Header
#include "Benchmark/BenchmarkRunner.h"

// 2. Standard Library Includes
#include <algorithm>
#include <utility>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/AssignStep.h"
#include "Benchmark/BenchmarkSettings.h"
#include "Benchmark/ClearStep.h"
#include "Benchmark/EditStep.h"
#include "Benchmark/ProcessMemory.h"
#include "Benchmark/ScrollStep.h"
#include "Benchmark/SelectionStep.h"
#include "Benchmark/SettleStep.h"
#include "TestUtilities.h"

using namespace AlStack::Text;
using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::UnitTests::Utilities;
using namespace Platform;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Media;

namespace
{
	/// <summary>Creates the steps of a case, in the order they run.</summary>
	/// <returns>New steps, without state from other cases.</returns>
	vector<unique_ptr<IBenchmarkStep>> CreateSteps()
	{
		vector<unique_ptr<IBenchmarkStep>> steps;
		steps.push_back(make_unique<SettleStep>(&BenchmarkCaseContext::emptyMemory));
		steps.push_back(make_unique<AssignStep>());
		steps.push_back(make_unique<SettleStep>(&BenchmarkCaseContext::loadedMemory));
		steps.push_back(make_unique<ScrollStep>());
		steps.push_back(make_unique<SelectionStep>());
		steps.push_back(make_unique<EditStep>());
		steps.push_back(make_unique<ClearStep>());
		return steps;
	}
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BenchmarkRunner::BenchmarkRunner(
	vector<shared_ptr<ITextBoxAdapter>> textBoxes,
	function<void(String^)> operationChanged,
	function<void(const BenchmarkSession&)> finished)
	: _textBoxes(move(textBoxes)), _operationChanged(move(operationChanged)), _finished(move(finished))
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

void BenchmarkRunner::Start()
{
	_document = make_unique<BenchmarkDocument>(Settings::Lines);
	_session.lines = Settings::Lines;
	_session.runs = Settings::Runs;
	for (const shared_ptr<ITextBoxAdapter>& textBox : _textBoxes)
	{
		textBox->SetText(ref new String());
	}

	BeginCase();
	_renderingToken = CompositionTarget::Rendering += ref new EventHandler<Object^>(this, &BenchmarkRunner::OnRendering);
}

#pragma endregion // 10. Internal Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void BenchmarkRunner::OnRendering(Object^ sender, Object^ e)
{
	if (_announcing)
	{
		_announcing = false;
		return;
	}
	if (!_steps[_stepIndex]->Advance(*_case))
	{
		return;
	}

	RecordMemory();
	if (++_stepIndex < _steps.size())
	{
		BeginStep();
		return;
	}
	_session.cases.push_back(_case->result);
	BeginCase();
}

void BenchmarkRunner::BeginCase()
{
	const size_t caseIndex = _session.cases.size();
	if (caseIndex == _textBoxes.size() * _session.runs)
	{
		Finish();
		return;
	}

	ITextBoxAdapter& textBox = *_textBoxes[caseIndex % _textBoxes.size()];
	_case = make_unique<BenchmarkCaseContext>(BenchmarkCaseContext{ textBox, *_document });
	_case->result.control = textBox.Id();
	_steps = CreateSteps();
	_stepIndex = 0;
	BeginStep();
}

void BenchmarkRunner::BeginStep()
{
	// Every step starts with the focus on its control: the user may have moved it during the previous one.
	_case->textBox.Element()->Focus(FocusState::Programmatic);

	const wchar_t* targetKey = _case->textBox.Id() == BenchmarkControl::Native ? L"Benchmark_Target_Native" : L"Benchmark_Target_AlStack";
	_operationChanged(CompositeFormat::Format(
		ref new String(GetLoc(L"Benchmark_Operation").c_str()),
		ref new String(GetLoc(_steps[_stepIndex]->OperationKey()).c_str()),
		ref new String(GetLoc(targetKey).c_str())));
	_announcing = true;
}

void BenchmarkRunner::RecordMemory()
{
	if (_stepIndex == 0)
	{
		return; // The first step only records the empty control every later sample is compared to.
	}

	const MemorySample current = ProcessMemory::Sample();
	const MemorySample& empty = _case->emptyMemory;
	map<BenchmarkMetric, double>& values = _case->result.values;
	values[BenchmarkMetric::AppMemoryPeak] = (max)(values[BenchmarkMetric::AppMemoryPeak], current.app - empty.app);
	values[BenchmarkMetric::HeapMemory] = _case->loadedMemory.heap - empty.heap;
}

void BenchmarkRunner::Finish()
{
	CompositionTarget::Rendering -= _renderingToken;
	_operationChanged(nullptr);
	_session.finishedAt = (ref new Windows::Globalization::Calendar())->GetDateTime().UniversalTime;
	_finished(_session);
}

#pragma endregion // 11. Private Methods