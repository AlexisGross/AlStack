#include "pch.h"

// 1. Standard Library Includes
#include <vector>
#include <chrono>
#include <algorithm>
#include <cmath>

// 2. Project Includes
#include "PerformanceAsserts.h"
#include "CppUnitTest.h"
#include "Utilities/TestUtilities.h"

using namespace AlStack::UnitTests::Utilities;
using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std;
using namespace std::chrono;

namespace AlStack::UnitTests::Utilities::Hardening
{
// ==========================================
// 1. Assertions
// ==========================================
#pragma region 1. Assertions

    void AssertBigO(ComplexityLevel expectedComplexity, int startN, int maxN, int stepMultiplier, int samplesPerN, function<void(int)> testAction, const wchar_t* errorLocKey)
    {
        // 1. CPU Cache Warmup Phase
        // Ensure that the initial memory caches and branch predictors are primed to minimize cold-start variance.
        for (int index = 0; index < 3; ++index)
        {
            testAction(startN);
        }

        vector<double> sizes;
        vector<double> times;

        // 2. Data Collection
        // Iteratively measure the performance for logarithmically scaling workloads.
        for (int currentSize = startN; currentSize <= maxN; currentSize *= stepMultiplier)
        {
            vector<double> iterationTimes;
            iterationTimes.reserve(samplesPerN);

            for (int sampleIndex = 0; sampleIndex < samplesPerN; ++sampleIndex)
            {
                high_resolution_clock::time_point start = high_resolution_clock::now();
                testAction(currentSize);
                high_resolution_clock::time_point end = high_resolution_clock::now();
                iterationTimes.push_back(duration<double, micro>(end - start).count());
            }

            // Robust statistic: extract the minimum time, effectively filtering out contextual OS interrupts and context switches.
            sort(iterationTimes.begin(), iterationTimes.end());
            double bestTime = iterationTimes.front();

            sizes.push_back(static_cast<double>(currentSize));
            times.push_back(bestTime);
        }

        // 3. Mathematical Analysis
        // Compute the empirical execution time ratio between the two largest sample sets.
        size_t lastIdx = sizes.size() - 1;
        double time1 = times[lastIdx - 1];
        double time2 = times[lastIdx];
        double size1 = sizes[lastIdx - 1];
        double size2 = sizes[lastIdx];

        // Apply an anti-division by zero and micro-fluctuation floor to stabilize measurements under 1 microsecond.
        if (time1 < 1.0) time1 = 1.0;
        if (time2 < 1.0) time2 = 1.0;

        double actualRatio = time2 / time1;
        double sizeRatio = size2 / size1;

        double expectedRatio = 1.0;
        switch (expectedComplexity)
        {
        case ComplexityLevel::O_1:
            expectedRatio = 1.30; // Allowing a generous 30% margin for cache line alignment shifts.
            break;
        case ComplexityLevel::O_LogN:
            expectedRatio = (std::log2(size2) / std::log2(size1)) * 1.5;
            break;
        case ComplexityLevel::O_N:
            expectedRatio = sizeRatio * 1.30;
            break;
        case ComplexityLevel::O_N_LogN:
            expectedRatio = ((size2 * std::log2(size2)) / (size1 * std::log2(size1))) * 1.30;
            break;
        case ComplexityLevel::O_N2:
            expectedRatio = (sizeRatio * sizeRatio) * 1.30;
            break;
        }

        // Only fail if the scaling ratio is exceeded AND the raw execution time is significant (>50 microseconds),
        // because micro-benchmarks below that threshold are extremely volatile and dominated by OS noise.
        if (actualRatio > expectedRatio && time2 > 50.0)
        {
            wstring failMsg = wstring(GetLoc(errorLocKey)) +
                L" (Expected Ratio <= " + to_wstring(expectedRatio) +
                L", Actual Ratio = " + to_wstring(actualRatio) +
                L", size1=" + to_wstring(size1) + L", size2=" + to_wstring(size2) +
                L", time1=" + to_wstring(time1) + L"us, time2=" + to_wstring(time2) + L"us)";
            Assert::Fail(failMsg.c_str());
        }
    }

#pragma endregion
}