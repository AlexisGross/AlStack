#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>
#include <vector>

namespace AlStack
{
	namespace Engine
	{
		namespace Document
		{
			/// <summary>
			/// Serves as the immutable data source representing the physical text content of the document.
			/// Encapsulates text storage as a contiguous collection of discrete, wide-string logical lines.
			/// </summary>
			class TextModel
			{
				// ==========================================
				// 1. Lifecycle
				// ==========================================
#pragma region 1. Lifecycle

			public:

				/// <summary>
				/// Initializes a new instance of the TextModel class.
				/// The model is deterministically initialized with a single, empty line to represent a blank document state.
				/// </summary>
				TextModel();

#pragma endregion

				// ==========================================
				// 2. Data Retrieval
				// ==========================================
#pragma region 2. Data Retrieval

				/// <summary>
				/// Retrieves an immutable, constant reference to the underlying wide string data of a specific logical line.
				/// </summary>
				/// <param name="index">The zero-based index of the line to retrieve.</param>
				/// <returns>A constant reference to the wide string containing the line's text.</returns>
				[[nodiscard]] const std::wstring& GetLine(size_t index) const;

				/// <summary>
				/// Retrieves the total count of physical lines currently held within the document model.
				/// A document strictly contains at least one line, even in an empty state.
				/// </summary>
				/// <returns>The total line count.</returns>
				[[nodiscard]] size_t GetLineCount() const noexcept;

#pragma endregion

				// ==========================================
				// 3. Document Mutations
				// ==========================================
#pragma region 3. Document Mutations

				/// <summary>
				/// Injects a block of text into the document buffer at the specified logical coordinates.
				/// The operation automatically parses and splits the incoming payload across multiple lines if newline sequences are detected.
				/// </summary>
				/// <param name="line">The target line index where insertion begins.</param>
				/// <param name="character">The target character index within the line.</param>
				/// <param name="newText">The raw text string to inject.</param>
				/// <param name="outEndLine">Populated with the line index where the insertion concluded.</param>
				/// <param name="outEndChar">Populated with the character index where the insertion concluded.</param>
				void InsertText(size_t line, size_t character, std::wstring_view newText, size_t& outEndLine, size_t& outEndChar);

				/// <summary>
				/// Erases a contiguous span of text from the document bounded by the specified start and end coordinates.
				/// The operation automatically merges the remaining text fragments on adjacent lines if the deletion spans across line breaks.
				/// </summary>
				/// <param name="startLine">The line index where the deletion begins.</param>
				/// <param name="startChar">The character index where the deletion begins.</param>
				/// <param name="endLine">The line index where the deletion ends.</param>
				/// <param name="endChar">The character index where the deletion ends.</param>
				void DeleteText(size_t startLine, size_t startChar, size_t endLine, size_t endChar);

#pragma endregion

				// ==========================================
				// 4. Private Fields
				// ==========================================
#pragma region 4. Private Fields

			private:
				
				/// <summary>
				/// The contiguous dynamic array encapsulating the individual logical lines of text within the document.
				/// </summary>
				std::vector<std::wstring> _textLines;

#pragma endregion
			};
		}
	}
}