#pragma once

// 1. Standard Library Includes
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "TextAnalysis/IGraphemeProvider.h"

// 4. Forward Declarations
namespace AlStack
{
	namespace Text
	{
		ref class TextDocument;
	}
}

namespace AlStack
{
	namespace Text
	{
		namespace Internal
		{
			/// <summary>
			/// Native adapter that implements the engine's grapheme provider contract on behalf of a <see cref="AlStack::Text::TextDocument"/>.
			/// </summary>
			/// <remarks>
			/// Complex-script text is delegated to the document's external <see cref="AlStack::Text::ITextShapingProvider"/> when one is attached
			/// and returns a valid boundary sequence; in every other case the boundaries are computed algorithmically by
			/// <c>AlStack::Text::Native::UnicodeAnalyzer</c>. The owning document is held through a weak reference because the document owns
			/// this bridge; a strong reference would form a reference cycle and keep the document alive forever.
			/// </remarks>
			class TextDocumentGraphemeBridge final : public AlStack::Text::Native::IGraphemeProvider
			{
				// ==========================================
				// 3. Fields
				// ==========================================
#pragma region 3. Fields

			private:

				/// <summary>Weak reference to the owning document, which supplies the optional external shaping provider.</summary>
				Platform::WeakReference _ownerDocument;

#pragma endregion // 3. Fields

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle

			public:

				/// <summary>
				/// Initializes a new instance of the <see cref="TextDocumentGraphemeBridge"/> class bound to its owning document.
				/// </summary>
				/// <param name="ownerDocument">The document that owns this bridge and supplies the external shaping provider.</param>
				explicit TextDocumentGraphemeBridge(AlStack::Text::TextDocument^ ownerDocument);

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 8. Explicit Interface Implementations
				// ==========================================
#pragma region 8. Explicit Interface Implementations

			public:

				/// <summary>
				/// Computes the zero-based UTF-16 indices of every grapheme cluster boundary in <paramref name="text"/>.
				/// </summary>
				/// <param name="text">The single logical line to analyze.</param>
				/// <param name="outBoundaries">
				/// Receives a strictly ascending sequence whose first element is 0 and whose last element is <c>text.length()</c> (a single 0 for empty text).
				/// Its previous contents are replaced.
				/// </param>
				/// <exception cref="std::bad_alloc">Thrown if the boundary buffer cannot grow.</exception>
				/// <remarks>Time: O(N) for the algorithmic path; the external path adds the provider's own cost plus an O(N) validation.</remarks>
				void GetGraphemeBoundaries(std::wstring_view text, std::vector<size_t>& outBoundaries) override;

#pragma endregion // 8. Explicit Interface Implementations

				// ==========================================
				// 11. Private Methods
				// ==========================================
#pragma region 11. Private Methods

			private:

				/// <summary>Computes the boundaries algorithmically through <c>AlStack::Text::Native::UnicodeAnalyzer</c>.</summary>
				/// <param name="text">The non-empty text to analyze.</param>
				/// <param name="outBoundaries">Receives the boundaries; it must be empty on entry.</param>
				static void AppendAlgorithmicBoundaries(std::wstring_view text, std::vector<size_t>& outBoundaries);

				/// <summary>Attempts to obtain the boundaries from the external shaping provider.</summary>
				/// <param name="text">The non-empty complex-script text to analyze.</param>
				/// <param name="outBoundaries">Receives the boundaries when the method succeeds; it must be empty on entry and is left empty on failure.</param>
				/// <returns><c>true</c> if a provider is attached and returned a sequence that satisfies the contract; otherwise, <c>false</c>.</returns>
				bool TryAppendProviderBoundaries(std::wstring_view text, std::vector<size_t>& outBoundaries);

#pragma endregion // 11. Private Methods
			};
		}
	}
}