#include "pch.h"
// 1. Standard Library Includes
#include <algorithm>

// 2. Project Includes
#include "TextRenderer.h"
#include "Document/EditorState.h"
#include "Document/TextModel.h"

using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::TextAnalysis;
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
// 1. Lifecycle
// ==========================================
#pragma region 1. Lifecycle

TextRenderer::TextRenderer()
{
    // Initializes the text rendering engine.
}

#pragma endregion

// ==========================================
// 3. Internal Methods
// ==========================================
#pragma region 3. Internal Methods

void TextRenderer::Render(
    CanvasDrawingSession^ drawSession, 
    const TextModel* model, 
    function<CanvasTextLayout^(size_t)> layoutProviderCallback, 
    Rect renderRegion, 
    float lineHeight, 
    Color textColor, 
    Color selectionColor, 
    Color selectedTextColor, 
    bool isCaretVisible,
    const EditorState* editorState)
{
    // Clear the canvas area before executing the current drawing pass.
    drawSession->Clear(Colors::Transparent);
    
    // Determine the visible line range to optimize rendering operations.
    size_t renderStartLine = max(static_cast<size_t>(0), static_cast<size_t>(renderRegion.Top / lineHeight));
    size_t renderEndLine = min(model->GetLineCount() > 0 ? model->GetLineCount() - 1 : 0, static_cast<size_t>(renderRegion.Bottom / lineHeight));
    
    size_t startLine, startChar, endLine, endChar;
    editorState->GetNormalizedSelection(startLine, startChar, endLine, endChar);
    
    CanvasSolidColorBrush^ selectionTextBrush = ref new CanvasSolidColorBrush(drawSession, selectedTextColor);
    
    // Iterate exclusively over the lines intersecting the current visual viewport.
    for (size_t lineIndex = renderStartLine; lineIndex <= renderEndLine; ++lineIndex)
    {
        float visualPositionY = static_cast<float>(lineIndex) * lineHeight;
        const wstring& lineText = model->GetLine(lineIndex);
        
        CanvasTextLayout^ rowLayout = layoutProviderCallback(lineIndex);
        if (rowLayout == nullptr) continue;
        
        bool isSelectedLine = editorState->HasSelection() && lineIndex >= startLine && lineIndex <= endLine;

        if (isSelectedLine)
        {
            size_t lineLength = lineText.length();
            size_t blockStart = (lineIndex == startLine) ? startChar : 0;
            size_t blockEnd = (lineIndex == endLine) ? endChar : lineLength;
            size_t characterCount = blockEnd - blockStart;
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
                    if (lineIndex < endLine)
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
            else if (lineIndex < endLine && lineLength > 0)
            {
                Array<CanvasTextLayoutRegion>^ bounds = rowLayout->GetCharacterRegions(0, static_cast<int>(lineLength));
                if (bounds->Length > 0) rightMostX = bounds[bounds->Length - 1].LayoutBounds.Right;
            }

            // Render a visual indicator for trailing newline characters within the selection block.
            if (lineIndex < endLine)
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
        if (isCaretVisible && !editorState->HasSelection() && lineIndex == editorState->GetCaretLine())
        {
            float caretPositionX = 0.0f;
            if (editorState->GetCaretChar() > 0)
            {
                // [ASSUMED RISK]: Win2D (CanvasTextLayout) requires int32_t parameters. We assume that the character length 
                // per visual line will never exceed 2GB, so truncating size_t to int is safe.
                Array<CanvasTextLayoutRegion>^ caretBounds = rowLayout->GetCharacterRegions(0, static_cast<int>(editorState->GetCaretChar()));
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
    const TextModel* model, 
    function<CanvasTextLayout^(size_t)> layoutProviderCallback, 
    Point hitPoint, 
    float lineHeight, 
    size_t& outLineIndex, 
    size_t& outCharacterIndex,
    bool resolveToCaret)
{
    size_t maxLines = model->GetLineCount();
    
    // Resolve the raw vertical offset into a discrete logical line index.
    int hitLine = static_cast<int>(floor(hitPoint.Y / lineHeight));
    if (hitLine < 0) hitLine = 0;
    outLineIndex = min(static_cast<size_t>(hitLine), maxLines > 0 ? maxLines - 1 : 0);
    
    const wstring& lineText = model->GetLine(outLineIndex);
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
        
        size_t rawChar = outCharacterIndex;
        
        // Defensively snap the retrieved index to a valid grapheme boundary to prevent cursor splitting.
        if (rawChar > 0 && rawChar < lineText.length())
        {
            size_t prevBound = UnicodeAnalyzer::GetPreviousGraphemeBoundary(lineText, rawChar);
            size_t nextBound = UnicodeAnalyzer::GetNextGraphemeBoundary(lineText, prevBound);

            if (rawChar != prevBound && rawChar != nextBound)
            {
                outCharacterIndex = nextBound;
            }
        }
    }
}

#pragma endregion