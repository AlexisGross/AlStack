#include "pch.h"

// 1. Standard Library Includes
#include <cassert>

// 2. Project Includes
#include "LineOffsetIndexer.h"

using namespace AlStack::Engine::Document;
using namespace std;

// ==========================================
// 1. Lifecycle
// ==========================================
#pragma region 1. Lifecycle

LineOffsetIndexer::LineOffsetIndexer()
{
    // Initialize the root node of the Fenwick tree with zero cumulative length.
    _cumulativeLengthTree.push_back(0);
}

#pragma endregion

// ==========================================
// 2. Initialization & Rebuilding
// ==========================================
#pragma region 2. Initialization & Rebuilding

void LineOffsetIndexer::Initialize(size_t totalLineCount)
{
    // Allocate the underlying array for the tree, padded by 1 for 1-based indexing.
    _cumulativeLengthTree.assign(totalLineCount + 1, 0);
}

void LineOffsetIndexer::RebuildFromLengths(const vector<size_t>& lineLengths, size_t newlineCharacterLength)
{
    const size_t totalLines = lineLengths.size();
    
    // Resize and clear the cumulative length tree to match the required line count.
    _cumulativeLengthTree.assign(totalLines + 1, 0);

    for (size_t lineIndex = 0; lineIndex < totalLines; ++lineIndex)
    {
        // Calculate the physical length of the line including the newline sequence.
        size_t currentLineFullLength = lineLengths[lineIndex] + (lineIndex < (totalLines - 1) ? newlineCharacterLength : 0);
        size_t treeIndex = lineIndex + 1;

        // Apply O(N) Fenwick tree construction algorithm
        _cumulativeLengthTree[treeIndex] += currentLineFullLength;
        size_t parentIndex = treeIndex + (treeIndex & (-static_cast<ptrdiff_t>(treeIndex)));
        if (parentIndex <= totalLines)
        {
            _cumulativeLengthTree[parentIndex] += _cumulativeLengthTree[treeIndex];
        }
    }
}

#pragma endregion

// ==========================================
// 3. Offset Mutations
// ==========================================
#pragma region 3. Offset Mutations

void LineOffsetIndexer::AddLengthDelta(size_t targetLineIndex, ptrdiff_t characterDelta)
{
    assert(targetLineIndex < _cumulativeLengthTree.size() - 1 && "targetLineIndex is out of bounds");
    size_t treeIndex = targetLineIndex + 1;
    const size_t treeCapacity = _cumulativeLengthTree.size();

    // Propagate the length variation upwards to affect all subsequent line offsets.
    while (treeIndex < treeCapacity)
    {
        _cumulativeLengthTree[treeIndex] += characterDelta;
        treeIndex += treeIndex & (-static_cast<ptrdiff_t>(treeIndex));
    }
}

#pragma endregion

// ==========================================
// 4. Queries
// ==========================================
#pragma region 4. Queries

size_t LineOffsetIndexer::GetAbsoluteOffset(size_t targetLineIndex) const
{
    assert(targetLineIndex < _cumulativeLengthTree.size() && "targetLineIndex exceeds fenwick tree capacity");
    size_t accumulatedOffset = 0;
    size_t treeIndex = targetLineIndex;

    // Traverse the Fenwick tree downwards to calculate the exact absolute offset.
    while (treeIndex > 0)
    {
        accumulatedOffset += _cumulativeLengthTree[treeIndex];
        treeIndex -= treeIndex & (-static_cast<ptrdiff_t>(treeIndex));
    }

    return accumulatedOffset;
}

size_t LineOffsetIndexer::GetLineIndexFromOffset(size_t targetCharacterOffset) const
{
    assert(_cumulativeLengthTree.size() > 0 && "Fenwick tree is uninitialized");
    size_t lineIndex = 0;
    const size_t treeCapacity = _cumulativeLengthTree.size();

    // Perform an optimized binary lifting over the Fenwick tree to locate the line.
    for (size_t bitMask = 1ULL << 30; bitMask != 0; bitMask >>= 1)
    {
        size_t nextCandidateIndex = lineIndex + bitMask;
        if (nextCandidateIndex < treeCapacity && targetCharacterOffset >= _cumulativeLengthTree[nextCandidateIndex])
        {
            lineIndex = nextCandidateIndex;
            targetCharacterOffset -= _cumulativeLengthTree[lineIndex];
        }
    }

    // Clamp the resulting index to ensure it falls within the valid range of lines.
    if (treeCapacity > 1 && lineIndex >= treeCapacity - 1)
    {
        lineIndex = treeCapacity - 2;
    }

    return lineIndex;
}

#pragma endregion