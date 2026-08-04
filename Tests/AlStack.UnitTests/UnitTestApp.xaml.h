#pragma once

// 2. Project Includes
#include "UnitTestApp.g.h"

namespace AlStack_UnitTests
{
	/// <summary>
	/// Provides application-specific behavior to supplement the default Application class.
	/// </summary>
	ref class App sealed
	{
	// ==========================================
	// 1. Application Lifecycle
	// ==========================================
	#pragma region 1. Application Lifecycle

	protected:
		/// <summary>
		/// Invoked when the application is launched normally by the end user.	Other entry points
		/// will be used such as when the application is launched to open a specific file.
		/// </summary>
		/// <param name="e">Details about the launch request and process.</param>
		virtual void OnLaunched(Windows::ApplicationModel::Activation::LaunchActivatedEventArgs^ e) override;

	internal:
		/// <summary>
		/// Initializes the singleton application object.  This is the first line of authored code
		/// executed, and as such is the logical equivalent of main() or WinMain().
		/// </summary>
		App();

	private:
		/// <summary>
		/// Invoked when application execution is being suspended.	Application state is saved
		/// without knowing whether the application will be terminated or resumed with the contents
		/// of memory still intact.
		/// </summary>
		/// <param name="sender">The source of the suspend request.</param>
		/// <param name="e">Details about the suspend request.</param>
		void OnSuspending(Platform::Object^ sender, Windows::ApplicationModel::SuspendingEventArgs^ e);

		/// <summary>
		/// Invoked when Navigation to a certain page fails.
		/// </summary>
		/// <param name="sender">The Frame which failed navigation.</param>
		/// <param name="e">Details about the navigation failure.</param>
		void OnNavigationFailed(Platform::Object ^sender, Windows::UI::Xaml::Navigation::NavigationFailedEventArgs ^e);

	#pragma endregion
	};
}