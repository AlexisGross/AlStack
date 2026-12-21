using System;
using System.Globalization;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace AlStack.BuildTools
{
	/// <summary>
	/// Represents the Windows taskbar progress indicator states defined by <c>TBPFLAG</c>.
	/// </summary>
	public enum TaskbarState
	{
		/// <summary>Stops displaying progress and returns the taskbar button to its normal state.</summary>
		NoProgress = 0x0,

		/// <summary>The progress indicator cycles repeatedly along the taskbar button.</summary>
		Indeterminate = 0x1,

		/// <summary>The progress indicator grows proportionally from left to right.</summary>
		Normal = 0x2,

		/// <summary>The progress indicator turns red to indicate an error state.</summary>
		Error = 0x4,

		/// <summary>The progress indicator turns yellow to indicate a paused state.</summary>
		Paused = 0x8
	}

	/// <summary>
	/// Provides P/Invoke declarations, Win32 constants, and callback delegates for console and window management.
	/// </summary>
	internal static class NativeMethods
	{
		/// <summary>
		/// Retrieves the owned root window by walking the chain of parent and owner windows.
		/// </summary>
		internal const uint GA_ROOTOWNER = 3;

		/// <summary>
		/// Requests write access to a file or device object.
		/// </summary>
		internal const uint GENERIC_WRITE = 0x40000000;

		/// <summary>
		/// Enables subsequent open operations on a file or device to request write access.
		/// </summary>
		internal const uint FILE_SHARE_WRITE = 0x00000002;

		/// <summary>
		/// Opens a file or device only if it already exists.
		/// </summary>
		internal const uint OPEN_EXISTING = 3;

		/// <summary>
		/// Enables parsing of VT100 and similar ANSI/OSC control sequences written to the console screen buffer.
		/// </summary>
		internal const uint ENABLE_VIRTUAL_TERMINAL_PROCESSING = 0x0004;

		/// <summary>
		/// Represents an invalid Win32 handle value (<c>-1</c>).
		/// </summary>
		internal static readonly IntPtr INVALID_HANDLE_VALUE = new IntPtr(-1);

		/// <summary>
		/// Application-defined callback function used with <see cref="EnumWindows"/> to receive top-level window handles.
		/// </summary>
		/// <param name="hWnd">A handle to a top-level window.</param>
		/// <param name="lParam">The application-defined value passed to <see cref="EnumWindows"/>.</param>
		/// <returns><see langword="true"/> to continue enumeration; <see langword="false"/> to stop.</returns>
		internal delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);

		/// <summary>
		/// Retrieves the window handle used by the console associated with the calling process.
		/// </summary>
		/// <returns>A handle to the console window, or <see cref="IntPtr.Zero"/> if there is no associated console.</returns>
		[DllImport("kernel32.dll", ExactSpelling = true)]
		internal static extern IntPtr GetConsoleWindow();

		/// <summary>
		/// Sets the title text for the current console window.
		/// </summary>
		/// <param name="lpConsoleTitle">The string to display in the title bar of the console window.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("kernel32.dll", EntryPoint = "SetConsoleTitleW", CharSet = CharSet.Unicode, SetLastError = true, ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool SetConsoleTitle(string lpConsoleTitle);

		/// <summary>
		/// Creates or opens a file or I/O device such as <c>CONOUT$</c>.
		/// </summary>
		/// <param name="lpFileName">The name of the file or device to be created or opened.</param>
		/// <param name="dwDesiredAccess">The requested access to the file or device.</param>
		/// <param name="dwShareMode">The requested sharing mode of the file or device.</param>
		/// <param name="lpSecurityAttributes">A pointer to a <c>SECURITY_ATTRIBUTES</c> structure, or <see cref="IntPtr.Zero"/>.</param>
		/// <param name="dwCreationDisposition">An action to take on a file or device that exists or does not exist.</param>
		/// <param name="dwFlagsAndAttributes">The file or device attributes and flags.</param>
		/// <param name="hTemplateFile">A valid handle to a template file, or <see cref="IntPtr.Zero"/>.</param>
		/// <returns>An open handle to the specified file or device, or <see cref="INVALID_HANDLE_VALUE"/> on failure.</returns>
		[DllImport("kernel32.dll", EntryPoint = "CreateFileW", CharSet = CharSet.Unicode, SetLastError = true, ExactSpelling = true)]
		internal static extern IntPtr CreateFile(
			string lpFileName,
			uint dwDesiredAccess,
			uint dwShareMode,
			IntPtr lpSecurityAttributes,
			uint dwCreationDisposition,
			uint dwFlagsAndAttributes,
			IntPtr hTemplateFile);

		/// <summary>
		/// Retrieves the current input or output mode of a console buffer.
		/// </summary>
		/// <param name="hConsoleHandle">A handle to the console input buffer or console screen buffer.</param>
		/// <param name="lpMode">Receives the current mode flags of the specified buffer.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("kernel32.dll", SetLastError = true, ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool GetConsoleMode(IntPtr hConsoleHandle, out uint lpMode);

		/// <summary>
		/// Sets the input or output mode of a console screen buffer.
		/// </summary>
		/// <param name="hConsoleHandle">A handle to the console input buffer or console screen buffer.</param>
		/// <param name="dwMode">The input or output mode flags to be set.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("kernel32.dll", SetLastError = true, ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool SetConsoleMode(IntPtr hConsoleHandle, uint dwMode);

		/// <summary>
		/// Writes a character string to a console screen buffer beginning at the current cursor location.
		/// </summary>
		/// <param name="hConsoleOutput">A handle to the console screen buffer.</param>
		/// <param name="lpBuffer">The buffer containing characters to be written to the console screen buffer.</param>
		/// <param name="nNumberOfCharsToWrite">The number of characters to be written.</param>
		/// <param name="lpNumberOfCharsWritten">Receives the number of characters actually written.</param>
		/// <param name="lpReserved">Reserved; must be <see cref="IntPtr.Zero"/>.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("kernel32.dll", EntryPoint = "WriteConsoleW", CharSet = CharSet.Unicode, SetLastError = true, ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool WriteConsole(
			IntPtr hConsoleOutput,
			string lpBuffer,
			uint nNumberOfCharsToWrite,
			out uint lpNumberOfCharsWritten,
			IntPtr lpReserved);

		/// <summary>
		/// Closes an open Win32 object handle.
		/// </summary>
		/// <param name="hObject">A valid handle to an open object.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("kernel32.dll", SetLastError = true, ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool CloseHandle(IntPtr hObject);

		/// <summary>
		/// Determines whether the specified window handle identifies an existing window.
		/// </summary>
		/// <param name="hWnd">A handle to the window to be tested.</param>
		/// <returns><see langword="true"/> if the window handle identifies an existing window; otherwise, <see langword="false"/>.</returns>
		[DllImport("user32.dll", ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool IsWindow(IntPtr hWnd);

		/// <summary>
		/// Determines the visibility state of the specified window.
		/// </summary>
		/// <param name="hWnd">A handle to the window to be tested.</param>
		/// <returns><see langword="true"/> if the specified window and its parent windows are visible; otherwise, <see langword="false"/>.</returns>
		[DllImport("user32.dll", ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool IsWindowVisible(IntPtr hWnd);

		/// <summary>
		/// Retrieves the handle to the ancestor of the specified window.
		/// </summary>
		/// <param name="hWnd">A handle to the window whose ancestor is to be retrieved.</param>
		/// <param name="gaFlags">The ancestor to be retrieved (for example, <see cref="GA_ROOTOWNER"/>).</param>
		/// <returns>The handle to the ancestor window, or <see cref="IntPtr.Zero"/> if not found.</returns>
		[DllImport("user32.dll", ExactSpelling = true)]
		internal static extern IntPtr GetAncestor(IntPtr hWnd, uint gaFlags);

		/// <summary>
		/// Retrieves a handle to the foreground window with which the user is currently working.
		/// </summary>
		/// <returns>A handle to the foreground window, or <see cref="IntPtr.Zero"/> in certain situations such as when a window is losing activation.</returns>
		[DllImport("user32.dll", ExactSpelling = true)]
		internal static extern IntPtr GetForegroundWindow();

		/// <summary>
		/// Retrieves the name of the Win32 class to which the specified window belongs.
		/// </summary>
		/// <param name="hWnd">A handle to the window and, indirectly, the class to which the window belongs.</param>
		/// <param name="lpClassName">The buffer that receives the class name string.</param>
		/// <param name="nMaxCount">The length of the <paramref name="lpClassName"/> buffer, in characters.</param>
		/// <returns>The number of characters copied to the buffer, excluding the terminating null character, or <c>0</c> on failure.</returns>
		[DllImport("user32.dll", EntryPoint = "GetClassNameW", CharSet = CharSet.Unicode, SetLastError = true, ExactSpelling = true)]
		internal static extern int GetClassName(IntPtr hWnd, StringBuilder lpClassName, int nMaxCount);

		/// <summary>
		/// Copies the text of the specified window's title bar into a buffer.
		/// </summary>
		/// <param name="hWnd">A handle to the window or control containing the text.</param>
		/// <param name="lpString">The buffer that receives the text.</param>
		/// <param name="nMaxCount">The maximum number of characters to copy to the buffer, including the null character.</param>
		/// <returns>The length, in characters, of the copied string, excluding the terminating null character, or <c>0</c> on failure.</returns>
		[DllImport("user32.dll", EntryPoint = "GetWindowTextW", CharSet = CharSet.Unicode, SetLastError = true, ExactSpelling = true)]
		internal static extern int GetWindowText(IntPtr hWnd, StringBuilder lpString, int nMaxCount);

		/// <summary>
		/// Enumerates all top-level windows on the screen by passing each window handle to an application-defined callback function.
		/// </summary>
		/// <param name="lpEnumFunc">A pointer to an application-defined callback function.</param>
		/// <param name="lParam">An application-defined value to be passed to the callback function.</param>
		/// <returns><see langword="true"/> if the function succeeds; otherwise, <see langword="false"/>.</returns>
		[DllImport("user32.dll", ExactSpelling = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		internal static extern bool EnumWindows(EnumWindowsProc lpEnumFunc, IntPtr lParam);
	}

	/// <summary>
	/// Exposes COM methods that control the Windows taskbar, including progress bar state and value overlays.
	/// </summary>
	[ComImport]
	[Guid("EA1AFB91-9E28-4B86-90E9-9E9F8A5EEFAF")]
	[InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
	internal interface ITaskbarList3
	{
		/// <summary>
		/// Initializes the taskbar list object. Must be called before any other <see cref="ITaskbarList3"/> methods.
		/// </summary>
		/// <returns>An <c>HRESULT</c> value indicating success (<c>S_OK</c>) or failure.</returns>
		[PreserveSig]
		int HrInit();

		/// <summary>
		/// Adds an item to the taskbar.
		/// </summary>
		/// <param name="hwnd">A handle to the window to be added to the taskbar.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int AddTab(IntPtr hwnd);

		/// <summary>
		/// Deletes an item from the taskbar.
		/// </summary>
		/// <param name="hwnd">A handle to the window to be deleted from the taskbar.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int DeleteTab(IntPtr hwnd);

		/// <summary>
		/// Activates an item on the taskbar.
		/// </summary>
		/// <param name="hwnd">A handle to the window to display as active on the taskbar.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int ActivateTab(IntPtr hwnd);

		/// <summary>
		/// Marks a taskbar item as active without visually activating it.
		/// </summary>
		/// <param name="hwnd">A handle to the window to mark as active.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int SetActiveAlt(IntPtr hwnd);

		/// <summary>
		/// Marks a window as full-screen to adjust taskbar visibility behavior.
		/// </summary>
		/// <param name="hwnd">A handle to the window to be marked.</param>
		/// <param name="fFullscreen"><see langword="true"/> to mark the window as full-screen; <see langword="false"/> to restore normal state.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int MarkFullscreenWindow(IntPtr hwnd, [MarshalAs(UnmanagedType.Bool)] bool fFullscreen);

		/// <summary>
		/// Displays or updates a progress bar hosted in a taskbar button to show the completed proportion of an operation.
		/// </summary>
		/// <param name="hwnd">A handle to the window whose associated taskbar button is used as a progress indicator.</param>
		/// <param name="ullCompleted">The proportion of the operation that has been completed at the time the method is called.</param>
		/// <param name="ullTotal">The value <paramref name="ullCompleted"/> will have when the operation is complete.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int SetProgressValue(IntPtr hwnd, ulong ullCompleted, ulong ullTotal);

		/// <summary>
		/// Sets the type and visual state of the progress indicator displayed on a taskbar button.
		/// </summary>
		/// <param name="hwnd">A handle to the window in which the progress of an operation is being shown.</param>
		/// <param name="tbpFlags">Flags that control the current state of the progress button.</param>
		/// <returns>An <c>HRESULT</c> value indicating success or failure.</returns>
		[PreserveSig]
		int SetProgressState(IntPtr hwnd, TaskbarState tbpFlags);
	}

	/// <summary>
	/// COM coclass (<c>CLSID_TaskbarList</c>) implementing <see cref="ITaskbarList3"/>.
	/// </summary>
	[ComImport]
	[Guid("56FDF344-FD6D-11D0-958A-006097C9A090")]
	[ClassInterface(ClassInterfaceType.None)]
	internal class TaskbarList
	{
	}

	/// <summary>
	/// Controls the console window title and Windows taskbar progress indicator across
	/// both classic Windows Console (<c>conhost.exe</c>) and Windows Terminal (<c>WT_SESSION</c>).
	/// </summary>
	public static class TaskbarProgress
	{
		/// <summary>
		/// The Win32 window class name used by top-level Windows Terminal host windows.
		/// </summary>
		private const string WindowsTerminalWindowClass = "CASCADIA_HOSTING_WINDOW_CLASS";

		/// <summary>
		/// Synchronization lock guarding mutable state and native window/console calls across threads.
		/// </summary>
		private static readonly object SyncRoot = new object();

		/// <summary>
		/// Cached COM instance of <see cref="ITaskbarList3"/>, or <see langword="null"/> if shell taskbar services are unavailable.
		/// </summary>
		private static readonly ITaskbarList3 Taskbar;

		/// <summary>
		/// Indicates whether the current process is hosted inside Windows Terminal (detected via <c>WT_SESSION</c>).
		/// </summary>
		private static readonly bool IsWindowsTerminal;

		/// <summary>
		/// Cached target window handle (<c>HWND</c>) used for COM taskbar progress updates.
		/// </summary>
		private static IntPtr cachedWindowHandle;

		/// <summary>
		/// Indicates whether <see cref="cachedWindowHandle"/> was verified by matching the expected window title.
		/// </summary>
		private static bool hasTitleMatchedHandle;

		/// <summary>
		/// Indicates whether a window resolution attempt with title correlation has already been performed for the current session.
		/// </summary>
		private static bool windowResolutionAttempted;

		/// <summary>
		/// The last non-empty title applied to the console window, used to correlate Windows Terminal windows.
		/// </summary>
		private static string lastTitle;

		/// <summary>
		/// The last reported progress value in basis points (<c>0</c> to <c>10000</c>) used to deduplicate redundant updates.
		/// </summary>
		private static ulong lastBasisPoints = ulong.MaxValue;

		/// <summary>
		/// The last OSC <c>9;4</c> state code sent to Windows Terminal, or <c>-1</c> if none has been sent.
		/// </summary>
		private static int lastOscState = -1;

		/// <summary>
		/// The last OSC <c>9;4</c> percentage (<c>0</c> to <c>100</c>) sent to Windows Terminal, or <c>-1</c> if none has been sent.
		/// </summary>
		private static int lastOscPercentage = -1;

		/// <summary>
		/// The last reported <see cref="TaskbarState"/> used to deduplicate redundant updates.
		/// </summary>
		private static TaskbarState lastState = (TaskbarState)(-1);

		/// <summary>
		/// Initializes Windows Terminal detection and instantiates the <see cref="ITaskbarList3"/> COM object.
		/// </summary>
		static TaskbarProgress()
		{
			IsWindowsTerminal = !string.IsNullOrEmpty(Environment.GetEnvironmentVariable("WT_SESSION"));

			try
			{
				ITaskbarList3 instance = (ITaskbarList3)new TaskbarList();
				if (instance.HrInit() >= 0)
				{
					Taskbar = instance;
				}
			}
			catch
			{
				Taskbar = null;
			}
		}

		/// <summary>
		/// Updates the console window title and taskbar progress indicator when state changes.
		/// </summary>
		/// <param name="title">The text to display in the console title bar.</param>
		/// <param name="completed">The completed work units.</param>
		/// <param name="total">The total work units.</param>
		/// <param name="state">The visual state of the taskbar progress indicator.</param>
		public static void Update(string title, ulong completed, ulong total, TaskbarState state)
		{
			ulong clampedTotal = total > 0UL ? total : 10000UL;
			ulong clampedCompleted = completed > clampedTotal ? clampedTotal : completed;
			ulong basisPoints = ScaleProgress(clampedCompleted, clampedTotal, 10000UL);
			int percentage = (int)ScaleProgress(clampedCompleted, clampedTotal, 100UL);

			lock (SyncRoot)
			{
				bool titleChanged = !string.IsNullOrEmpty(title) && !string.Equals(title, lastTitle, StringComparison.Ordinal);
				if (titleChanged)
				{
					lastTitle = title;
					NativeMethods.SetConsoleTitle(title);
				}

				if (basisPoints == lastBasisPoints && state == lastState && !titleChanged)
				{
					return;
				}

				lastBasisPoints = basisPoints;
				lastState = state;

				bool handledByTerminal = false;
				if (IsWindowsTerminal)
				{
					int oscState = MapToOscState(state);
					int effectivePercentage = state == TaskbarState.NoProgress ? 0 : percentage;

					if (oscState == lastOscState && effectivePercentage == lastOscPercentage)
					{
						handledByTerminal = true;
					}
					else
					{
						string oscSequence = state == TaskbarState.NoProgress
							? "\x1b]9;4;0\x07"
							: string.Format(CultureInfo.InvariantCulture, "\x1b]9;4;{0};{1}\x07", oscState, effectivePercentage);

						if (WriteDirectTerminalSequence(oscSequence))
						{
							lastOscState = oscState;
							lastOscPercentage = effectivePercentage;
							handledByTerminal = true;
						}
					}
				}

				if (Taskbar != null && !handledByTerminal)
				{
					IntPtr hwnd = GetTargetWindow();
					if (hwnd != IntPtr.Zero)
					{
						Taskbar.SetProgressState(hwnd, state);
						if (state == TaskbarState.Normal || state == TaskbarState.Error || state == TaskbarState.Paused)
						{
							Taskbar.SetProgressValue(hwnd, clampedCompleted, clampedTotal);
						}
					}
				}
			}
		}

		/// <summary>
		/// Clears the taskbar progress indicator and restores the original window title.
		/// </summary>
		/// <param name="restoreTitle">The window title to restore, or <see langword="null"/> to leave unchanged.</param>
		public static void Reset(string restoreTitle)
		{
			lock (SyncRoot)
			{
				bool handledByTerminal = false;
				if (IsWindowsTerminal)
				{
					handledByTerminal = WriteDirectTerminalSequence("\x1b]9;4;0\x07");
				}

				if (Taskbar != null && !handledByTerminal)
				{
					IntPtr hwnd = GetTargetWindow();
					if (hwnd != IntPtr.Zero)
					{
						Taskbar.SetProgressState(hwnd, TaskbarState.NoProgress);
					}
				}

				if (!string.IsNullOrEmpty(restoreTitle))
				{
					NativeMethods.SetConsoleTitle(restoreTitle);
				}

				lastTitle = null;
				lastBasisPoints = ulong.MaxValue;
				lastOscState = -1;
				lastOscPercentage = -1;
				lastState = (TaskbarState)(-1);
				hasTitleMatchedHandle = false;
				windowResolutionAttempted = false;
			}
		}

		/// <summary>
		/// Scales <paramref name="completed"/> relative to <paramref name="total"/> by <paramref name="scale"/> without risking 64-bit unsigned integer overflow.
		/// </summary>
		/// <param name="completed">The clamped completed work units (<c>0 &lt;= completed &lt;= total</c>).</param>
		/// <param name="total">The clamped total work units (<c>total &gt; 0</c>).</param>
		/// <param name="scale">The target integer scale factor (for example, <c>100</c> or <c>10000</c>).</param>
		/// <returns>The scaled progress value in the range <c>[0, scale]</c>.</returns>
		private static ulong ScaleProgress(ulong completed, ulong total, ulong scale)
		{
			if (total <= ulong.MaxValue / scale)
			{
				return (completed * scale) / total;
			}

			ulong scaledCompleted = completed >> 16;
			ulong scaledTotal = total >> 16;
			return scaledTotal > 0UL ? (scaledCompleted * scale) / scaledTotal : 0UL;
		}

		/// <summary>
		/// Returns a valid target window handle, resolving and caching it if the cached handle is missing or stale.
		/// </summary>
		/// <returns>A valid <c>HWND</c> for the host window, or <see cref="IntPtr.Zero"/> if none could be resolved.</returns>
		private static IntPtr GetTargetWindow()
		{
			if (cachedWindowHandle != IntPtr.Zero &&
				NativeMethods.IsWindow(cachedWindowHandle) &&
				(!IsWindowsTerminal || hasTitleMatchedHandle || windowResolutionAttempted || string.IsNullOrEmpty(lastTitle)))
			{
				return cachedWindowHandle;
			}

			bool matchedByTitle;
			IntPtr resolved = ResolveWindowHandle(lastTitle, out matchedByTitle);
			if (resolved != IntPtr.Zero)
			{
				cachedWindowHandle = resolved;
				hasTitleMatchedHandle = matchedByTitle;
				windowResolutionAttempted = true;
			}

			return cachedWindowHandle;
		}

		/// <summary>
		/// Writes a raw VT/OSC escape sequence directly to the active console screen buffer (<c>CONOUT$</c>),
		/// bypassing standard output redirection.
		/// </summary>
		/// <param name="sequence">The escape sequence string to write to the terminal.</param>
		/// <returns><see langword="true"/> if the sequence was written to <c>CONOUT$</c>; otherwise, <see langword="false"/>.</returns>
		private static bool WriteDirectTerminalSequence(string sequence)
		{
			IntPtr conOut = NativeMethods.CreateFile(
				"CONOUT$",
				NativeMethods.GENERIC_WRITE,
				NativeMethods.FILE_SHARE_WRITE,
				IntPtr.Zero,
				NativeMethods.OPEN_EXISTING,
				0,
				IntPtr.Zero);

			if (conOut == IntPtr.Zero || conOut == NativeMethods.INVALID_HANDLE_VALUE)
			{
				return false;
			}

			try
			{
				uint mode;
				if (NativeMethods.GetConsoleMode(conOut, out mode) &&
					(mode & NativeMethods.ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0)
				{
					NativeMethods.SetConsoleMode(conOut, mode | NativeMethods.ENABLE_VIRTUAL_TERMINAL_PROCESSING);
				}

				uint written;
				return NativeMethods.WriteConsole(conOut, sequence, (uint)sequence.Length, out written, IntPtr.Zero) &&
					written == (uint)sequence.Length;
			}
			finally
			{
				NativeMethods.CloseHandle(conOut);
			}
		}

		/// <summary>
		/// Resolves the top-level window handle (<c>HWND</c>) for either a classic console host or a Windows Terminal window.
		/// </summary>
		/// <param name="expectedTitle">The expected window title substring used to identify the active Windows Terminal window.</param>
		/// <param name="matchedByTitle">When this method returns, <see langword="true"/> if the handle was matched against <paramref name="expectedTitle"/>; otherwise, <see langword="false"/>.</param>
		/// <returns>The resolved window handle, or <see cref="IntPtr.Zero"/> if no suitable window was found.</returns>
		private static IntPtr ResolveWindowHandle(string expectedTitle, out bool matchedByTitle)
		{
			matchedByTitle = false;

			IntPtr consoleHwnd = NativeMethods.GetConsoleWindow();
			if (consoleHwnd != IntPtr.Zero)
			{
				IntPtr rootOwner = NativeMethods.GetAncestor(consoleHwnd, NativeMethods.GA_ROOTOWNER);
				if (rootOwner != IntPtr.Zero && NativeMethods.IsWindowVisible(rootOwner))
				{
					matchedByTitle = true;
					return rootOwner;
				}

				if (NativeMethods.IsWindowVisible(consoleHwnd))
				{
					matchedByTitle = true;
					return consoleHwnd;
				}
			}

			if (IsWindowsTerminal)
			{
				for (int attempt = 0; attempt < 5; attempt++)
				{
					IntPtr terminalHwnd = FindWindowsTerminalWindow(expectedTitle, out matchedByTitle);
					if (matchedByTitle || string.IsNullOrEmpty(expectedTitle))
					{
						return terminalHwnd;
					}

					if (attempt < 4)
					{
						Thread.Sleep(15);
					}
					else if (terminalHwnd != IntPtr.Zero)
					{
						return terminalHwnd;
					}
				}
			}

			IntPtr foreground = NativeMethods.GetForegroundWindow();
			if (foreground != IntPtr.Zero && NativeMethods.IsWindowVisible(foreground))
			{
				return foreground;
			}

			return IntPtr.Zero;
		}

		/// <summary>
		/// Searches visible top-level <c>CASCADIA_HOSTING_WINDOW_CLASS</c> windows for one matching <paramref name="expectedTitle"/>.
		/// </summary>
		/// <param name="expectedTitle">The expected substring in the Windows Terminal window title.</param>
		/// <param name="matchedByTitle">When this method returns, <see langword="true"/> if a window matched <paramref name="expectedTitle"/>; otherwise, <see langword="false"/>.</param>
		/// <returns>The matching Windows Terminal handle, the first visible Windows Terminal handle as a fallback, or <see cref="IntPtr.Zero"/>.</returns>
		private static IntPtr FindWindowsTerminalWindow(string expectedTitle, out bool matchedByTitle)
		{
			matchedByTitle = false;
			IntPtr matchedHandle = IntPtr.Zero;
			IntPtr firstVisibleTerminal = IntPtr.Zero;

			IntPtr foreground = NativeMethods.GetForegroundWindow();
			if (foreground != IntPtr.Zero && IsWindowsTerminalWindow(foreground))
			{
				firstVisibleTerminal = foreground;
				if (!string.IsNullOrEmpty(expectedTitle) && WindowTitleContains(foreground, expectedTitle))
				{
					matchedByTitle = true;
					return foreground;
				}
			}

			NativeMethods.EnumWindows(
				delegate (IntPtr hWnd, IntPtr lParam)
				{
					if (!IsWindowsTerminalWindow(hWnd))
					{
						return true;
					}

					if (firstVisibleTerminal == IntPtr.Zero)
					{
						firstVisibleTerminal = hWnd;
					}

					if (!string.IsNullOrEmpty(expectedTitle) && WindowTitleContains(hWnd, expectedTitle))
					{
						matchedHandle = hWnd;
						return false;
					}

					return true;
				},
				IntPtr.Zero);

			if (matchedHandle != IntPtr.Zero)
			{
				matchedByTitle = true;
				return matchedHandle;
			}

			return firstVisibleTerminal;
		}

		/// <summary>
		/// Determines whether <paramref name="hWnd"/> identifies a visible top-level Windows Terminal window.
		/// </summary>
		/// <param name="hWnd">The window handle to inspect.</param>
		/// <returns><see langword="true"/> if the window is visible and its class name matches <see cref="WindowsTerminalWindowClass"/>; otherwise, <see langword="false"/>.</returns>
		private static bool IsWindowsTerminalWindow(IntPtr hWnd)
		{
			if (!NativeMethods.IsWindowVisible(hWnd))
			{
				return false;
			}

			StringBuilder className = new StringBuilder(64);
			if (NativeMethods.GetClassName(hWnd, className, className.Capacity) <= 0)
			{
				return false;
			}

			return string.Equals(className.ToString(), WindowsTerminalWindowClass, StringComparison.Ordinal);
		}

		/// <summary>
		/// Checks whether the title bar text of <paramref name="hWnd"/> contains <paramref name="expectedSubstring"/>.
		/// </summary>
		/// <param name="hWnd">The handle to the window whose title is queried.</param>
		/// <param name="expectedSubstring">The case-sensitive substring to search for.</param>
		/// <returns><see langword="true"/> if the window title contains <paramref name="expectedSubstring"/>; otherwise, <see langword="false"/>.</returns>
		private static bool WindowTitleContains(IntPtr hWnd, string expectedSubstring)
		{
			StringBuilder titleBuffer = new StringBuilder(512);
			if (NativeMethods.GetWindowText(hWnd, titleBuffer, titleBuffer.Capacity) <= 0)
			{
				return false;
			}

			return titleBuffer.ToString().IndexOf(expectedSubstring, StringComparison.Ordinal) >= 0;
		}

		/// <summary>
		/// Maps a <see cref="TaskbarState"/> value to its corresponding Windows Terminal OSC <c>9;4</c> state code.
		/// </summary>
		/// <param name="state">The taskbar progress state to convert.</param>
		/// <returns>The integer OSC <c>9;4</c> progress state code (<c>0</c> through <c>4</c>).</returns>
		private static int MapToOscState(TaskbarState state)
		{
			switch (state)
			{
				case TaskbarState.Normal:
					return 1;
				case TaskbarState.Error:
					return 2;
				case TaskbarState.Indeterminate:
					return 3;
				case TaskbarState.Paused:
					return 4;
				default:
					return 0;
			}
		}
	}
}