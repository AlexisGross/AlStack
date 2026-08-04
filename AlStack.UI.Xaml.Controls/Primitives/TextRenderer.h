#pragma once

// 1. Standard Library Includes
#include <functional>

// 2. Project Includes
#include "TextAnalysis/UnicodeAnalyzer.h"

// 3. Forward Declarations
// Forward declarations for the engine's core document models.
namespace AlStack { namespace Engine { namespace Document { class TextModel; class EditorState; } } }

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
					/// Encapsulates the high-performance DirectX (Win2D) rasterization pipeline.
					/// Responsible for translating abstract logical document models into physical screen geometry, executing the rendering passes for text layouts, selection highlight blocks, and the blinking caret.
					/// </summary>
					public ref class TextRenderer sealed
					{
						// ==========================================
						// 1. Lifecycle
						// ==========================================
#pragma region 1. Lifecycle

					public:

						/// <summary>
						/// Initializes a new instance of the TextRenderer class, preparing mathematical constants for the rasterization loop.
						/// </summary>
						TextRenderer();

#pragma endregion

						// ==========================================
						// 2. Constants
						// ==========================================
#pragma region 2. Constants

					internal:

						/// <summary>Minimum width to render a visual representation of a newline character.</summary>
						static constexpr float MinimumNewlineVisualWidth = 5.0f;
						/// <summary>Ratio used to scale newline width relative to font em-size.</summary>
						static constexpr float NewlineWidthScalingRatio = 0.25f;
						/// <summary>Anti-aliasing snapping offset for pixel-perfect rectangle rasterization.</summary>
						static constexpr float HalfPixelSnappingOffset = 0.5f;
						/// <summary>The default sub-pixel thickness of the caret line.</summary>
						static constexpr float DefaultCaretThickness = 1.0f;

#pragma endregion

						// ==========================================
						// 3. Internal Methods
						// ==========================================
#pragma region 3. Internal Methods

						/// <summary>
						/// Executes the primary rasterization loop, committing physical geometry and background primitives to the provided drawing session.
						/// The algorithm is highly optimized via virtualization, exclusively painting lines that intersect the specified visual clipping region.
						/// </summary>
						/// <param name="drawSession">The active Win2D drawing session.</param>
						/// <param name="model">The document model containing the raw text.</param>
						/// <param name="layoutProviderCallback">A callback to fetch Win2D TextLayout objects from the controller's cache.</param>
						/// <param name="renderRegion">The specific bounding box on the canvas that is currently visible and needs repainting.</param>
						/// <param name="lineHeight">The static vertical line height constraint.</param>
						/// <param name="textColor">The default unselected text color.</param>
						/// <param name="selectionColor">The background highlight color.</param>
						/// <param name="selectedTextColor">The font color applied to text inside the selection box.</param>
						/// <param name="isCaretVisible">Whether the caret should be painted in this frame.</param>
						/// <param name="editorState">The logic state holding the caret coordinates and selection bounds.</param>
						void Render(
							Microsoft::Graphics::Canvas::CanvasDrawingSession^ drawSession,
							const AlStack::Engine::Document::TextModel* model,
							std::function<Microsoft::Graphics::Canvas::Text::CanvasTextLayout^ (size_t)> layoutProviderCallback,
							Windows::Foundation::Rect renderRegion,
							float lineHeight,
							Windows::UI::Color textColor,
							Windows::UI::Color selectionColor,
							Windows::UI::Color selectedTextColor,
							bool isCaretVisible,
							const AlStack::Engine::Document::EditorState* editorState);

						/// <summary>
						/// Performs coordinate hit-testing to mathematically translate a physical screen point (such as a pointer click) back into a logical document coordinate (line and character indices).
						/// </summary>
						/// <param name="model">The document model.</param>
						/// <param name="layoutProviderCallback">The layout cache fetcher.</param>
						/// <param name="hitPoint">The physical X/Y coordinate.</param>
						/// <param name="lineHeight">The static vertical line height constraint.</param>
						/// <param name="outLineIndex">Populated with the resolved line index.</param>
						/// <param name="outCharacterIndex">Populated with the resolved character index.</param>
						/// <param name="resolveToCaret">Whether to round the hit-test to the nearest caret insertion point.</param>
						void GetPointerInfo(
							const AlStack::Engine::Document::TextModel* model,
							std::function<Microsoft::Graphics::Canvas::Text::CanvasTextLayout^ (size_t)> layoutProviderCallback,
							Windows::Foundation::Point hitPoint,
							float lineHeight,
							size_t& outLineIndex,
							size_t& outCharacterIndex,
							bool resolveToCaret = true);

#pragma endregion
					};
				}
			}
		}
	}
}