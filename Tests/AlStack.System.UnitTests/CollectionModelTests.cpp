#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <random>
#include <thread>

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "TestUtilities.h"

using namespace AlStack::System::Collections::ObjectModel;
using namespace AlStack::UnitTests::Utilities;
using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace Platform::Collections;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::System::Threading;
using namespace Windows::UI::Xaml::Interop;

namespace AlStack::System::UnitTests
{
	/// <summary>
	/// Verifies ReadOnlyObservableVectorView: read-only projection of its source vector, rejection of mutations,
	/// change-notification forwarding on the UI thread, complexity, and release.
	/// </summary>
	TEST_CLASS(CollectionModelTests)
	{
	private:
		/// <summary>
		/// Verifies that the view and the underlying vector expose the same size, the same item at every index,
		/// and the same index resolution for the first, middle, and last item.
		/// </summary>
		/// <param name="view">The read-only view under verification.</param>
		/// <param name="inner">The underlying observable vector used as the reference state.</param>
		/// <param name="sizeKey">Localized resource key used when the sizes differ.</param>
		/// <param name="itemKey">Localized resource key used when an item or index differs.</param>
		static void AssertViewMatchesVector(
			IBindableObservableVector^ view,
			IBindableObservableVector^ inner,
			const wchar_t* sizeKey,
			const wchar_t* itemKey)
		{
			ASSERT_ARE_EQUAL_LOC(inner->Size, view->Size, sizeKey);

			for (unsigned int index = 0; index < inner->Size; ++index)
			{
				ASSERT_IS_TRUE_LOC(view->GetAt(index)->Equals(inner->GetAt(index)), itemKey);
			}

			if (inner->Size == 0)
			{
				return;
			}

			const unsigned int sampleIndexes[] = { 0u, inner->Size / 2u, inner->Size - 1u };
			for (const unsigned int index : sampleIndexes)
			{
				unsigned int viewIndex = 0u;
				unsigned int innerIndex = 0u;
				ASSERT_IS_TRUE_LOC(view->IndexOf(inner->GetAt(index), &viewIndex), itemKey);
				ASSERT_IS_TRUE_LOC(inner->IndexOf(inner->GetAt(index), &innerIndex), itemKey);
				ASSERT_ARE_EQUAL_LOC(innerIndex, viewIndex, itemKey);
			}
		}

		/// <summary>
		/// Asserts that the supplied mutation throws <see cref="Platform::AccessDeniedException"/> and that the
		/// underlying vector still matches the view afterwards.
		/// </summary>
		/// <param name="mutation">The mutation to reject.</param>
		/// <param name="view">The read-only view under verification.</param>
		/// <param name="inner">The underlying observable vector used as the reference state.</param>
		static void AssertMutationRejected(
			std::function<void()> mutation,
			IBindableObservableVector^ view,
			IBindableObservableVector^ inner)
		{
			bool accessDenied = false;
			try
			{
				mutation();
			}
			catch (AccessDeniedException^)
			{
				accessDenied = true;
			}

			ASSERT_IS_TRUE_LOC(accessDenied, L"TestErr_View_MutationMustThrow");
			ASSERT_ARE_EQUAL_LOC(inner->Size, view->Size, L"TestErr_View_MutationChangedState");

			for (unsigned int index = 0; index < inner->Size; ++index)
			{
				ASSERT_IS_TRUE_LOC(view->GetAt(index)->Equals(inner->GetAt(index)), L"TestErr_View_MutationChangedState");
			}
		}

	public:
		// ==========================================
		// Suite 1: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 1: Boundaries and Edge Cases

		/// <summary>
		/// Verifies an empty view: zero size, an iterator without a current item, an empty read-only view, out-of-range
		/// access that throws, and a missing IndexOf result.
		/// </summary>
		TEST_METHOD(TestEmptyViewBoundaries)
		{
			ASSERT_CRASH_PROOF({
				IBindableObservableVector^ inner = ref new Vector<Object^>();
				ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

				ASSERT_ARE_EQUAL_LOC(0u, view->Size, L"TestErr_View_SizeMismatch");
				ASSERT_IS_FALSE_LOC(view->First()->HasCurrent, L"TestErr_View_EmptyIteratorHasCurrent");
				ASSERT_ARE_EQUAL_LOC(0u, view->GetView()->Size, L"TestErr_View_GetViewMismatch");

				bool outOfBounds = false;
				try
				{
					(void)view->GetAt(0);
				}
				catch (OutOfBoundsException^)
				{
					outOfBounds = true;
				}
				ASSERT_IS_TRUE_LOC(outOfBounds, L"TestErr_View_OutOfBoundsMustThrow");

				unsigned int index = 0u;
				ASSERT_IS_FALSE_LOC(
					view->IndexOf(ref new String(L"absent"), &index),
					L"TestErr_View_IndexOfMissing");

				bool invalidArgument = false;
				try
				{
					(void)view->IndexOf(nullptr, nullptr);
				}
				catch (InvalidArgumentException^)
				{
					invalidArgument = true;
				}
				ASSERT_IS_TRUE_LOC(invalidArgument, L"TestErr_View_OutIndexNullMustThrow");
			}, "TestEmptyViewBoundaries");
		}

#pragma endregion // Suite 1: Boundaries and Edge Cases

		// ==========================================
		// Suite 2: State and Cache Integrity
		// ==========================================
#pragma region Suite 2: State and Cache Integrity

		/// <summary>
		/// Verifies that the view mirrors its source vector, item by item, after each appending, inserting, replacing,
		/// removing, and clearing operation.
		/// </summary>
		TEST_METHOD(TestSequentialMutationsKeepViewInSync)
		{
			ASSERT_CRASH_PROOF({
				IBindableObservableVector^ inner = ref new Vector<Object^>();
				ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->Append(ref new String(L"alpha"));
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->InsertAt(0u, ref new String(L"beta"));
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->SetAt(1u, ref new String(L"gamma"));
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->RemoveAt(0u);
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->RemoveAtEnd();
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");

				inner->Clear();
				AssertViewMatchesVector(view, inner, L"TestErr_View_SizeMismatch", L"TestErr_View_ItemMismatch");
			}, "TestSequentialMutationsKeepViewInSync");
		}

#pragma endregion // Suite 2: State and Cache Integrity

		// ==========================================
		// Suite 3: Adversarial Inputs and Corruption
		// ==========================================
#pragma region Suite 3: Adversarial Inputs and Corruption

		/// <summary>
		/// Verifies that a null source is rejected, that a view wrapping another view forwards notifications once, and
		/// that every mutation through the view throws without changing state.
		/// </summary>
		TEST_METHOD(TestNullSourceDoubleWrapAndRejectedMutations)
		{
			ASSERT_CRASH_PROOF({
				bool nullRejected = false;
				try
				{
					ReadOnlyObservableVectorView^ invalid = ref new ReadOnlyObservableVectorView(nullptr);
					(void)invalid;
				}
				catch (InvalidArgumentException^ exception)
				{
					nullRejected = exception->Message != nullptr && !exception->Message->IsEmpty();
				}
				ASSERT_IS_TRUE_LOC(nullRejected, L"TestErr_View_NullSourceMustThrow");

				IBindableObservableVector^ inner = ref new Vector<Object^>();
				inner->Append(ref new String(L"seed"));
				ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);
				ReadOnlyObservableVectorView^ outer = ref new ReadOnlyObservableVectorView(view);

				int viewNotifications = 0;
				int outerNotifications = 0;
				EventRegistrationToken viewToken = view->VectorChanged += ref new BindableVectorChangedEventHandler(
					[&viewNotifications](IBindableObservableVector^, Object^)
					{
						++viewNotifications;
					});
				EventRegistrationToken outerToken = outer->VectorChanged += ref new BindableVectorChangedEventHandler(
					[&outerNotifications](IBindableObservableVector^, Object^)
					{
						++outerNotifications;
					});

				inner->Append(ref new String(L"double-wrapped"));

				ASSERT_ARE_EQUAL_LOC(1, viewNotifications, L"TestErr_View_DoubleWrapNotificationMismatch");
				ASSERT_ARE_EQUAL_LOC(1, outerNotifications, L"TestErr_View_DoubleWrapNotificationMismatch");

				view->VectorChanged -= viewToken;
				outer->VectorChanged -= outerToken;

				AssertMutationRejected([view]() { view->SetAt(0u, ref new String(L"denied")); }, view, inner);
				AssertMutationRejected([view]() { view->InsertAt(0u, ref new String(L"denied")); }, view, inner);
				AssertMutationRejected([view]() { view->RemoveAt(0u); }, view, inner);
				AssertMutationRejected([view]() { view->Append(ref new String(L"denied")); }, view, inner);
				AssertMutationRejected([view]() { view->RemoveAtEnd(); }, view, inner);
				AssertMutationRejected([view]() { view->Clear(); }, view, inner);
			}, "TestNullSourceDoubleWrapAndRejectedMutations");
		}

#pragma endregion // Suite 3: Adversarial Inputs and Corruption

		// ==========================================
		// Suite 4: Algorithmic Complexity and Latency
		// ==========================================
#pragma region Suite 4: Algorithmic Complexity and Latency

		/// <summary>
		/// Verifies that indexed access through the view stays O(1) and within its latency budget on a 10,000-item
		/// source.
		/// </summary>
		TEST_METHOD(TestDelegationComplexityAndLatency)
		{
			ASSERT_CRASH_PROOF({
				constexpr unsigned int elementCount = 10000u;
				IBindableObservableVector^ inner = ref new Vector<Object^>();
				for (unsigned int index = 0; index < elementCount; ++index)
				{
					inner->Append(PropertyValue::CreateUInt32(index));
				}

				ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

				AssertLatencyWithRetry(3, 250, [&view, elementCount]() -> int64_t
				{
					const auto start = chrono::steady_clock::now();
					unsigned int sink = 0u;
					for (unsigned int index = 0; index < elementCount; ++index)
					{
						sink += (view->GetAt(index) != nullptr) ? 1u : 0u;
					}
					const auto elapsed = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - start).count();
					(void)sink;
					return static_cast<int64_t>(elapsed);
				}, L"TestErr_View_LatencyBudgetExceeded");

				AssertBigO(ComplexityLevel::O_1, 1000, 10000, 10, 3, [&view](int n)
				{
					const unsigned int bound = static_cast<unsigned int>(n);
					unsigned int sink = 0u;
					for (unsigned int sample = 0u; sample < 512u; ++sample)
					{
						const unsigned int index = (sample * 17u) % bound;
						sink += (view->GetAt(index) != nullptr) ? 1u : 0u;
					}
					(void)sink;
				}, L"TestErr_View_BigOViolation");
			}, "TestDelegationComplexityAndLatency");
		}

#pragma endregion // Suite 4: Algorithmic Complexity and Latency

		// ==========================================
		// Suite 5: Deterministic Stochastic Fuzzing and Watchdogs
		// ==========================================
#pragma region Suite 5: Deterministic Stochastic Fuzzing and Watchdogs

		/// <summary>
		/// Applies 5,000 random mutations from a fixed seed to the source vector and verifies after each one that the
		/// view still matches it, under a watchdog step limit.
		/// </summary>
		TEST_METHOD(TestStochasticMutationsKeepViewInSync)
		{
			ASSERT_CRASH_PROOF({
				constexpr uint32_t maxOperations = 5000u;
				constexpr unsigned int maxLiveElements = 32u;

				mt19937 randomEngine(0xA15AC4u);
				uniform_int_distribution<unsigned int> operationDistribution(0u, 5u);
				uniform_int_distribution<unsigned int> valueDistribution(0u, 1000000u);

				IBindableObservableVector^ inner = ref new Vector<Object^>();
				ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

				uint32_t watchdog = 0u;
				for (uint32_t step = 0u; step < maxOperations; ++step)
				{
					if (++watchdog > maxOperations)
					{
						Assert::Fail(GetLoc(L"TestErr_View_WatchdogExceeded").c_str());
					}

					const unsigned int size = inner->Size;
					const unsigned int operation = operationDistribution(randomEngine);

					if (operation == 0u || size == 0u)
					{
						inner->Append(PropertyValue::CreateUInt32(valueDistribution(randomEngine)));
					}
					else if (operation == 1u)
					{
						const unsigned int index = static_cast<unsigned int>(randomEngine() % (size + 1u));
						inner->InsertAt(index, PropertyValue::CreateUInt32(valueDistribution(randomEngine)));
					}
					else if (operation == 2u)
					{
						inner->RemoveAt(static_cast<unsigned int>(randomEngine() % size));
					}
					else if (operation == 3u)
					{
						inner->SetAt(
							static_cast<unsigned int>(randomEngine() % size),
							PropertyValue::CreateUInt32(valueDistribution(randomEngine)));
					}
					else if (operation == 4u)
					{
						inner->RemoveAtEnd();
					}
					else
					{
						inner->Clear();
					}

					if (inner->Size > maxLiveElements)
					{
						inner->Clear();
					}

					AssertViewMatchesVector(
						view,
						inner,
						L"TestErr_View_FuzzSizeMismatch",
						L"TestErr_View_FuzzItemMismatch");
				}
			}, "TestStochasticMutationsKeepViewInSync");
		}

#pragma endregion // Suite 5: Deterministic Stochastic Fuzzing and Watchdogs

		// ==========================================
		// Suite 6: UI Integration and Thread Affinity
		// ==========================================
#pragma region Suite 6: UI Integration and Thread Affinity

		/// <summary>
		/// Verifies on the UI thread that each source change raises exactly one notification with the view as sender and
		/// the original arguments, and that a change made on a background thread is forwarded on that same thread.
		/// </summary>
		TEST_METHOD(TestStaForwardingAndThreadContract)
		{
			ASSERT_CRASH_PROOF({
				RunOnUIThread([&]()
				{
					IBindableObservableVector^ inner = ref new Vector<Object^>();
					inner->Append(ref new String(L"first"));

					Object^ innerArguments = nullptr;
					EventRegistrationToken innerToken = inner->VectorChanged += ref new BindableVectorChangedEventHandler(
						[&innerArguments](IBindableObservableVector^, Object^ args)
						{
							innerArguments = args;
						});

					ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

					IBindableObservableVector^ receivedSender = nullptr;
					Object^ receivedArguments = nullptr;
					int notifications = 0;
					EventRegistrationToken viewToken = view->VectorChanged += ref new BindableVectorChangedEventHandler(
						[&receivedSender, &receivedArguments, &notifications](IBindableObservableVector^ sender, Object^ args)
						{
							receivedSender = sender;
							receivedArguments = args;
							++notifications;
						});

					inner->Append(ref new String(L"second"));

					ASSERT_ARE_EQUAL_LOC(1, notifications, L"TestErr_View_NotificationCountMismatch");
					ASSERT_IS_TRUE_LOC(receivedSender == view, L"TestErr_View_NotificationSenderMismatch");
					ASSERT_IS_TRUE_LOC(receivedArguments == innerArguments, L"TestErr_View_NotificationArgsMismatch");
					ASSERT_IS_TRUE_LOC(receivedArguments != nullptr, L"TestErr_View_NotificationArgsTypeMismatch");

					view->VectorChanged -= viewToken;
					inner->VectorChanged -= innerToken;
				});

				std::thread::id mutatorThreadId;
				std::thread::id handlerThreadId;
				int backgroundNotifications = 0;

				IAsyncAction^ workItem = ThreadPool::RunAsync(ref new WorkItemHandler(
					[&mutatorThreadId, &handlerThreadId, &backgroundNotifications](IAsyncAction^)
					{
						mutatorThreadId = std::this_thread::get_id();

						IBindableObservableVector^ inner = ref new Vector<Object^>();
						ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);

						EventRegistrationToken token = view->VectorChanged += ref new BindableVectorChangedEventHandler(
							[&handlerThreadId, &backgroundNotifications](IBindableObservableVector^, Object^)
							{
								handlerThreadId = std::this_thread::get_id();
								++backgroundNotifications;
							});

						inner->Append(ref new String(L"background"));

						view->VectorChanged -= token;
					}));

				concurrency::create_task(workItem).wait();

				ASSERT_ARE_EQUAL_LOC(1, backgroundNotifications, L"TestErr_View_NotificationCountMismatch");
				ASSERT_IS_TRUE_LOC(mutatorThreadId == handlerThreadId, L"TestErr_View_BackgroundThreadMismatch");
			}, "TestStaForwardingAndThreadContract");
		}

#pragma endregion // Suite 6: UI Integration and Thread Affinity

		// ==========================================
		// Suite 7: Lifecycle
		// ==========================================
#pragma region Suite 7: Lifecycle

		/// <summary>
		/// Verifies that a released view is destroyed and stops forwarding notifications from its source vector.
		/// </summary>
		TEST_METHOD(TestViewReleaseStopsForwarding)
		{
			ASSERT_CRASH_PROOF({
				int notifications = 0;
				IBindableObservableVector^ inner = ref new Vector<Object^>();
				WeakReference weakView;

				{
					ReadOnlyObservableVectorView^ view = ref new ReadOnlyObservableVectorView(inner);
					weakView = WeakReference(view);

					// The handler stays subscribed on purpose: only the view's destructor may unregister it.
					view->VectorChanged += ref new BindableVectorChangedEventHandler(
						[&notifications](IBindableObservableVector^, Object^)
						{
							++notifications;
						});

					inner->Append(ref new String(L"observed"));
					ASSERT_ARE_EQUAL_LOC(1, notifications, L"TestErr_View_NotificationCountMismatch");
				}

				// The view must be destroyed when the last strong reference dies, even though the underlying vector still holds the forwarding handler.
				ASSERT_IS_TRUE_LOC(
					weakView.Resolve<ReadOnlyObservableVectorView>() == nullptr,
					L"TestErr_View_ReleaseMustDestroy");

				inner->Append(ref new String(L"after-release"));
				ASSERT_ARE_EQUAL_LOC(1, notifications, L"TestErr_View_LifecycleEventAfterRelease");
			}, "TestViewReleaseStopsForwarding");
		}

#pragma endregion // Suite 7: Lifecycle
	};
}