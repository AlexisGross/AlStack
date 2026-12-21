#include "pch.h"

// 1. Related Header
#include "Views/BenchmarkResultsDialog.xaml.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkReport.h"
#include "TestUtilities.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::Text::UnitTests::Views;
using namespace AlStack::UnitTests::Utilities;
using namespace Platform;
using namespace Windows::UI::Text;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;

namespace
{
	/// <summary>Space between columns, in pixels.</summary>
	constexpr double ColumnSpacing = 16.0;

	/// <summary>Space above and below each row, in pixels.</summary>
	constexpr double RowSpacing = 2.0;
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BenchmarkResultsDialog::BenchmarkResultsDialog(const BenchmarkSession& session)
{
	InitializeComponent();
	if (session.cases.empty())
	{
		DescriptionText->Text = ref new String(GetLoc(L"Benchmark_Results_None").c_str());
		return;
	}

	DescriptionText->Text = BenchmarkReport::Description(session);
	AddRow(nullptr, ref new String(GetLoc(L"Benchmark_Results_Native").c_str()), ref new String(GetLoc(L"Benchmark_Results_AlStack").c_str()), FontWeights::SemiBold);
	for (const BenchmarkReportRow& row : BenchmarkReport::Rows(session))
	{
		AddRow(row.label, row.nativeValue, row.alStackValue, FontWeights::Normal);
	}
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void BenchmarkResultsDialog::AddRow(String^ label, String^ nativeValue, String^ alStackValue, Windows::UI::Text::FontWeight weight)
{
	const int row = static_cast<int>(ResultsGrid->RowDefinitions->Size);
	ResultsGrid->RowDefinitions->Append(ref new RowDefinition());

	String^ const texts[] = { label, nativeValue, alStackValue };
	int column = 0;
	for (String^ text : texts)
	{
		TextBlock^ cell = ref new TextBlock();
		cell->Text = text;
		cell->FontWeight = weight;
		cell->TextWrapping = column == 0 ? ::TextWrapping::Wrap : ::TextWrapping::NoWrap;
		cell->TextAlignment = column == 0 ? ::TextAlignment::Left : ::TextAlignment::Right;
		cell->Margin = Thickness(column == 0 ? 0.0 : ColumnSpacing, RowSpacing, 0.0, RowSpacing);
		Grid::SetRow(cell, row);
		Grid::SetColumn(cell, column++);
		ResultsGrid->Children->Append(cell);
	}
}

#pragma endregion // 11. Private Methods