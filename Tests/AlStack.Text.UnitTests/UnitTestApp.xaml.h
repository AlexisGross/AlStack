#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "UnitTestApp.g.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			/// <summary>
			/// Hosts the unit test runner: provides application-specific behavior to supplement the default Application class.
			/// </summary>
			ref class App sealed
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			internal:
				/// <summary>
				/// Initializes the singleton application object. This is the first line of authored code
				/// executed, and as such is the logical equivalent of main() or WinMain().
				/// </summary>
				App();

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 9. Protected Methods and Overrides
				// ==========================================
#pragma region 9. Protected Methods and Overrides
			protected:
				/// <summary>
				/// Invoked when the application is launched normally by the end user. Creates the root frame, starts the
				/// unit test client, and navigates to the main page.
				/// </summary>
				/// <param name="e">Details about the launch request and process.</param>
				virtual void OnLaunched(Windows::ApplicationModel::Activation::LaunchActivatedEventArgs^ e) override;

#pragma endregion // 9. Protected Methods and Overrides

				// ==========================================
				// 11. Private Methods
				// ==========================================
#pragma region 11. Private Methods
			private:
				/// <summary>
				/// Invoked when application execution is being suspended. The test host keeps no state to save.
				/// </summary>
				/// <param name="sender">The source of the suspend request.</param>
				/// <param name="e">Details about the suspend request.</param>
				void OnSuspending(Platform::Object^ sender, Windows::ApplicationModel::SuspendingEventArgs^ e);

				/// <summary>
				/// Invoked when navigation to a page fails.
				/// </summary>
				/// <param name="sender">The frame whose navigation failed.</param>
				/// <param name="e">Details about the navigation failure.</param>
				/// <exception cref="T:Platform.FailureException">Always thrown, naming the page that failed to load.</exception>
				void OnNavigationFailed(Platform::Object^ sender, Windows::UI::Xaml::Navigation::NavigationFailedEventArgs^ e);

#pragma endregion // 11. Private Methods
			};
		}
	}
}