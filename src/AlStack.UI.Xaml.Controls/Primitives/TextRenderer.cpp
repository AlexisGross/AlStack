#include "pch.h"

// 1. Related Header
#include "TextRenderer.h"

// 2. Standard Library Includes
#include <algorithm>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace Microsoft::Graphics::Canvas::Brushes;
using namespace Microsoft::Graphics::Canvas::Geometry;
using namespace Microsoft::Graphics::Canvas::Text;
using namespace Microsoft::Graphics::Canvas::UI::Xaml;
using namespace Microsoft::Graphics::Canvas;
using namespace Platform;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::UI;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

TextRenderer::TextRenderer()
{
	// Initializes the text rendering engine.
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

void TextRenderer::Render(
	CanvasDrawingSession^ drawSession,
	TextDocument^ document,
	function<CanvasTextLayout^(uint32_t)> layoutProviderCallback,
	Rect renderRegion,
	float lineHeight,
	Color textColor,
	Color selectionColor,
	Color selectedTextColor,
	bool isCaretVisible)
{
	// Clear the canvas area before executing the current drawing pass.
	drawSession->Clear(Colors::Transparent);

	const uint32_t totalLineCount = document->GetLineCount();

	// Determine the visible line range to optimize rendering operations.
	uint32_t renderStartLine = max(static_cast<uint32_t>(0), static_cast<uint32_t>(renderRegion.Top / lineHeight));
	uint32_t renderEndLine = min(totalLineCount > 0 ? totalLineCount - 1 : 0, static_cast<uint32_t>(renderRegion.Bottom / lineHeight));

	DocumentSelection selection = document->GetSelection();

	CanvasSolidColorBrush^ selectionTextBrush = ref new CanvasSolidColorBrush(drawSession, selectedTextColor);

	// Iterate exclusively over the lines intersecting the current visual viewport.
	for (uint32_t lineIndex = renderStartLine; lineIndex <= renderEndLine; ++lineIndex)
	{
		float visualPositionY = static_cast<float>(lineIndex) * lineHeight;
		String^ lineText = document->GetLineText(lineIndex);

		CanvasTextLayout^ rowLayout = layoutProviderCallback(lineIndex);
		if (rowLayout == nullptr) continue;

		bool isSelectedLine = selection.IsActive && lineIndex >= selection.StartLine && lineIndex <= selection.EndLine;

		if (isSelectedLine)
		{
			uint32_t lineLength = lineText->Length();
			uint32_t blockStart = (lineIndex == selection.StartLine) ? selection.StartCharacter : 0;
			uint32_t blockEnd = (lineIndex == selection.EndLine) ? selection.EndCharacter : lineLength;
			uint32_t characterCount = blockEnd - blockStart;
			float rightMostX = 0.0f;

			// Retain the original anti-aliasing mode to restore it later.
			CanvasAntialiasing originalAntialiasing = drawSession->Antialiasing;

			if (characterCount > 0 && blockStart < lineLength)
			{
				Array<CanvasTextLayoutRegion>^ blockRegions = rowLayout->GetCharacterRegions(static_cast<int>(blockStart), static_cast<int>(characterCount));

				// Disable anti-aliasing to render crisp selection rectangles.
				drawSession->Antialiasing = CanvasAntialiasing::Aliased;

				for (uint32 regionIndex = 0; regionIndex < blockRegions->Length; ++regionIndex)
				{
					Rect highlightRectangle = blockRegions[regionIndex].LayoutBounds;
					if (lineIndex < selection.EndLine)
					{
						float currentRight = highlightRectangle.X + highlightRectangle.Width;
						if (currentRight > rightMostX) rightMostX = currentRight;
					}

					// Snap the rectangle vertically to prevent sub-pixel blurring.
					Rect snappedRect(highlightRectangle.X, visualPositionY, highlightRectangle.Width, lineHeight);
					drawSession->FillRectangle(snappedRect, selectionColor);
				}
				drawSession->Antialiasing = originalAntialiasing;
			}
			else if (lineIndex < selection.EndLine && lineLength > 0)
			{
				Array<CanvasTextLayoutRegion>^ bounds = rowLayout->GetCharacterRegions(0, static_cast<int>(lineLength));
				if (bounds->Length > 0) rightMostX = bounds[bounds->Length - 1].LayoutBounds.Right;
			}

			// Render a visual indicator for trailing newline characters within the selection block.
			if (lineIndex < selection.EndLine)
			{
				drawSession->Antialiasing = CanvasAntialiasing::Aliased;
				float newlineWidth = max(MinimumNewlineVisualWidth, lineHeight * NewlineWidthScalingRatio);
				Rect newlineRect(rightMostX, visualPositionY, newlineWidth, lineHeight);
				drawSession->FillRectangle(newlineRect, selectionColor);
				drawSession->Antialiasing = originalAntialiasing;
			}

			// Draw the underlying unselected text.
			drawSession->DrawTextLayout(rowLayout, 0.0f, visualPositionY, textColor);

			// Overlay the selected text using a geometry clip to restrict the color change strictly to the selected bounds.
			if (characterCount > 0 && blockStart < lineLength)
			{
				Array<CanvasTextLayoutRegion>^ blockRegions = rowLayout->GetCharacterRegions(static_cast<int>(blockStart), static_cast<int>(characterCount));
				for (uint32 regionIndex = 0; regionIndex < blockRegions->Length; ++regionIndex)
				{
					Rect clipRect = blockRegions[regionIndex].LayoutBounds;
					clipRect.Y = visualPositionY;
					clipRect.Height = lineHeight;

					CanvasGeometry^ clipGeometry = CanvasGeometry::CreateRectangle(drawSession, clipRect);
					CanvasActiveLayer^ clipLayer = drawSession->CreateLayer(1.0f, clipGeometry);
					drawSession->DrawTextLayout(rowLayout, 0.0f, visualPositionY, selectionTextBrush);
					delete clipLayer;
				}
			}
		}
		else
		{
			// Standard rendering path for lines completely devoid of selection.
			drawSession->DrawTextLayout(rowLayout, 0.0f, visualPositionY, textColor);
		}

		// Render the blinking caret if active and no selection is present.
		if (isCaretVisible && !selection.IsActive && lineIndex == document->CaretLine)
		{
			float caretPositionX = 0.0f;
			if (document->CaretCharacter > 0)
			{
				// [ASSUMED RISK]: Win2D (CanvasTextLayout) requires int32_t parameters. We assume that the character length
				// per visual line will never exceed 2GB, so truncating size_t to int is safe.
				Array<CanvasTextLayoutRegion>^ caretBounds = rowLayout->GetCharacterRegions(0, static_cast<int>(document->CaretCharacter));
				if (caretBounds->Length > 0)
				{
					caretPositionX = caretBounds[caretBounds->Length - 1].LayoutBounds.Right;
				}
			}

			// Snap the caret coordinates to ensure a crisp, pixel-perfect 1px line.
			float crispPositionX = floor(caretPositionX) + HalfPixelSnappingOffset;
			float crispTopY = floor(visualPositionY);
			float crispBottomY = floor(visualPositionY + lineHeight);

			drawSession->DrawLine(crispPositionX, crispTopY, crispPositionX, crispBottomY, textColor, DefaultCaretThickness);
		}
	}
}

void TextRenderer::GetPointerInfo(
	TextDocument^ document,
	function<CanvasTextLayout^(uint32_t)> layoutProviderCallback,
	Point hitPoint,
	float lineHeight,
	uint32_t& outLineIndex,
	uint32_t& outCharacterIndex,
	bool resolveToCaret)
{
	uint32_t maxLines = document->GetLineCount();

	// Resolve the raw vertical offset into a discrete logical line index.
	int hitLine = static_cast<int>(floor(hitPoint.Y / lineHeight));
	if (hitLine < 0) hitLine = 0;
	outLineIndex = min(static_cast<uint32_t>(hitLine), maxLines > 0 ? maxLines - 1 : 0);

	String^ lineText = document->GetLineText(outLineIndex);
	CanvasTextLayout^ textLayout = layoutProviderCallback(outLineIndex);
	if (textLayout == nullptr)
	{
		outCharacterIndex = 0;
		return;
	}

	CanvasTextLayoutRegion hitRegion;
	bool trailingHit = false;

	// Execute a hit test against the physical Win2D layout to resolve the character offset.
	textLayout->HitTest(static_cast<float>(hitPoint.X), 0.0f, &hitRegion, &trailingHit);

	outCharacterIndex = hitRegion.CharacterIndex;

	if (resolveToCaret)
	{
		if (trailingHit) outCharacterIndex++;

		// Defensively snap the retrieved index to a valid grapheme boundary to prevent cursor splitting.
		if (outCharacterIndex > 0 && outCharacterIndex < lineText->Length())
		{
			outCharacterIndex = document->SnapToGraphemeBoundary(outLineIndex, outCharacterIndex);
		}
	}
}

#pragma endregion // 10. Internal Methods