#include "pch.h"

// 1. Related Header
#include "MainPage.xaml.h"

// 2. Standard Library Includes
#include <memory>
#include <vector>

// 3. Platform Includes
#include <ppltasks.h>

// 4. Project Includes
#include "Benchmark/AlStackTextBoxAdapter.h"
#include "Benchmark/BenchmarkDocument.h"
#include "Benchmark/BenchmarkRunner.h"
#include "Benchmark/BenchmarkSettings.h"
#include "Benchmark/BenchmarkStore.h"
#include "Benchmark/NativeTextBoxAdapter.h"
#include "Views/BenchmarkResultsDialog.xaml.h"
#include "Views/UiMonitor.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::Text::UnitTests::Views;
using namespace concurrency;
using namespace Platform;
using namespace std;
using namespace Windows::UI::Xaml;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

MainPage::MainPage()
{
	InitializeComponent();
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void MainPage::Page_Loaded(Object^ sender, RoutedEventArgs^ e)
{
#ifndef TESTING
	_uiMonitor = ref new UiMonitor(DisplayRefreshRateText, DisplayResolutionText, WindowFpsText);

	_uiMonitor->Start();
	DisplayRefreshRateBox->Visibility = ::Visibility::Visible;
	WindowFpsBox->Visibility = ::Visibility::Visible;
	AppBarButtonBenchmark->Visibility = ::Visibility::Visible;
	AppBarButtonShowMetrics->Visibility = ::Visibility::Visible;

	if constexpr (Settings::AutoStart)
	{
		StartBenchmark();
	}
	else
	{
		// Text to try both controls by hand; the native one stops drawing past line 12,109.
		constexpr int AlStackLines = 50000;
		constexpr int NativeLines = 12500;
		NativeTextBox->Text = BenchmarkDocument(NativeLines).Text();
		CustomTextBox->Text = BenchmarkDocument(AlStackLines).Text();
	}
#endif // !TESTING
}

void MainPage::AppBarButtonBenchmark_Click(Object^ sender, RoutedEventArgs^ e)
{
	StartBenchmark();
}

void MainPage::AppBarButtonShowMetrics_Click(Object^ sender, RoutedEventArgs^ e)
{
	SetButtonsEnabled(false);
	BenchmarkStore::LoadAsync().then([this](BenchmarkSession session)
	{
		SetButtonsEnabled(true);
		(ref new BenchmarkResultsDialog(session))->ShowAsync();
	}, task_continuation_context::use_current());
}

void MainPage::StartBenchmark()
{
	SetButtonsEnabled(false);
	const vector<shared_ptr<ITextBoxAdapter>> textBoxes =
	{
		make_shared<AlStackTextBoxAdapter>(CustomTextBox),
		make_shared<NativeTextBoxAdapter>(NativeTextBox)
	};
	_benchmark = ref new BenchmarkRunner(textBoxes,
		[this](String^ operation) { ShowOperation(operation); },
		[this](const BenchmarkSession& session)
	{
		BenchmarkStore::SaveAsync(session).then([this]() { SetButtonsEnabled(true); }, task_continuation_context::use_current());
	});
	_benchmark->Start();
}

void MainPage::SetButtonsEnabled(bool enabled)
{
	AppBarButtonBenchmark->IsEnabled = enabled;
	AppBarButtonShowMetrics->IsEnabled = enabled;
}

void MainPage::ShowOperation(String^ operation)
{
	OperationText->Text = operation;
	OperationBox->Visibility = operation->IsEmpty() ? ::Visibility::Collapsed : ::Visibility::Visible;
}

#pragma endregion // 11. Private Methods