#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			/// <summary>
			/// Owns the mutable text content of a document as a contiguous sequence of logical UTF-16 lines that never contain newline characters.
			/// </summary>
			/// <remarks>
			/// Invariant: the model always holds at least one line. Coordinates are zero-based (line, UTF-16 code unit) pairs; the model performs no grapheme validation.
			/// Preconditions are enforced with debug assertions only, so out-of-range coordinates are undefined behavior in release builds. The type is not thread-safe.
			/// </remarks>
			class TextModel
			{

				// ==========================================
				// 3. Fields
				// ==========================================
#pragma region 3. Fields

			private:

				/// <summary>
				/// The contiguous dynamic array encapsulating the individual logical lines of text within the document.
				/// </summary>
				std::vector<std::wstring> _textLines;

#pragma endregion // 3. Fields

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Initializes a new instance of the TextModel class.
				/// The model is deterministically initialized with a single, empty line to represent a blank document state.
				/// </summary>
				TextModel();

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Retrieves an immutable, constant reference to the underlying wide string data of a specific logical line.
				/// </summary>
				/// <param name="index">The zero-based index of the line to retrieve. Precondition: less than <see cref="GetLineCount"/>.</param>
				/// <returns>A constant reference to the line's text, without its newline sequence. It is invalidated by the next mutation.</returns>
				/// <remarks>Time: O(1).</remarks>
				[[nodiscard]] const std::wstring& GetLine(size_t index) const;

				/// <summary>
				/// Retrieves the total count of physical lines currently held within the document model.
				/// A document strictly contains at least one line, even in an empty state.
				/// </summary>
				/// <returns>The total line count.</returns>
				[[nodiscard]] size_t GetLineCount() const noexcept;


				/// <summary>
				/// Injects a block of text into the document buffer at the specified logical coordinates.
				/// The operation automatically parses and splits the incoming payload across multiple lines if newline sequences are detected.
				/// </summary>
				/// <param name="line">The target line index where insertion begins. Precondition: less than <see cref="GetLineCount"/>.</param>
				/// <param name="character">The target character index within the line. Precondition: not greater than the line length.</param>
				/// <param name="newText">The text to insert. CR, LF and CRLF sequences each start a new line. It must not alias the model's own storage.</param>
				/// <param name="outEndLine">Populated with the line index where the insertion concluded.</param>
				/// <param name="outEndChar">Populated with the character index where the insertion concluded.</param>
				/// <exception cref="std::bad_alloc">Thrown if line storage cannot be allocated.</exception>
				/// <remarks>Time: O(M + L + K), where M is the inserted length, L the length of the target line and K the number of lines after it (vector shift).</remarks>
				void InsertText(size_t line, size_t character, std::wstring_view newText, size_t& outEndLine, size_t& outEndChar);

				/// <summary>
				/// Erases a contiguous span of text from the document bounded by the specified start and end coordinates.
				/// The operation automatically merges the remaining text fragments on adjacent lines if the deletion spans across line breaks.
				/// </summary>
				/// <param name="startLine">The line index where the deletion begins.</param>
				/// <param name="startChar">The character index where the deletion begins.</param>
				/// <param name="endLine">The line index where the deletion ends. Precondition: not less than <paramref name="startLine"/> and less than <see cref="GetLineCount"/>.</param>
				/// <param name="endChar">The exclusive character index where the deletion ends. When both coordinates share a line it must not be less than <paramref name="startChar"/>.</param>
				/// <remarks>Time: O(L + K), where L is the length of the merged lines and K the number of lines after the deleted span. Never throws once the preconditions hold.</remarks>
				void DeleteText(size_t startLine, size_t startChar, size_t endLine, size_t endChar);

#pragma endregion // 6. Public Methods

			};
		}
	}
}