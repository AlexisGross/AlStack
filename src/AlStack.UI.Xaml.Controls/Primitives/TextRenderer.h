#pragma once

// 1. Standard Library Includes
#include <functional>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations
// AlStack::Text::TextDocument is consumed through the referenced component metadata.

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
						// 2. Constants and Static Fields
						// ==========================================
#pragma region 2. Constants and Static Fields

					internal:

						/// <summary>Minimum width to render a visual representation of a newline character.</summary>
						static constexpr float MinimumNewlineVisualWidth = 5.0f;
						/// <summary>Ratio used to scale newline width relative to font em-size.</summary>
						static constexpr float NewlineWidthScalingRatio = 0.25f;
						/// <summary>Anti-aliasing snapping offset for pixel-perfect rectangle rasterization.</summary>
						static constexpr float HalfPixelSnappingOffset = 0.5f;
						/// <summary>The default sub-pixel thickness of the caret line.</summary>
						static constexpr float DefaultCaretThickness = 1.0f;

#pragma endregion // 2. Constants and Static Fields

						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					public:

						/// <summary>
						/// Initializes a new instance of the TextRenderer class, preparing mathematical constants for the rasterization loop.
						/// </summary>
						TextRenderer();

#pragma endregion // 4. Lifecycle

						// ==========================================
						// 10. Internal Methods
						// ==========================================
#pragma region 10. Internal Methods
					internal:

						/// <summary>
						/// Executes the primary rasterization loop, committing physical geometry and background primitives to the provided drawing session.
						/// The algorithm is highly optimized via virtualization, exclusively painting lines that intersect the specified visual clipping region.
						/// </summary>
						/// <param name="drawSession">The active Win2D drawing session.</param>
						/// <param name="document">The text document supplying content, selection, and caret state.</param>
						/// <param name="layoutProviderCallback">A callback to fetch Win2D TextLayout objects from the controller's cache.</param>
						/// <param name="renderRegion">The specific bounding box on the canvas that is currently visible and needs repainting.</param>
						/// <param name="lineHeight">The static vertical line height constraint.</param>
						/// <param name="textColor">The default unselected text color.</param>
						/// <param name="selectionColor">The background highlight color.</param>
						/// <param name="selectedTextColor">The font color applied to text inside the selection box.</param>
						/// <param name="isCaretVisible">Whether the caret should be painted in this frame.</param>
						void Render(
							Microsoft::Graphics::Canvas::CanvasDrawingSession^ drawSession,
							AlStack::Text::TextDocument^ document,
							std::function<Microsoft::Graphics::Canvas::Text::CanvasTextLayout^ (uint32_t)> layoutProviderCallback,
							Windows::Foundation::Rect renderRegion,
							float lineHeight,
							Windows::UI::Color textColor,
							Windows::UI::Color selectionColor,
							Windows::UI::Color selectedTextColor,
							bool isCaretVisible);

						/// <summary>
						/// Performs coordinate hit-testing to mathematically translate a physical screen point (such as a pointer click) back into a logical document coordinate (line and character indices).
						/// </summary>
						/// <param name="document">The text document supplying content and grapheme analysis.</param>
						/// <param name="layoutProviderCallback">The layout cache fetcher.</param>
						/// <param name="hitPoint">The physical X/Y coordinate.</param>
						/// <param name="lineHeight">The static vertical line height constraint.</param>
						/// <param name="outLineIndex">Populated with the resolved line index.</param>
						/// <param name="outCharacterIndex">Populated with the resolved character index.</param>
						/// <param name="resolveToCaret">Whether to round the hit-test to the nearest caret insertion point.</param>
						void GetPointerInfo(
							AlStack::Text::TextDocument^ document,
							std::function<Microsoft::Graphics::Canvas::Text::CanvasTextLayout^ (uint32_t)> layoutProviderCallback,
							Windows::Foundation::Point hitPoint,
							float lineHeight,
							uint32_t& outLineIndex,
							uint32_t& outCharacterIndex,
							bool resolveToCaret = true);

#pragma endregion // 10. Internal Methods
					};
				}
			}
		}
	}
}