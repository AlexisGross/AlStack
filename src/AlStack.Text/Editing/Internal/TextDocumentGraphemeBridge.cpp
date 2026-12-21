#include "pch.h"

// 1. Related Header
#include "Editing/Internal/TextDocumentGraphemeBridge.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "Editing/TextDocument.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

using namespace AlStack::Text;
using namespace Platform;
using namespace std;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

::Internal::TextDocumentGraphemeBridge::TextDocumentGraphemeBridge(TextDocument^ ownerDocument) :
	_ownerDocument(ownerDocument)
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 8. Explicit Interface Implementations
// ==========================================
#pragma region 8. Explicit Interface Implementations

void ::Internal::TextDocumentGraphemeBridge::GetGraphemeBoundaries(wstring_view text, vector<size_t>& outBoundaries)
{
	outBoundaries.clear();

	if (text.empty())
	{
		outBoundaries.push_back(0);
		return;
	}

	if (::Native::UnicodeAnalyzer::IsComplexScript(text) && TryAppendProviderBoundaries(text, outBoundaries))
	{
		return;
	}

	AppendAlgorithmicBoundaries(text, outBoundaries);
}

#pragma endregion // 8. Explicit Interface Implementations

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void ::Internal::TextDocumentGraphemeBridge::AppendAlgorithmicBoundaries(wstring_view text, vector<size_t>& outBoundaries)
{
	outBoundaries.push_back(0);
	size_t currentIndex = 0;
	const size_t length = text.length();
	while (currentIndex < length)
	{
		currentIndex = ::Native::UnicodeAnalyzer::GetNextGraphemeBoundary(text, currentIndex);
		outBoundaries.push_back(currentIndex);
	}
}

bool ::Internal::TextDocumentGraphemeBridge::TryAppendProviderBoundaries(wstring_view text, vector<size_t>& outBoundaries)
{
	TextDocument^ ownerDocument = _ownerDocument.Resolve<TextDocument>();
	if (ownerDocument == nullptr)
	{
		return false;
	}

	ITextShapingProvider^ shapingProvider = ownerDocument->GetShapingProvider();
	if (shapingProvider == nullptr)
	{
		return false;
	}

	String^ managedText = ref new String(text.data(), static_cast<unsigned int>(text.length()));
	Array<int>^ managedBoundaries = shapingProvider->GetGraphemeBoundaries(managedText);
	if (managedBoundaries == nullptr || managedBoundaries->Length < 2)
	{
		return false;
	}

	// The provider is external code: accept its output only if it honors the engine contract
	// (first boundary 0, strictly ascending, last boundary equal to the text length).
	const size_t length = text.length();
	outBoundaries.reserve(managedBoundaries->Length);
	for (unsigned int boundaryIndex = 0; boundaryIndex < managedBoundaries->Length; ++boundaryIndex)
	{
		const int boundary = managedBoundaries[boundaryIndex];
		const bool isFirst = boundaryIndex == 0;
		const bool isValid = boundary >= 0
			&& static_cast<size_t>(boundary) <= length
			&& (isFirst ? boundary == 0 : static_cast<size_t>(boundary) > outBoundaries.back());
		if (!isValid)
		{
			outBoundaries.clear();
			return false;
		}
		outBoundaries.push_back(static_cast<size_t>(boundary));
	}

	if (outBoundaries.back() != length)
	{
		outBoundaries.clear();
		return false;
	}
	return true;
}

#pragma endregion // 11. Private Methods