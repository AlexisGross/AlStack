#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes
#include <atomic>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <system_error>
#include <vector>

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "Cpu/CpuFeatures.h"
#include "Cpu/CpuInformation.h"
#include "Dispatch/ComputeBackend.h"
#include "Dispatch/Dispatcher.h"
#include "Dispatch/ExecutionConfig.h"
#include "Dispatch/ThreadingModel.h"
#include "Memory/AlignedAllocator.h"
#include "TestUtilities.h"
#include "Threading/ThreadPool.h"

using namespace AlStack::UnitTests::Utilities;
using namespace AlStack::System;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std;

namespace AlStack::System::UnitTests
{
	/// <summary>
	/// Verifies the AlStack.System hardware and threading infrastructure: CPU information, the aligned allocator, the
	/// thread pool, and the compute dispatcher, through the native API and its WinRT projection.
	/// </summary>
	TEST_CLASS(SystemCoreTests)
	{
	public:
		// ==========================================
		// Suite 1: CpuInformation (Native & WinRT)
		// ==========================================
#pragma region Suite 1: CpuInformation

		/// <summary>
		/// Verifies that the native and WinRT CPU information agree on logical and physical core counts and on the
		/// feature mask, and that the None feature is never reported as supported.
		/// </summary>
		TEST_METHOD(TestCpuInformationNativeAndWinRTConsistency)
		{
			ASSERT_CRASH_PROOF({
				ASSERT_IS_FALSE_LOC(
					::Native::CpuInformation::IsSupported(::Native::CpuFeature::None),
					L"TestErr_Cpu_NoneMustBeSupported");

				ASSERT_IS_FALSE_LOC(
					CpuInformation::IsSupported(CpuFeature::None),
					L"TestErr_Cpu_NoneMustBeSupported");

				ASSERT_IS_TRUE_LOC(
					::Native::CpuInformation::GetLogicalProcessorCount() >= 1u,
					L"TestErr_Cpu_LogicalCountInvalid");

				ASSERT_IS_TRUE_LOC(
					::Native::CpuInformation::GetPhysicalCoreCount() >= 1u &&
					::Native::CpuInformation::GetPhysicalCoreCount() <= ::Native::CpuInformation::GetLogicalProcessorCount(),
					L"TestErr_Cpu_PhysicalCountInvalid");

				ASSERT_ARE_EQUAL_LOC(
					::Native::CpuInformation::GetLogicalProcessorCount(),
					CpuInformation::GetLogicalProcessorCount(),
					L"TestErr_Cpu_LogicalCountMismatch");

				ASSERT_ARE_EQUAL_LOC(
					::Native::CpuInformation::GetPhysicalCoreCount(),
					CpuInformation::GetPhysicalCoreCount(),
					L"TestErr_Cpu_PhysicalCountInvalid");

				ASSERT_ARE_EQUAL_LOC(
					::Native::CpuInformation::IsSupported(::Native::CpuFeature::X86Sse2),
					CpuInformation::IsSupported(CpuFeature::X86Sse2),
					L"TestErr_Cpu_FeatureMaskMismatch");

				ASSERT_ARE_EQUAL_LOC(
					::Native::CpuInformation::IsSupported(::Native::CpuFeature::X86Avx2),
					CpuInformation::IsSupported(CpuFeature::X86Avx2),
					L"TestErr_Cpu_FeatureMaskMismatch");

				ASSERT_ARE_EQUAL_LOC(
					::Native::CpuInformation::IsSupported(::Native::CpuFeature::ArmNeon),
					CpuInformation::IsSupported(CpuFeature::ArmNeon),
					L"TestErr_Cpu_FeatureMaskMismatch");
			}, "TestCpuInformationNativeAndWinRTConsistency");
		}

#pragma endregion // Suite 1: CpuInformation

		// ==========================================
		// Suite 2: AlignedAllocator
		// ==========================================
#pragma region Suite 2: AlignedAllocator

		/// <summary>
		/// Verifies 32- and 64-byte alignment of AlignedAllocator allocations, zero-size requests,
		/// std::bad_array_new_length on overflow, and alignment of std::vector storage.
		/// </summary>
		TEST_METHOD(TestAlignedAllocatorAlignmentAndBoundaries)
		{
			using ByteAlloc64 = ::Native::AlignedAllocator<uint8_t, 64>;
			using ByteAlloc32 = ::Native::AlignedAllocator<uint8_t, 32>;
			using U64Alloc64 = ::Native::AlignedAllocator<uint64_t, 64>;
			using AlignedByteVector = vector<uint8_t, ByteAlloc64>;

			ASSERT_CRASH_PROOF({
				ByteAlloc64 alloc64;
				uint8_t* ptr64 = alloc64.allocate(256);
				ASSERT_IS_TRUE_LOC(ptr64 != nullptr, L"TestErr_Alloc_NullReturned");
				ASSERT_ARE_EQUAL_LOC(
					static_cast<uintptr_t>(0),
					reinterpret_cast<uintptr_t>(ptr64) % 64u,
					L"TestErr_Alloc_Misaligned64");
				alloc64.deallocate(ptr64, 256);

				ByteAlloc32 alloc32;
				uint8_t* ptr32 = alloc32.allocate(128);
				ASSERT_IS_TRUE_LOC(ptr32 != nullptr, L"TestErr_Alloc_NullReturned");
				ASSERT_ARE_EQUAL_LOC(
					static_cast<uintptr_t>(0),
					reinterpret_cast<uintptr_t>(ptr32) % 32u,
					L"TestErr_Alloc_Misaligned32");
				alloc32.deallocate(ptr32, 128);

				// Zero-element allocation must return nullptr
				uint8_t* zeroPtr = alloc64.allocate(0);
				ASSERT_IS_TRUE_LOC(zeroPtr == nullptr, L"TestErr_Alloc_ZeroNotNull");
				alloc64.deallocate(nullptr, 0);

				// Overflow must throw std::bad_array_new_length
				U64Alloc64 allocU64;
				bool overflowExceptionThrown = false;
				try
				{
					(void)allocU64.allocate((numeric_limits<size_t>::max)());
				}
				catch (const bad_array_new_length&)
				{
					overflowExceptionThrown = true;
				}
				ASSERT_IS_TRUE_LOC(overflowExceptionThrown, L"TestErr_Alloc_OverflowExpected");

				// STL vector integration
				AlignedByteVector alignedVec(1024, 0x5Au);
				ASSERT_ARE_EQUAL_LOC(
					static_cast<uintptr_t>(0),
					reinterpret_cast<uintptr_t>(alignedVec.data()) % 64u,
					L"TestErr_Alloc_Misaligned64");
			}, "TestAlignedAllocatorAlignmentAndBoundaries");
		}

#pragma endregion // Suite 2: AlignedAllocator

		// ==========================================
		// Suite 3: ThreadPool
		// ==========================================
#pragma region Suite 3: ThreadPool

		/// <summary>
		/// Runs 2,000 ParallelFor chunks on a four-thread pool and verifies that all complete, that a chunk exception
		/// reaches the caller after every chunk finishes, and that Enqueue is rejected after shutdown.
		/// </summary>
		TEST_METHOD(TestThreadPoolStressExceptionsAndShutdown)
		{
			ASSERT_CRASH_PROOF({
				::Native::ThreadPool pool(4);
				ASSERT_ARE_EQUAL_LOC(4u, pool.Size(), L"TestErr_Pool_SizeMismatch");

				constexpr uint32_t taskCount = 2000;
				atomic<uint32_t> completed{ 0 };
				pool.ParallelFor(taskCount, [&](uint32_t) {
					completed.fetch_add(1, memory_order_relaxed);
				});
				ASSERT_ARE_EQUAL_LOC(taskCount, completed.load(memory_order_acquire), L"TestErr_Pool_ParallelForIncomplete");

				// ParallelFor must wait for all chunks and rethrow the first exception
				atomic<uint32_t> executedBeforeAndAfterThrow{ 0 };
				bool caughtExpected = false;
				try
				{
					pool.ParallelFor(64, [&](uint32_t chunkIndex) {
						executedBeforeAndAfterThrow.fetch_add(1, memory_order_relaxed);
						if (chunkIndex == 17)
						{
							throw runtime_error("Injected worker failure");
						}
					});
				}
				catch (const runtime_error&)
				{
					caughtExpected = true;
				}
				ASSERT_IS_TRUE_LOC(caughtExpected, L"TestErr_Pool_ExceptionNotPropagated");
				ASSERT_ARE_EQUAL_LOC(64u, executedBeforeAndAfterThrow.load(memory_order_acquire), L"TestErr_Pool_ChunksAbortedEarly");

				// Enqueue after Shutdown must throw system_error(operation_canceled)
				pool.Shutdown();
				pool.Shutdown(); // Idempotent

				bool threwCanceled = false;
				try
				{
					pool.Enqueue([] {});
				}
				catch (const system_error& ex)
				{
					threwCanceled = (ex.code() == errc::operation_canceled);
				}
				ASSERT_IS_TRUE_LOC(threwCanceled, L"TestErr_Pool_EnqueuePostShutdown");
			}, "TestThreadPoolStressExceptionsAndShutdown");
		}

#pragma endregion // Suite 3: ThreadPool

		// ==========================================
		// Suite 4: Dispatcher
		// ==========================================
#pragma region Suite 4: Dispatcher

		/// <summary>
		/// Verifies backend resolution in the dispatcher: ScalarStandard is always supported, automatic selection falls
		/// back cleanly, unsupported backends throw, and thread counts resolve as requested.
		/// </summary>
		TEST_METHOD(TestDispatcherBackendAndThreadResolution)
		{
			ASSERT_CRASH_PROOF({
				// ScalarStandard must always be supported
				ASSERT_IS_TRUE_LOC(
					::Native::Dispatcher::IsBackendSupported(::Native::ComputeBackend::ScalarStandard),
					L"TestErr_Disp_ScalarUnsupported");
				ASSERT_IS_TRUE_LOC(
					::Native::Dispatcher::ResolveBackend(::Native::ComputeBackend::ScalarStandard) == ::Native::ComputeBackend::ScalarStandard,
					L"TestErr_Disp_ScalarResolve");

				// AutoSelectCpu must resolve without throwing
				const ::Native::ComputeBackend resolvedCpu = ::Native::Dispatcher::ResolveBackend(
					::Native::ComputeBackend::AutoSelectCpu,
					::Native::CpuFeature::None);
				ASSERT_IS_TRUE_LOC(resolvedCpu == ::Native::ComputeBackend::ScalarStandard, L"TestErr_Disp_AutoSelectNoneFallback");

				// Requesting an unsupported explicit SIMD tier against CpuFeature::None must fail fast
				bool unsupportedBackendExceptionThrown = false;
				try
				{
					(void)::Native::Dispatcher::ResolveBackend(
						::Native::ComputeBackend::SimdAvx2,
						::Native::CpuFeature::None);
				}
				catch (const system_error&)
				{
					unsupportedBackendExceptionThrown = true;
				}
				ASSERT_IS_TRUE_LOC(unsupportedBackendExceptionThrown, L"TestErr_Disp_UnsupportedMustThrow");

				// Thread count resolution
				::Native::ExecutionConfig singleCfg;
				singleCfg.Threading = ::Native::ThreadingModel::SingleThreaded;
				ASSERT_ARE_EQUAL_LOC(1u, ::Native::Dispatcher::ResolveThreadCount(singleCfg), L"TestErr_Disp_SingleThreadCount");

				::Native::ExecutionConfig customCfg;
				customCfg.Threading = ::Native::ThreadingModel::CustomThreadCount;
				customCfg.ThreadCount = 6;
				ASSERT_ARE_EQUAL_LOC(6u, ::Native::Dispatcher::ResolveThreadCount(customCfg), L"TestErr_Disp_CustomThreadCount");
			}, "TestDispatcherBackendAndThreadResolution");
		}

#pragma endregion // Suite 4: Dispatcher
	};
}