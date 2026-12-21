#include "pch.h"

// 1. Related Header
#include "LineOffsetIndexer.h"

// 2. Standard Library Includes
#include <limits>
#include <stdexcept>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::Native::Internal;
using namespace std;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

LineOffsetIndexer::LineOffsetIndexer()
{
	// Initialize the root node of the Fenwick tree with zero cumulative length.
	_cumulativeLengthTree.push_back(0);
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

void LineOffsetIndexer::Initialize(size_t totalLineCount)
{
	if (totalLineCount == numeric_limits<size_t>::max())
	{
		throw length_error("The requested line count cannot be represented by the Fenwick tree.");
	}

	// Allocate the underlying array for the tree, padded by 1 for 1-based indexing.
	_cumulativeLengthTree.assign(totalLineCount + 1, 0);
}

void LineOffsetIndexer::RebuildFromLengths(const vector<size_t>& lineLengths, size_t newlineCharacterLength)
{
	const size_t totalLines = lineLengths.size();
	if (totalLines == numeric_limits<size_t>::max())
	{
		throw length_error("The requested line count cannot be represented by the Fenwick tree.");
	}

	// Resize and clear the cumulative length tree to match the required line count.
	_cumulativeLengthTree.assign(totalLines + 1, 0);

	for (size_t lineIndex = 0; lineIndex < totalLines; ++lineIndex)
	{
		// Calculate the physical length of the line including the newline sequence.
		const size_t newlineLength = lineIndex < (totalLines - 1) ? newlineCharacterLength : 0;
		if (lineLengths[lineIndex] > numeric_limits<size_t>::max() - newlineLength)
		{
			throw overflow_error("A line length exceeds the representable document offset range.");
		}
		const size_t currentLineFullLength = lineLengths[lineIndex] + newlineLength;
		size_t treeIndex = lineIndex + 1;

		// Apply O(N) Fenwick tree construction algorithm
		if (_cumulativeLengthTree[treeIndex] > numeric_limits<size_t>::max() - currentLineFullLength)
		{
			throw overflow_error("The cumulative document length exceeds the representable offset range.");
		}
		_cumulativeLengthTree[treeIndex] += currentLineFullLength;
		const size_t leastSignificantBit = treeIndex & (~treeIndex + 1);
		if (leastSignificantBit <= totalLines - treeIndex)
		{
			const size_t parentIndex = treeIndex + leastSignificantBit;
			if (_cumulativeLengthTree[parentIndex] > numeric_limits<size_t>::max() - _cumulativeLengthTree[treeIndex])
			{
				throw overflow_error("The cumulative document length exceeds the representable offset range.");
			}
			_cumulativeLengthTree[parentIndex] += _cumulativeLengthTree[treeIndex];
		}
	}
}


void LineOffsetIndexer::AddLengthDelta(size_t targetLineIndex, ptrdiff_t characterDelta)
{
	if (_cumulativeLengthTree.size() <= 1 || targetLineIndex >= _cumulativeLengthTree.size() - 1)
	{
		throw out_of_range("The target line index is outside the Fenwick tree.");
	}

	const size_t deltaMagnitude = characterDelta < 0
		? static_cast<size_t>(-(characterDelta + 1)) + 1
		: static_cast<size_t>(characterDelta);
	size_t treeIndex = targetLineIndex + 1;
	const size_t treeCapacity = _cumulativeLengthTree.size();

	// Validate every affected node first so a failed update leaves the tree unchanged.
	for (size_t validationIndex = treeIndex; validationIndex < treeCapacity;)
	{
		const size_t nodeLength = _cumulativeLengthTree[validationIndex];
		if (characterDelta < 0)
		{
			if (nodeLength < deltaMagnitude)
			{
				throw underflow_error("The line-length delta would make a cumulative offset negative.");
			}
		}
		else if (nodeLength > numeric_limits<size_t>::max() - deltaMagnitude)
		{
			throw overflow_error("The line-length delta exceeds the representable offset range.");
		}

		const size_t leastSignificantBit = validationIndex & (~validationIndex + 1);
		if (leastSignificantBit > treeCapacity - validationIndex) break;
		validationIndex += leastSignificantBit;
	}

	// Propagate the validated length variation to every affected prefix node.
	while (treeIndex < treeCapacity)
	{
		if (characterDelta < 0)
		{
			_cumulativeLengthTree[treeIndex] -= deltaMagnitude;
		}
		else
		{
			_cumulativeLengthTree[treeIndex] += deltaMagnitude;
		}

		const size_t leastSignificantBit = treeIndex & (~treeIndex + 1);
		if (leastSignificantBit > treeCapacity - treeIndex) break;
		treeIndex += leastSignificantBit;
	}
}


size_t LineOffsetIndexer::GetAbsoluteOffset(size_t targetLineIndex) const
{
	if (targetLineIndex >= _cumulativeLengthTree.size())
	{
		throw out_of_range("The target line index is outside the Fenwick tree.");
	}
	size_t accumulatedOffset = 0;
	size_t treeIndex = targetLineIndex;

	// Traverse the Fenwick tree downwards to calculate the exact absolute offset.
	while (treeIndex > 0)
	{
		accumulatedOffset += _cumulativeLengthTree[treeIndex];
		treeIndex -= treeIndex & (~treeIndex + 1);
	}

	return accumulatedOffset;
}

size_t LineOffsetIndexer::GetLineIndexFromOffset(size_t targetCharacterOffset) const
{
	if (_cumulativeLengthTree.size() <= 1)
	{
		throw logic_error("The Fenwick tree has no tracked lines.");
	}

	size_t lineIndex = 0;
	const size_t treeCapacity = _cumulativeLengthTree.size();
	size_t bitMask = 1;
	const size_t maximumLineIndex = treeCapacity - 1;
	while (bitMask <= maximumLineIndex / 2)
	{
		bitMask <<= 1;
	}

	// Perform an optimized binary lifting over the Fenwick tree to locate the line.
	for (; bitMask != 0; bitMask >>= 1)
	{
		if (bitMask <= maximumLineIndex - lineIndex)
		{
			const size_t nextCandidateIndex = lineIndex + bitMask;
			if (targetCharacterOffset >= _cumulativeLengthTree[nextCandidateIndex])
			{
				lineIndex = nextCandidateIndex;
				targetCharacterOffset -= _cumulativeLengthTree[lineIndex];
			}
		}
	}

	// Clamp the resulting index to ensure it falls within the valid range of lines.
	if (treeCapacity > 1 && lineIndex >= treeCapacity - 1)
	{
		lineIndex = treeCapacity - 2;
	}

	return lineIndex;
}

#pragma endregion // 6. Public Methods