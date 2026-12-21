#pragma once

// 1. Standard Library Includes
#include <string>
#include <vector>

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
				/// Text used by the tests. All its lines have the same content, which mixes emoji, joined sequences (ZWJ), Arabic and Japanese, followed by the number of the line.
				/// Positions are offsets in UTF-16 code units from the start of the text, the unit both controls use for selections.
				/// </summary>
				class BenchmarkDocument final
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Offset of the first character of each line. One extra entry at the end holds the length of the text, so the end of the last line can be found like any other.
					/// </summary>
					std::vector<int> _lineStarts;

					/// <summary>
					/// The whole text in UTF-16. Every line, including the last one, ends with "\n".
					/// </summary>
					std::wstring _characters;

					/// <summary>
					/// The same text as a WinRT string. It is created once so that the conversion is not part of the time measured.
					/// </summary>
					Platform::String^ _text;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Generates the text.
					/// </summary>
					/// <param name="lineCount">Number of lines to generate. Must be at least 1.</param>
					/// <remarks>Time and space complexity: O(n), where n is <paramref name="lineCount"/>.</remarks>
					explicit BenchmarkDocument(int lineCount);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns the whole text, ready to be assigned to a control.
					/// </summary>
					/// <returns>The text. Every call returns the same instance.</returns>
					Platform::String^ Text() const;

					/// <summary>
					/// Returns how many lines the text has.
					/// </summary>
					/// <returns>The number of lines, without the empty one after the last line break.</returns>
					int LineCount() const;

					/// <summary>
					/// Returns the position where a line starts.
					/// </summary>
					/// <param name="line">Number of the line, from 1 to <c>LineCount</c>.</param>
					/// <returns>Offset, in UTF-16 code units, of the first character of the line.</returns>
					/// <exception cref="std::out_of_range">Thrown if the text has no such line.</exception>
					int LineStart(int line) const;

					/// <summary>
					/// Returns the position where the content of a line ends.
					/// </summary>
					/// <param name="line">Number of the line, from 1 to <c>LineCount</c>.</param>
					/// <returns>Offset, in UTF-16 code units, of the "\n" that ends the line.</returns>
					/// <exception cref="std::out_of_range">Thrown if the text has no such line.</exception>
					int LineEnd(int line) const;

					/// <summary>
					/// Returns the content of a line.
					/// </summary>
					/// <param name="line">Number of the line, from 1 to <c>LineCount</c>.</param>
					/// <returns>A new string with the content of the line, without its line break.</returns>
					/// <exception cref="std::out_of_range">Thrown if the text has no such line.</exception>
					Platform::String^ LineContent(int line) const;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}