#pragma once

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Primitives
				{
					/// <summary>
					/// Defines the strict behavioral contract for clipboard and text selection commands required by custom text editors.
					/// Implementing this interface guarantees a deterministic and uniform API surface for fundamental copy-paste and selection operations across the framework.
					/// </summary>
					public interface class ITextEditorActions
					{
						// ==========================================
						// 1. Clipboard Operations
						// ==========================================
#pragma region 1. Clipboard Operations

						/// <summary>
						/// Excises the currently selected text from the document buffer and transfers it to the operating system clipboard.
						/// If no text is selected, the operation safely acts as a no-op.
						/// </summary>
						/// <exception cref="Platform::COMException">Thrown if the system clipboard is locked by another process.</exception>
						void ExecuteCut();

						/// <summary>
						/// Duplicates the currently selected text to the operating system clipboard without altering the document buffer.
						/// </summary>
						/// <exception cref="Platform::COMException">Thrown if the system clipboard is inaccessible.</exception>
						void ExecuteCopy();

						/// <summary>
						/// Retrieves text from the operating system clipboard and injects it at the active caret position.
						/// If text is currently selected, it is surgically replaced by the pasted payload.
						/// </summary>
						void ExecutePaste();

#pragma endregion

						// ==========================================
						// 2. Selection Operations
						// ==========================================
#pragma region 2. Selection Operations

						/// <summary>
						/// Selects the absolute entirety of the text contained within the editor buffer.
						/// </summary>
						void ExecuteSelectAll();

						/// <summary>
						/// Checks whether the editor currently maintains an active text selection spanning at least one character.
						/// </summary>
						/// <returns>True if a selection is active; otherwise, false.</returns>
						bool HasSelection();

#pragma endregion
					};
				}
			}
		}
	}
}