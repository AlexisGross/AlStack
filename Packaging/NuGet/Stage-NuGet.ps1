<#
.SYNOPSIS
	Orchestrates the deterministic multi-architecture build, artifact staging, and NuGet
	packaging pipeline for the AlStack solution.

.DESCRIPTION
	Resolves available Visual Studio MSBuild toolchains via vswhere.exe (VS 2017 through VS 2026),
	automatically downgrading ARM (ARM32) builds to the newest available toolset capped at v143
	when the primary toolset is v145 (VS 2026).

	Parses the .sln configuration matrix and .vcxproj <ProjectReference> dependency graph, and
	builds target projects in topological order, compiling all requested hardware architectures
	for each project before advancing to the next project.

	Isolates build outputs into a Win2D-compliant NuGet package layout (separating native
	headers, WinMD metadata, architecture-specific Runtime Identifiers, and MSBuild
	.props/.targets routing files) before invoking nuget.exe to emit .nupkg archives.

.PARAMETER Action
	Specifies the pipeline execution mode:
	  - build   : Performs an incremental MSBuild compilation of out-of-date targets (default).
	  - rebuild : Forces a clean and full recompilation of all target projects.
	  - pack    : Skips MSBuild compilation entirely and executes artifact staging and
				  NuGet packaging using previously compiled binaries in .artifacts\bin.

.PARAMETER Config
	Target MSBuild solution configuration ('Release' or 'Debug'). Default: 'Release'.
	Note: Regardless of this value, AlStack.UnitTests.Utilities is also built in its
	complementary configuration so consumer test projects can link both Release and Debug
	variants from a single NuGet package.

.PARAMETER Platforms
	One or more target hardware architectures ('x86', 'x64', 'ARM', 'ARM64').
	Default: @('x86', 'x64', 'ARM', 'ARM64').
	Normalizes legacy Win32/x86 MSBuild configurations to standard NuGet Runtime Identifiers
	('win-x86', 'win-x64', 'win-arm', 'win-arm64').

.PARAMETER BuildTargets
	Optional list of specific solution project names to compile. Automatically computes the
	transitive closure of upstream project dependencies and compiles them in topological order.
	When omitted, compiles all deliverable library projects (excluding runnable *.UnitTests
	applications unless -IncludeTests is specified).

.PARAMETER Toolset
	Optional MSVC Platform Toolset version passed to MSBuild via /p:PlatformToolset:
	  - v145 : Visual Studio 2026 (MSVC v14.5x - x86, x64, ARM64 only; ARM downgrades to <= v143)
	  - v143 : Visual Studio 2022 (MSVC v14.3x)
	  - v142 : Visual Studio 2019 (MSVC v14.2x)
	  - v141 : Visual Studio 2017 (MSVC v14.1x)
	When omitted, automatically selects the newest installed toolset on the machine.

.PARAMETER Verbosity
	Controls the amount of diagnostic information displayed by the MSBuild console logger
	(/v:<level>). Accepts both full names and standard MSBuild shorthand aliases:
	  - q / quiet      : Displays only errors, warnings, and the final build summary.
	  - m / minimal    : Displays project/target entry banners, primary build steps,
						 errors, warnings, and summary.
	  - n / normal     : Standard MSBuild output including target execution status,
						 compiler/linker command lines, errors, warnings, and summary.
						 (Used by MSBuild when this parameter is omitted.)
	  - d / detailed   : Displays target dependency evaluation, task parameters, property
						 assignments, skipped targets, and detailed timing summaries.
	  - diag / diagnostic : Maximum verbosity; dumps all initial/evaluated MSBuild
							properties, environment variables, item transformations,
							and per-target/task micro-timings.

.PARAMETER SolutionPath
	Absolute or relative path to the target .sln file. Auto-discovers the first .sln file
	located in the repository root when omitted.

.PARAMETER IncludeTests
	When specified, includes runnable UWP unit test host applications (*.UnitTests) in the
	compilation pass. Omitted by default because test host applications trigger .NET Native
	AOT compilation in Release mode without producing NuGet deliverables.

.PARAMETER EnableSigning
	When specified, allows MSBuild to sign AppX packages and manifests. Disabled by default
	(/p:AppxPackageSigningEnabled=false /p:SignManifests=false) to support certificate-free
	local and CI builds while preserving full AppX packaging diagnostics.

.PARAMETER BuildAppxBundle
	When specified, allows MSBuild to generate .appxbundle files for UWP application targets.
	Disabled by default (/p:AppxBundle=Never).

.PARAMETER NoLogo
	When specified, passes /nologo to MSBuild to suppress the startup banner and copyright notice.

.PARAMETER Pack
	When specified, invokes nuget.exe pack against all staged manifests (or the subset
	specified in -Packages) to produce .nupkg packages in -NuGetOut.

.PARAMETER NuGetOut
	Destination directory for emitted .nupkg archives.
	Defaults to '<RepoRoot>\.artifacts\NuGetOut'.

.PARAMETER ToolsDir
	Directory used to cache the bootstrapped nuget.exe CLI and the content-addressed taskbar
	progress helper assembly. Defaults to '<RepoRoot>\.artifacts\tools'.

.PARAMETER Packages
	Optional list of NuGet package IDs (without the .nuspec extension) to pack when -Pack is
	specified. Supports array or comma-separated syntax. Defaults to all 8 AlStack packages.

.EXAMPLE
	.\Stage-NuGet.ps1
	Incrementally builds all deliverable libraries in Release mode across all 4 architectures
	and stages the resulting artifacts into .artifacts\NuGetStage.

.EXAMPLE
	.\Stage-NuGet.ps1 -Action rebuild -Pack -NoLogo -Verbosity minimal
	Performs a clean full rebuild across all architectures with minimal MSBuild output and
	generates all .nupkg files in .artifacts\NuGetOut.

.EXAMPLE
	.\Stage-NuGet.ps1 -BuildTargets AlStack.Text -Platforms x64 -Verbosity quiet
	Builds AlStack.Text and its transitive dependencies (AlStack.Text.Native, AlStack.System.Native)
	for x64 only with quiet logger output.

.EXAMPLE
	.\Stage-NuGet.ps1 -Action pack -Packages AlStack.System,AlStack.Text
	Skips compilation and packs only AlStack.System and AlStack.Text from existing staged outputs.

.NOTES
	Compatible with Windows PowerShell 5.1 and PowerShell 7+.
#>
[CmdletBinding()]
param(
	[Parameter(Position = 0)]
	[ValidateSet("build", "rebuild", "pack")]
	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$options = @(
			@{ Value = "build";   Tip = "Incremental build of out-of-date project targets (default)." },
			@{ Value = "rebuild"; Tip = "Forces clean and full recompilation of all project targets." },
			@{ Value = "pack";    Tip = "Skips compilation and runs staging + NuGet packaging from existing binaries." }
		)
		foreach ($opt in $options) {
			if ($opt.Value -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($opt.Value, $opt.Value, 'ParameterValue', $opt.Tip)
			}
		}
	})]
	[string]$Action = "build",

	[Parameter(Position = 1)]
	[ValidateNotNullOrEmpty()]
	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$options = @(
			@{ Value = "Release"; Tip = "Optimized release configuration (default)." },
			@{ Value = "Debug";   Tip = "Unoptimized debug configuration with full symbols." }
		)
		foreach ($opt in $options) {
			if ($opt.Value -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($opt.Value, $opt.Value, 'ParameterValue', $opt.Tip)
			}
		}
	})]
	[string]$Config = "Release",

	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$alreadySelected = @()
		if ($null -ne $fakeBoundParameters -and $fakeBoundParameters.ContainsKey('Platforms')) {
			$alreadySelected = @($fakeBoundParameters['Platforms'])
		}
		$options = @(
			@{ Value = "x86";   Tip = "32-bit x86 / Win32 architecture (win-x86)." },
			@{ Value = "x64";   Tip = "64-bit x86-64 architecture (win-x64)." },
			@{ Value = "ARM";   Tip = "32-bit ARMv7 architecture (win-arm)." },
			@{ Value = "ARM64"; Tip = "64-bit ARMv8 / AArch64 architecture (win-arm64)." }
		)
		foreach ($opt in $options) {
			if ($opt.Value -notin $alreadySelected -and $opt.Value -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($opt.Value, $opt.Value, 'ParameterValue', $opt.Tip)
			}
		}
	})]
	[string[]]$Platforms = @("x86", "x64", "ARM", "ARM64"),

	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$alreadySelected = @()
		$includeTestsFlag = $false
		if ($null -ne $fakeBoundParameters) {
			if ($fakeBoundParameters.ContainsKey('BuildTargets')) {
				$alreadySelected = @($fakeBoundParameters['BuildTargets'])
			}
			if ($fakeBoundParameters.ContainsKey('IncludeTests')) {
				$includeTestsFlag = [bool]$fakeBoundParameters['IncludeTests']
			}
		}

		$baseDir = $PSScriptRoot
		if ([string]::IsNullOrWhiteSpace($baseDir) -and $null -ne $commandAst -and $commandAst.CommandElements.Count -gt 0) {
			$cmdText = $commandAst.CommandElements[0].ToString().Trim('"', "'")
			$resolvedCmd = Get-Command -Name $cmdText -ErrorAction SilentlyContinue
			if ($null -ne $resolvedCmd -and -not [string]::IsNullOrWhiteSpace($resolvedCmd.Source)) {
				$baseDir = Split-Path -Path $resolvedCmd.Source -Parent
			}
		}

		$projects = [ordered]@{}
		if (-not [string]::IsNullOrWhiteSpace($baseDir)) {
			$repoRoot = [System.IO.Path]::GetFullPath((Join-Path $baseDir "..\.."))
			$slnFile = Get-ChildItem -Path $repoRoot -Filter "*.sln" -File -ErrorAction SilentlyContinue | Select-Object -First 1
			if ($null -ne $slnFile) {
				$slnText = Get-Content -Path $slnFile.FullName -Raw -ErrorAction SilentlyContinue
				$matches = [regex]::Matches($slnText, '(?m)^\s*Project\("\{([^}]+)\}"\)\s*=\s*"([^"]+)",\s*"([^"]+)"')
				foreach ($m in $matches) {
					if ($m.Groups[1].Value -eq "2150E333-8FDC-42A3-9474-1A3956D46DE8") { continue }
					$name = $m.Groups[2].Value
					$relPath = $m.Groups[3].Value
					if (-not $includeTestsFlag -and $name -match '\.UnitTests$') { continue }
					$projects[$name] = "Solution project: $relPath"
				}
			}
		}

		if ($projects.Count -eq 0) {
			foreach ($fallbackName in @(
				"AlStack.System.Native", "AlStack.Data.Encoding.Native", "AlStack.Text.Native",
				"AlStack.System", "AlStack.Data.Encoding", "AlStack.Text",
				"AlStack.UI.Xaml.Controls", "AlStack.UnitTests.Utilities"
			)) {
				$projects[$fallbackName] = "AlStack solution project"
			}
		}

		foreach ($projName in $projects.Keys) {
			if ($projName -notin $alreadySelected -and $projName -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($projName, $projName, 'ParameterValue', $projects[$projName])
			}
		}
	})]
	[string[]]$BuildTargets = @(),

	[ValidateSet("v141", "v142", "v143", "v145", "")]
	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$options = @(
			@{ Value = "v145"; Tip = "Visual Studio 2026 MSVC Platform Toolset (ARM32 downgrades to <= v143)." },
			@{ Value = "v143"; Tip = "Visual Studio 2022 MSVC Platform Toolset." },
			@{ Value = "v142"; Tip = "Visual Studio 2019 MSVC Platform Toolset." },
			@{ Value = "v141"; Tip = "Visual Studio 2017 MSVC Platform Toolset." }
		)
		foreach ($opt in $options) {
			if ($opt.Value -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($opt.Value, $opt.Value, 'ParameterValue', $opt.Tip)
			}
		}
	})]
	[string]$Toolset = "",

	[ValidateSet("q", "quiet", "m", "minimal", "n", "normal", "d", "detailed", "diag", "diagnostic", "")]
	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$levels = @(
			@{ Value = "quiet";      Alias = "q";    Tip = "Quiet (q): Errors, warnings, and final summary only." },
			@{ Value = "minimal";    Alias = "m";    Tip = "Minimal (m): Project banners, key steps, errors, warnings, and summary." },
			@{ Value = "normal";     Alias = "n";    Tip = "Normal (n): Standard target status, tool invocations, errors, warnings, and summary." },
			@{ Value = "detailed";   Alias = "d";    Tip = "Detailed (d): Target dependency evaluation, task parameters, properties, and timings." },
			@{ Value = "diagnostic"; Alias = "diag"; Tip = "Diagnostic (diag): Full property/environment dump, item transforms, and micro-timings." }
		)
		foreach ($lvl in $levels) {
			if ($lvl.Value -like "$wordToComplete*" -or (-not [string]::IsNullOrEmpty($wordToComplete) -and $lvl.Alias -like "$wordToComplete*")) {
				[System.Management.Automation.CompletionResult]::new($lvl.Value, $lvl.Value, 'ParameterValue', $lvl.Tip)
			}
		}
	})]
	[string]$Verbosity = "",

	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		[System.Management.Automation.CompletionCompleters]::CompleteFilename($wordToComplete) |
			Where-Object { $_.CompletionText -match '(\.sln|[/\\])["'']?$' }
	})]
	[string]$SolutionPath = "",

	[switch]$IncludeTests,
	[switch]$EnableSigning,
	[switch]$BuildAppxBundle,
	[switch]$NoLogo,
	[switch]$Pack,

	[string]$NuGetOut = "",
	[string]$ToolsDir = "",

	[ArgumentCompleter({
		param($commandName, $parameterName, $wordToComplete, $commandAst, $fakeBoundParameters)
		$alreadySelected = @()
		if ($null -ne $fakeBoundParameters -and $fakeBoundParameters.ContainsKey('Packages')) {
			$alreadySelected = @($fakeBoundParameters['Packages'])
		}

		$baseDir = $PSScriptRoot
		if ([string]::IsNullOrWhiteSpace($baseDir) -and $null -ne $commandAst -and $commandAst.CommandElements.Count -gt 0) {
			$cmdText = $commandAst.CommandElements[0].ToString().Trim('"', "'")
			$resolvedCmd = Get-Command -Name $cmdText -ErrorAction SilentlyContinue
			if ($null -ne $resolvedCmd -and -not [string]::IsNullOrWhiteSpace($resolvedCmd.Source)) {
				$baseDir = Split-Path -Path $resolvedCmd.Source -Parent
			}
		}

		$pkgIds = @()
		if (-not [string]::IsNullOrWhiteSpace($baseDir)) {
			$pkgIds = @(Get-ChildItem -Path $baseDir -Filter "*.nuspec" -File -ErrorAction SilentlyContinue |
				ForEach-Object { [System.IO.Path]::GetFileNameWithoutExtension($_.Name) })
		}
		if ($pkgIds.Count -eq 0) {
			$pkgIds = @(
				"AlStack.Text", "AlStack.Data.Encoding", "AlStack.System",
				"AlStack.Text.Native", "AlStack.Data.Encoding.Native", "AlStack.System.Native",
				"AlStack.UI.Xaml.Controls", "AlStack.UnitTests.Utilities"
			)
		}

		foreach ($id in $pkgIds) {
			if ($id -notin $alreadySelected -and $id -like "$wordToComplete*") {
				[System.Management.Automation.CompletionResult]::new($id, $id, 'ParameterValue', "NuGet manifest: $id.nuspec")
			}
		}
	})]
	[string[]]$Packages = @()
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

# Keep PowerShell and native-tool text on the same encoding for redirected console output.
$script:OriginalConsoleOutputEncoding = [Console]::OutputEncoding
$script:OriginalPowerShellOutputEncoding = $OutputEncoding
$utf8ConsoleEncoding = [System.Text.UTF8Encoding]::new($false)

# ============================================================================
# 1. ENVIRONMENT PATHS, LOCALIZATION TABLES & PIPELINE STATE
# ============================================================================
$scriptDir = if (-not [string]::IsNullOrWhiteSpace($PSScriptRoot)) { $PSScriptRoot } else { (Get-Location).Path }
$AlStackRoot = (Resolve-Path (Join-Path $scriptDir "..\..")).Path
$ArtifactsRoot = Join-Path $AlStackRoot ".artifacts"

if ([string]::IsNullOrWhiteSpace($NuGetOut)) { $NuGetOut = Join-Path $ArtifactsRoot "NuGetOut" }
if ([string]::IsNullOrWhiteSpace($ToolsDir)) { $ToolsDir = Join-Path $ArtifactsRoot "tools" }

$uiLang = (Get-UICulture).TwoLetterISOLanguageName
$l10n = @{
	"en" = @{
		"InitOps"        = "Packaging process"
		"OpMode"         = "Operation"
		"ActionBuild"    = "Incremental build"
		"ActionRebuild"  = "Clean rebuild"
		"ActionPack"     = "Package existing artifacts"
		"RootPath"       = "Repository root"
		"Targets"        = "Architectures"
		"Configuration"  = "Configuration"
		"Verbosity"      = "MSBuild verbosity"
		"VerbDefault"    = "Unspecified (MSBuild assumes 'Normal')"
		"VerbQuiet"      = "Quiet"
		"VerbMinimal"    = "Minimal"
		"VerbNormal"     = "Normal"
		"VerbDetailed"   = "Detailed"
		"VerbDiagnostic" = "Diagnostic"
		"OutputHub"      = "NuGet Output"
		"SlnNotFound"    = "Error: No .sln file was found in '{0}'. Provide -SolutionPath explicitly."
		"VSNotFound"     = "Error: vswhere.exe was not found at '{0}'. Visual Studio is required."
		"MSBNotFound"    = "Error: No compatible Visual Studio installation (2017-2026) with MSBuild and C++ toolsets was found."
		"ToolsetNotFound"= "Error: PlatformToolset '{0}' is not installed in any detected Visual Studio instance."
		"ArmToolsetMiss" = "Error: Toolset '{0}' does not support target architecture '{1}', and no fallback toolset (v143, v142, or v141) with support for '{1}' was found. Install the MSVC C++ build tools for '{1}' through Visual Studio Installer."
		"ArmDowngrade"   = "[Warning] PlatformToolset '{0}' (VS 2026) no longer supports target architecture '{3}'. Builds for '{3}' will use '{1}' ({2}); other architectures will use '{0}'."
		"TargetNotFound" = "Error: Build target '{0}' does not exist in solution '{1}'."
		"NugetBoot"      = "`n  -> nuget.exe was not found in PATH or the local cache. Downloading it to {0}..."
		"NugetBootFail"  = "Error: nuget.exe could not be downloaded to '{0}'."
		"BuildStart"     = "`n{0}>------ Build started at {1}: solution: {2}, project: {3}, configuration: {4} {5}, toolset: {6} ------`n"
		"RebuildStart"   = "`n{0}>------ Clean rebuild started at {1}: solution: {2}, project: {3}, configuration: {4} {5}, toolset: {6} ------`n"
		"BuildSkipSln"   = "  -> Skipping '{0}': disabled in the .sln configuration for {1}|{2}"
		"BuildFail"      = "`n[Error] Build failed for '{0}'. Exit code: {1}."
		"AbortPipeline"  = "Pipeline execution aborted to prevent invalid artifact staging."
		"PackSkip"       = "`nPack operation: skipping MSBuild compilation."
		"StagingSucc"    = "`nArtifacts prepared at: {0}"
		"ErrStaging"     = "Error: Build output for {0} was not found at {1}. Build that configuration and architecture before packing, or leave the architecture out with -Platforms."
		"WarnNoWinmd"    = "WinMD metadata for {0} was not found in the selected architectures."
		"WarnNoNuspec"   = "Manifest not found: {0}."
		"ErrNoPackages"  = "No .nupkg artifacts were generated. Verify your .nuspec files location."
		"UnknownPackages"= "Error: Unsupported NuGet package ID(s): {0}."
		"PackCLIError"   = "`n[Error] NuGet exited with code {0} while processing {1}."
		"ReportTitle"    = "Stage durations"
		"TotalTime"      = "Total time"
		"TitleInit"      = "Preparing {0}..."
		"TitleBuild"     = "Building {0}: {1}% | Project: {2} ({3}/{4}) | Configuration: {5} {6} ({7}/{8})"
		"TitleStaging"   = "Staging {0}: {1}% | Package: {2} ({3}/{4})"
		"TitlePacking"   = "Packing {0}: {1}% | Package: {2} ({3}/{4})"
		"PackageStageStart" = "Preparing package assets for {0} ({1}/{2})..."
		"PackageCreationStart" = "Creating NuGet package {0} ({1}/{2})..."
		"MetricBuild"    = "Build ({0}): {1}"
		"MetricComp"     = "{0} ({1}): {2}"
		"CompBuildNotice"= "Building {0} ({1}) so the package contains both configurations."
		"MetricStaging"  = "Artifact staging"
		"MetricPacking"  = "Package generation"
		"StatusSuccess"  = "Success"
		"StatusFailure"  = "Failed"
		"TimeFormatHint" = "MM:SS.mmm"
	}
	"es" = @{
		"InitOps"        = "Proceso de compilación y empaquetado"
		"OpMode"         = "Operación"
		"ActionBuild"    = "Compilación incremental"
		"ActionRebuild"  = "Compilación limpia"
		"ActionPack"     = "Empaquetado de artefactos existentes"
		"RootPath"       = "Raíz del repositorio"
		"Targets"        = "Arquitecturas"
		"Configuration"  = "Configuración"
		"Verbosity"      = "Nivel de detalle de MSBuild"
		"VerbDefault"    = "No especificado (MSBuild asume 'Normal')"
		"VerbQuiet"      = "Silencioso"
		"VerbMinimal"    = "Mínimo"
		"VerbNormal"     = "Normal"
		"VerbDetailed"   = "Detallado"
		"VerbDiagnostic" = "Diagnóstico"
		"OutputHub"      = "Salida NuGet"
		"SlnNotFound"    = "Error: No se encontró ningún archivo .sln en '{0}'. Indique -SolutionPath explícitamente."
		"VSNotFound"     = "Error: No se encontró vswhere.exe en '{0}'. Se requiere Visual Studio."
		"MSBNotFound"    = "Error: No se encontró una instalación compatible de Visual Studio (2017-2026) con MSBuild y las herramientas de C++."
		"ToolsetNotFound"= "Error: El PlatformToolset '{0}' no está instalado en ninguna instancia detectada de Visual Studio."
		"ArmToolsetMiss" = "Error: El toolset '{0}' no admite la arquitectura objetivo '{1}' y no se encontró un toolset alternativo (v143, v142 o v141) compatible con '{1}'. Instale las herramientas de compilación C++ de MSVC para '{1}' desde Visual Studio Installer."
		"ArmDowngrade"   = "[Advertencia] PlatformToolset '{0}' (VS 2026) ya no admite la arquitectura objetivo '{3}'. Las compilaciones de '{3}' usarán '{1}' ({2}); las demás arquitecturas usarán '{0}'."
		"TargetNotFound" = "Error: El proyecto objetivo '{0}' no existe en la solución '{1}'."
		"NugetBoot"      = "`n  -> No se encontró nuget.exe en PATH ni en la caché local. Se descargará en {0}..."
		"NugetBootFail"  = "Error: No se pudo descargar nuget.exe en '{0}'."
		"BuildStart"     = "`n{0}>------ Compilación iniciada a las {1}: solución: {2}, proyecto: {3}, configuración: {4} {5}, toolset: {6} ------`n"
		"RebuildStart"   = "`n{0}>------ Recompilación limpia iniciada a las {1}: solución: {2}, proyecto: {3}, configuración: {4} {5}, toolset: {6} ------`n"
		"BuildSkipSln"   = "  -> Se omite '{0}': está deshabilitado en la configuración de .sln para {1}|{2}"
		"BuildFail"      = "`n[Error] Falló la compilación de '{0}'. Código de salida: {1}."
		"AbortPipeline"  = "Se detuvo el proceso para evitar preparar artefactos no válidos."
		"PackSkip"       = "`nOperación de empaquetado: se omite la compilación de MSBuild."
		"StagingSucc"    = "`nArtefactos preparados en: {0}"
		"ErrStaging"     = "Error: No se encontró la salida de compilación de {0} en {1}. Compile esa configuración y arquitectura antes de empaquetar, u omita la arquitectura con -Platforms."
		"WarnNoWinmd"    = "No se encontraron metadatos WinMD de {0} en las arquitecturas seleccionadas."
		"WarnNoNuspec"   = "No se encontró el manifiesto {0}."
		"ErrNoPackages"  = "Error: No se generó ningún paquete .nupkg. Revise los archivos .nuspec seleccionados."
		"UnknownPackages"= "Error: Identificador(es) de paquete NuGet no admitido(s): {0}."
		"PackCLIError"   = "`n[Error] NuGet terminó con el código {0} al procesar {1}."
		"ReportTitle"    = "Duración de las etapas"
		"TotalTime"      = "Tiempo total"
		"TitleInit"      = "Preparando {0}..."
		"TitleBuild"     = "Compilando {0}: {1}% | Proyecto: {2} ({3}/{4}) | Configuración: {5} {6} ({7}/{8})"
		"TitleStaging"   = "Ensamblando {0}: {1}% | Paquete: {2} ({3}/{4})"
		"TitlePacking"   = "Empaquetando {0}: {1}% | Paquete: {2} ({3}/{4})"
		"PackageStageStart" = "Preparando los archivos del paquete {0} ({1}/{2})..."
		"PackageCreationStart" = "Generando el paquete NuGet {0} ({1}/{2})..."
		"MetricBuild"    = "Compilación ({0}): {1}"
		"MetricComp"     = "{0} ({1}): {2}"
		"CompBuildNotice"= "Compilando {0} ({1}) para incluir ambas configuraciones en el paquete."
		"MetricStaging"  = "Preparación de artefactos"
		"MetricPacking"  = "Generación de paquetes"
		"StatusSuccess"  = "Correcto"
		"StatusFailure"  = "Error"
		"TimeFormatHint" = "MM:SS.mmm"
	}
}

$l = if ($l10n.ContainsKey($uiLang)) { $l10n[$uiLang] } else { $l10n["en"] }

$globalTimer = [System.Diagnostics.Stopwatch]::StartNew()
$metrics = [ordered]@{}
$global:DisabledTargets = @{}
$pipelineExitCode = 0
$buildSequence = 0

# Isolated temporary staging directory prevents partial/corrupt staging trees on build failure.
$StageRoot = Join-Path $ArtifactsRoot "NuGetStage"
$TmpStage  = Join-Path $ArtifactsRoot ".tmp_stage_${Config}_$([guid]::NewGuid().ToString('N'))"

if (-not $SolutionPath) {
	$slnCandidates = @(Get-ChildItem -Path $AlStackRoot -Filter "*.sln" -File)
	if ($slnCandidates.Count -eq 0) { throw ($l.SlnNotFound -f $AlStackRoot) }
	$SolutionPath = $slnCandidates[0].FullName
}

$SolutionName = [System.IO.Path]::GetFileNameWithoutExtension($SolutionPath)
$SolutionDirWithSlash = (Split-Path $SolutionPath -Parent).TrimEnd('\') + '\'
$SolutionFileName = Split-Path $SolutionPath -Leaf

$verbosityMapping = @{
	"q" = $l.VerbQuiet; "quiet" = $l.VerbQuiet
	"m" = $l.VerbMinimal; "minimal" = $l.VerbMinimal
	"n" = $l.VerbNormal; "normal" = $l.VerbNormal
	"d" = $l.VerbDetailed; "detailed" = $l.VerbDetailed
	"diag" = $l.VerbDiagnostic; "diagnostic" = $l.VerbDiagnostic
	"" = $l.VerbDefault
}
$displayVerbosity = $verbosityMapping[$Verbosity.ToLowerInvariant()]

# ============================================================================
# 2. TASKBAR & CONSOLE TITLE HUD CONTROLLER (TaskbarProgress.cs)
# ============================================================================
$script:OriginalWindowTitle = $null
try { $script:OriginalWindowTitle = $Host.UI.RawUI.WindowTitle } catch {}
$script:IsWindowsTerminal = -not [string]::IsNullOrEmpty($env:WT_SESSION)

<#
.SYNOPSIS
	Compiles and loads the COM/VT taskbar progress helper from a content-addressed cache.
.DESCRIPTION
	Computes a SHA-256 hash of TaskbarProgress.cs and caches the compiled helper as
	$ToolsDir\TaskbarProgress.<hash>.dll. An unchanged source file reuses the cached assembly.
.PARAMETER MSBuildExe
	Optional path to MSBuild.exe used to locate the bundled Roslyn C# compiler.
#>
function Initialize-TaskbarHelper([string]$MSBuildExe = "") {
	$csPath = Join-Path $scriptDir "TaskbarProgress.cs"
	if (-not (Test-Path -LiteralPath $csPath)) { return }

	try {
		if (-not ([System.Management.Automation.PSTypeName]'AlStack.BuildTools.TaskbarProgress').Type) {
			if (-not (Test-Path -LiteralPath $ToolsDir)) {
				$null = New-Item -ItemType Directory -Path $ToolsDir -Force
			}

			$fileHash = (Get-FileHash -LiteralPath $csPath -Algorithm SHA256).Hash
			$taskbarDll = Join-Path $ToolsDir "TaskbarProgress.$fileHash.dll"

			if (-not (Test-Path -LiteralPath $taskbarDll)) {
				$tempDllName = "TaskbarProgress.{0}.{1}.{2}.tmp.dll" -f $fileHash, $PID, [guid]::NewGuid().ToString("N")
				$tempDllPath = Join-Path $ToolsDir $tempDllName
				$cscCandidates = @()
				if (-not [string]::IsNullOrWhiteSpace($MSBuildExe)) {
					$msbuildDir = Split-Path -Path $MSBuildExe -Parent
					$cscCandidates += Join-Path $msbuildDir "Roslyn\csc.exe"
				}
				$cscCandidates += @(
					(Join-Path $env:WINDIR "Microsoft.NET\Framework64\v4.0.30319\csc.exe"),
					(Join-Path $env:WINDIR "Microsoft.NET\Framework\v4.0.30319\csc.exe")
				)
				$cscExe = $cscCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
				if (-not $cscExe) { return }

				$cscArguments = @(
					"/nologo",
					"/target:library",
					"/optimize+",
					"/out:$tempDllPath",
					"/reference:System.dll",
					"/reference:System.Core.dll",
					$csPath
				)
				$compilerOutput = @(& $cscExe @cscArguments 2>&1)
				$compilerExitCode = $LASTEXITCODE
				if ($compilerExitCode -ne 0 -or -not (Test-Path -LiteralPath $tempDllPath)) {
					$compilerDetails = $compilerOutput -join [Environment]::NewLine
					if (Test-Path -LiteralPath $tempDllPath) {
						Remove-Item -LiteralPath $tempDllPath -Force -ErrorAction SilentlyContinue
					}
					Write-Warning ("Taskbar progress helper compilation failed:`n$compilerDetails".Trim())
					return
				}

				if (Test-Path -LiteralPath $taskbarDll) {
					Remove-Item -LiteralPath $tempDllPath -Force
				} else {
					try {
						[System.IO.File]::Move($tempDllPath, $taskbarDll)
					} catch {
						if (Test-Path -LiteralPath $taskbarDll) {
							Remove-Item -LiteralPath $tempDllPath -Force -ErrorAction SilentlyContinue
						} else {
							throw
						}
					}
				}
			}

			Add-Type -Path $taskbarDll -ErrorAction Stop
		}
	}
	catch {
		Write-Warning "Taskbar progress integration could not be initialized: $_"
	}
}

<#
.SYNOPSIS
	Updates the console window title and Windows taskbar progress bar.
.DESCRIPTION
	Converts fractional progress weights into 10,000-step permille units to avoid integer
	truncation at low percentages, enforcing a minimum visible floor of 1.5% (150/10000)
	during active non-error execution. Dispatches updates via ITaskbarList3 COM and
	Windows Terminal OSC 9;4 escape sequences.
#>
function Set-HudProgress([string]$Title, [double]$CurrentWeight, [double]$TotalWeight, [bool]$IsError = $false) {
	$ratio = if ($TotalWeight -gt 0.0) {
		[Math]::Min(1.0, [Math]::Max(0.0, $CurrentWeight / $TotalWeight))
	} else { 0.0 }

	$permille = [uint64][Math]::Round($ratio * 10000.0)
	if (-not $IsError -and $permille -lt [uint64]150) {
		$permille = [uint64]150
	}
	$pct = [int][Math]::Floor($ratio * 100.0)

	if ($null -ne ([System.Management.Automation.PSTypeName]'AlStack.BuildTools.TaskbarProgress').Type) {
		$state = if ($IsError) {
			[AlStack.BuildTools.TaskbarState]::Error
		} else {
			[AlStack.BuildTools.TaskbarState]::Normal
		}
		[AlStack.BuildTools.TaskbarProgress]::Update($Title, $permille, [uint64]10000, $state)
		return
	}

	try { if ($null -ne $Host.UI.RawUI) { $Host.UI.RawUI.WindowTitle = $Title } } catch {}
	if ($script:IsWindowsTerminal -and -not [Console]::IsOutputRedirected) {
		$wtState = if ($IsError) { 2 } else { 1 }
		try { [Console]::Write("$([char]27)]9;4;$wtState;$pct$([char]7)") } catch {}
	}
}

<#
.SYNOPSIS
	Clears the taskbar progress indicator and restores the original console window title.
#>
function Reset-HudProgress {
	if ($null -ne ([System.Management.Automation.PSTypeName]'AlStack.BuildTools.TaskbarProgress').Type) {
		[AlStack.BuildTools.TaskbarProgress]::Reset($script:OriginalWindowTitle)
		return
	}

	if ($script:IsWindowsTerminal -and -not [Console]::IsOutputRedirected) {
		try { [Console]::Write("$([char]27)]9;4;0$([char]7)") } catch {}
	}
	try {
		if ($null -ne $script:OriginalWindowTitle -and $null -ne $Host.UI.RawUI) {
			$Host.UI.RawUI.WindowTitle = $script:OriginalWindowTitle
		}
	} catch {}
}

# ============================================================================
# 3. TOOLCHAIN RESOLUTION, SOLUTION MATRIX & TOPOLOGICAL DEPENDENCY GRAPH
# ============================================================================

<#
.SYNOPSIS
	Tests whether a specific Visual Studio installation supports a given MSVC PlatformToolset
	and target architecture by inspecting VCTargets PlatformToolsets directories.
#>
function Test-VSInstanceToolsetSupport([string]$VsInstallPath, [string]$CandidateToolset, [string]$TargetArch) {
	if ($CandidateToolset -eq "v145" -and $TargetArch -eq "ARM") {
		return $false
	}

	$platformDirName = if ($TargetArch -eq "x86") { "Win32" } else { $TargetArch }

	# VS 2019 (v160), VS 2022 (v170), VS 2026 (v180)
	$vcRoot = Join-Path $VsInstallPath "MSBuild\Microsoft\VC"
	if (Test-Path $vcRoot) {
		$toolsetFolders = @(Get-ChildItem -Path $vcRoot -Directory -Filter "v*" -ErrorAction SilentlyContinue |
			ForEach-Object { Join-Path $_.FullName "Platforms\$platformDirName\PlatformToolsets\$CandidateToolset" } |
			Where-Object { Test-Path $_ })
		if ($toolsetFolders.Count -gt 0) {
			return $true
		}
	}

	# VS 2017 (15.x)
	$vs2017ToolsetDir = Join-Path $VsInstallPath "Common7\IDE\VC\VCTargets\Platforms\$platformDirName\PlatformToolsets\$CandidateToolset"
	if (Test-Path $vs2017ToolsetDir) {
		return $true
	}

	return $false
}

<#
.SYNOPSIS
	Discovers all installed Visual Studio instances (2017-2026) and resolves the optimal
	MSBuild.exe + PlatformToolset pair for each target architecture.
.DESCRIPTION
	Selects the newest available toolset (v145 -> v143 -> v142 -> v141) unless explicitly
	pinned via -Toolset. When the primary toolset is v145 (VS 2026) and ARM (ARM32) is among
	the requested platforms, resolves the newest installed toolset capped at v143 for ARM and
	emits a pre-build downgrade warning.
#>
function Resolve-Toolchain([string]$RequestedToolset, [string[]]$TargetPlatforms) {
	$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
	if (-not (Test-Path $vswhere)) { throw ($l.VSNotFound -f $vswhere) }

	# Query VS 2017 (15.0) through VS 2026 (18.x), sorted newest first.
	$rawInstances = @(& $vswhere -version "[15.0,19.0)" -requires Microsoft.Component.MSBuild -property installationPath)
	$vsInstances = @()
	foreach ($instPath in $rawInstances) {
		if ([string]::IsNullOrWhiteSpace($instPath) -or -not (Test-Path $instPath)) { continue }
		$msbuild = Join-Path $instPath "MSBuild\Current\Bin\MSBuild.exe"
		if (-not (Test-Path $msbuild)) {
			$msbuild = Join-Path $instPath "MSBuild\15.0\Bin\MSBuild.exe"
		}
		if (Test-Path $msbuild) {
			$vsInstances += @{
				InstallPath = $instPath
				MSBuildExe  = $msbuild
			}
		}
	}

	if ($vsInstances.Count -eq 0) { throw $l.MSBNotFound }

	$toolsetCatalog = @(
		@{ Id = "v145"; VsLabel = "VS 2026" },
		@{ Id = "v143"; VsLabel = "VS 2022" },
		@{ Id = "v142"; VsLabel = "VS 2019" },
		@{ Id = "v141"; VsLabel = "VS 2017" }
	)

	# Helper closure to locate the newest VS instance supporting a given toolset + architecture.
	$findProvider = {
		param([string]$tsId, [string]$arch)
		foreach ($inst in $vsInstances) {
			if (Test-VSInstanceToolsetSupport -VsInstallPath $inst.InstallPath -CandidateToolset $tsId -TargetArch $arch) {
				return $inst.MSBuildExe
			}
		}
		return $null
	}

	# Probe architecture for general capability (prefer first non-ARM platform, else x64).
	$probeArch = @($TargetPlatforms | Where-Object { $_ -ne "ARM" } | Select-Object -First 1)
	$generalProbe = if ($probeArch.Count -gt 0) { $probeArch[0] } else { "x64" }

	$primaryToolset = ""
	$primaryMSBuild = $null

	if (-not [string]::IsNullOrWhiteSpace($RequestedToolset)) {
		$primaryMSBuild = & $findProvider $RequestedToolset $generalProbe
		if ($null -eq $primaryMSBuild) {
			throw ($l.ToolsetNotFound -f $RequestedToolset)
		}
		$primaryToolset = $RequestedToolset
	} else {
		foreach ($entry in $toolsetCatalog) {
			$candidateMsb = & $findProvider $entry.Id $generalProbe
			if ($null -ne $candidateMsb) {
				$primaryToolset = $entry.Id
				$primaryMSBuild = $candidateMsb
				break
			}
		}
		if ($null -eq $primaryMSBuild) {
			throw $l.MSBNotFound
		}
	}

	$perArch = @{}
	foreach ($arch in $TargetPlatforms) {
		$perArch[$arch] = @{
			Toolset    = $primaryToolset
			MSBuildExe = $primaryMSBuild
		}
	}

	$armArchitecture = "ARM"
	$armDowngraded = $false
	$armToolset = $primaryToolset
	$armVsLabel = ""

	if ("ARM" -in $TargetPlatforms) {
		if ($primaryToolset -eq "v145") {
			$armResolved = $false
			foreach ($entry in ($toolsetCatalog | Where-Object { $_.Id -ne "v145" })) {
			$armMsb = & $findProvider $entry.Id $armArchitecture
				if ($null -ne $armMsb) {
					$perArch["ARM"] = @{
						Toolset    = $entry.Id
						MSBuildExe = $armMsb
					}
					$armDowngraded = $true
					$armToolset = $entry.Id
					$armVsLabel = $entry.VsLabel
					$armResolved = $true
					break
				}
			}
			if (-not $armResolved) {
				throw ($l.ArmToolsetMiss -f $primaryToolset, $armArchitecture)
			}
		} else {
			# Verify the chosen toolset (< v145) actually has ARM32 build tools installed.
			$armMsb = & $findProvider $primaryToolset $armArchitecture
			if ($null -eq $armMsb) {
				throw ($l.ToolsetNotFound -f "$primaryToolset ($armArchitecture)")
			}
			$perArch["ARM"] = @{
				Toolset    = $primaryToolset
				MSBuildExe = $armMsb
			}
		}
	}

	return @{
		PrimaryToolset = $primaryToolset
		PrimaryMSBuild = $primaryMSBuild
		PerArch        = $perArch
		ArmDowngraded  = $armDowngraded
		ArmArchitecture = $armArchitecture
		ArmToolset     = $armToolset
		ArmVsLabel     = $armVsLabel
	}
}

<#
.SYNOPSIS
	Resolves nuget.exe from PATH or downloads the official CLI binary into $ToolsDir.
.OUTPUTS
	System.String containing the full path to nuget.exe.
#>
function Resolve-NuGet {
	$systemNuget = Get-Command "nuget.exe" -ErrorAction SilentlyContinue
	if ($systemNuget) { return $systemNuget.Source }

	$localNuget = Join-Path $ToolsDir "nuget.exe"
	if (Test-Path -LiteralPath $localNuget -PathType Leaf) {
		$cachedNuget = Get-Item -LiteralPath $localNuget
		if ($cachedNuget.Length -gt 0) { return $localNuget }
		Remove-Item -LiteralPath $localNuget -Force
	}

	Write-Host ($l.NugetBoot -f $localNuget) -ForegroundColor Yellow
	if (-not (Test-Path -LiteralPath $ToolsDir -PathType Container)) {
		$null = New-Item -ItemType Directory -Path $ToolsDir -Force
	}

	$downloadUrl = "https://dist.nuget.org/win-x86-commandline/latest/nuget.exe"
	$downloadTemp = Join-Path $ToolsDir ("nuget.exe.{0}.download" -f [guid]::NewGuid().ToString("N"))
	try {
		Invoke-WebRequest -Uri $downloadUrl -OutFile $downloadTemp -UseBasicParsing
		$downloadedNuget = Get-Item -LiteralPath $downloadTemp -ErrorAction SilentlyContinue
		if ($null -eq $downloadedNuget -or $downloadedNuget.Length -eq 0) {
			throw ($l.NugetBootFail -f $localNuget)
		}
		[System.IO.File]::Move($downloadTemp, $localNuget)
	} catch {
		if (Test-Path -LiteralPath $downloadTemp) {
			Remove-Item -LiteralPath $downloadTemp -Force -ErrorAction SilentlyContinue
		}
		$cachedNuget = Get-Item -LiteralPath $localNuget -ErrorAction SilentlyContinue
		if ($null -ne $cachedNuget -and $cachedNuget.Length -gt 0) { return $localNuget }
		throw ($l.NugetBootFail -f $localNuget)
	}

	if (-not (Test-Path -LiteralPath $localNuget -PathType Leaf)) {
		throw ($l.NugetBootFail -f $localNuget)
	}
	return $localNuget
}

<#
.SYNOPSIS
	Expands common MSBuild path macros in a <ProjectReference Include="..."> attribute.
.DESCRIPTION
	Resolves $(SolutionDir), $(MSBuildThisFileDirectory), $(MSBuildProjectDirectory), and
	$(AlStackRoot) safely without regex backreference interpretation.
#>
function Resolve-MSBuildProjectPath([string]$RawInclude, [string]$ProjectDir) {
	$expanded = $RawInclude.Trim()
	$projDirWithSlash = $ProjectDir.TrimEnd('\') + '\'
	$rootWithSlash = $AlStackRoot.TrimEnd('\') + '\'

	$expanded = [regex]::Replace($expanded, '\$\(SolutionDir\)', $SolutionDirWithSlash.Replace('$', '$$'), [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
	$expanded = [regex]::Replace($expanded, '\$\(MSBuildThisFileDirectory\)', $projDirWithSlash.Replace('$', '$$'), [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
	$expanded = [regex]::Replace($expanded, '\$\(MSBuildProjectDirectory\)', $projDirWithSlash.Replace('$', '$$'), [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
	$expanded = [regex]::Replace($expanded, '\$\(AlStackRoot\)', $rootWithSlash.Replace('$', '$$'), [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
	$expanded = $expanded.Replace('/', '\')

	if ($expanded.IndexOf('$(') -ge 0) {
		return $null
	}

	try {
		if ([System.IO.Path]::IsPathRooted($expanded)) {
			return [System.IO.Path]::GetFullPath($expanded).ToLowerInvariant()
		}
		return [System.IO.Path]::GetFullPath((Join-Path $ProjectDir $expanded)).ToLowerInvariant()
	}
	catch {
		return $null
	}
}

<#
.SYNOPSIS
	Parses the .sln file and all referenced .vcxproj files to build a deterministic DAG.
.DESCRIPTION
	Extracts project GUIDs, file paths, solution-level ProjectDependencies, and .vcxproj
	<ProjectReference> edges (matching both <Project>{GUID}</Project> and expanded Include
	paths). Computes a deterministic build order via Kahn's topological sort in O(V + E)
	time while preserving .sln declaration order as a tie-breaker, and indexes ActiveCfg /
	Build.0 entries into $global:DisabledTargets.
#>
function Initialize-SlnRegistry([string]$SlnPath) {
	$slnDir = Split-Path $SlnPath -Parent
	$registry = @{
		Projects        = [ordered]@{}
		CanonicalNames  = [System.Collections.Generic.Dictionary[string, string]]::new([System.StringComparer]::OrdinalIgnoreCase)
		ProjectPaths    = @{}
		DeclarationList = @()
		ProjectOrder    = @()
		BuildMap        = @{}
		ActiveCfgMap    = @{}
		Dependencies    = @{}
	}

	$slnContent = Get-Content $SlnPath -Raw
	$pathToName = @{}
	$guidToName = @{}

	# 1. Extract project entries and solution-level ProjectSection(ProjectDependencies) blocks.
	$blockRegex = '(?ms)^\s*Project\("\{([^}]+)\}"\)\s*=\s*"([^"]+)",\s*"([^"]+)",\s*"\{([^}]+)\}"(.*?)^\s*EndProject\b'
	$blockMatches = [regex]::Matches($slnContent, $blockRegex)

	foreach ($match in $blockMatches) {
		$typeGuid = $match.Groups[1].Value
		# Skip Visual Studio Solution Folder virtual nodes.
		if ($typeGuid -eq "2150E333-8FDC-42A3-9474-1A3956D46DE8") { continue }

		$projName = $match.Groups[2].Value
		$projRelPath = $match.Groups[3].Value
		$projGuid = $match.Groups[4].Value.ToUpperInvariant()
		$innerBlock = $match.Groups[5].Value

		$fullProjPath = [System.IO.Path]::GetFullPath((Join-Path $slnDir $projRelPath))

		$registry.Projects[$projName] = $projGuid
		$registry.CanonicalNames[$projName] = $projName
		$registry.ProjectPaths[$projName] = $fullProjPath
		$registry.DeclarationList += $projName
		$registry.Dependencies[$projName] = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)

		$guidToName[$projGuid] = $projName
		$pathToName[$fullProjPath.ToLowerInvariant()] = $projName

		$depSectionRegex = '(?ms)ProjectSection\(ProjectDependencies\)\s*=\s*postProject(.*?)EndProjectSection'
		$depSectionMatch = [regex]::Match($innerBlock, $depSectionRegex)
		if ($depSectionMatch.Success) {
			$depGuidMatches = [regex]::Matches($depSectionMatch.Groups[1].Value, '\{([A-Fa-f0-9\-]+)\}\s*=')
			foreach ($depMatch in $depGuidMatches) {
				$depGuid = $depMatch.Groups[1].Value.ToUpperInvariant()
				$null = $registry.Dependencies[$projName].Add("GUID:$depGuid")
			}
		}
	}

	# 2. Resolve GUID edges and parse .vcxproj <ProjectReference> nodes (both <Project>{GUID}</Project> and Include path).
	foreach ($projName in $registry.DeclarationList) {
		$resolvedDeps = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
		foreach ($rawDep in $registry.Dependencies[$projName]) {
			if ($rawDep.StartsWith("GUID:", [System.StringComparison]::Ordinal)) {
				$depGuid = $rawDep.Substring(5)
				if ($guidToName.ContainsKey($depGuid)) {
					$null = $resolvedDeps.Add($guidToName[$depGuid])
				}
			}
		}

		$projFile = $registry.ProjectPaths[$projName]
		if (Test-Path $projFile) {
			$projDir = Split-Path $projFile -Parent
			$projXml = Get-Content $projFile -Raw

			$refBlockMatches = [regex]::Matches($projXml, '(?ms)<ProjectReference\b([^>]*)(?:>(.*?)</ProjectReference>|/>)')
			foreach ($refBlock in $refBlockMatches) {
				$attrs = $refBlock.Groups[1].Value
				$body = $refBlock.Groups[2].Value

				if (-not [string]::IsNullOrEmpty($body)) {
					$projGuidMatch = [regex]::Match($body, '<Project>\s*\{([A-Fa-f0-9\-]+)\}\s*</Project>')
					if ($projGuidMatch.Success) {
						$refGuid = $projGuidMatch.Groups[1].Value.ToUpperInvariant()
						if ($guidToName.ContainsKey($refGuid)) {
							$null = $resolvedDeps.Add($guidToName[$refGuid])
						}
					}
				}

				$incMatch = [regex]::Match($attrs, '\bInclude\s*=\s*"([^"]+)"')
				if ($incMatch.Success) {
					$resolvedPath = Resolve-MSBuildProjectPath -RawInclude $incMatch.Groups[1].Value -ProjectDir $projDir
					if ($null -ne $resolvedPath -and $pathToName.ContainsKey($resolvedPath)) {
						$null = $resolvedDeps.Add($pathToName[$resolvedPath])
					}
				}
			}
		}

		$registry.Dependencies[$projName] = $resolvedDeps
	}

	# 3. Kahn's topological sort preserving .sln declaration order for deterministic builds.
	$inDegree = @{}
	$dependents = @{}
	foreach ($projName in $registry.DeclarationList) {
		$inDegree[$projName] = 0
		$dependents[$projName] = [System.Collections.Generic.List[string]]::new()
	}
	foreach ($projName in $registry.DeclarationList) {
		foreach ($depName in $registry.Dependencies[$projName]) {
			if ($inDegree.ContainsKey($depName) -and $depName -ne $projName) {
				$inDegree[$projName] = $inDegree[$projName] + 1
				$dependents[$depName].Add($projName)
			}
		}
	}

	$ordered = [System.Collections.Generic.List[string]]::new()
	$visited = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)

	while ($ordered.Count -lt $registry.DeclarationList.Count) {
		$progressed = $false
		foreach ($projName in $registry.DeclarationList) {
			if (-not $visited.Contains($projName) -and $inDegree[$projName] -eq 0) {
				$null = $visited.Add($projName)
				$ordered.Add($projName)
				foreach ($child in $dependents[$projName]) {
					$inDegree[$child] = $inDegree[$child] - 1
				}
				$progressed = $true
				break
			}
		}
		if (-not $progressed) {
			foreach ($projName in $registry.DeclarationList) {
				if (-not $visited.Contains($projName)) {
					$null = $visited.Add($projName)
					$ordered.Add($projName)
				}
			}
		}
	}
	$registry.ProjectOrder = @($ordered)

	# 4. Parse SolutionConfigurationPlatforms ActiveCfg and Build.0 matrices.
	$activeCfgRegex = '\{([A-Fa-f0-9\-]+)\}\.([^|]+)\|([^.]+)\.ActiveCfg\s*=\s*([^|\r\n]+)\|([^\r\n]+)'
	$activeCfgMatches = [regex]::Matches($slnContent, $activeCfgRegex)
	foreach ($match in $activeCfgMatches) {
		$guid = $match.Groups[1].Value.ToUpperInvariant()
		$slnCfg = $match.Groups[2].Value.Trim()
		$slnPlat = $match.Groups[3].Value.Trim()
		$projCfg = $match.Groups[4].Value.Trim()
		$projPlat = $match.Groups[5].Value.Trim()
		$registry.ActiveCfgMap["$guid|$slnCfg|$slnPlat"] = @{
			Config   = $projCfg
			Platform = $projPlat
		}
	}

	$buildRegex = '\{([A-Fa-f0-9\-]+)\}\.([^|]+)\|([^.]+)\.Build\.0'
	$buildMatches = [regex]::Matches($slnContent, $buildRegex)
	foreach ($match in $buildMatches) {
		$guid = $match.Groups[1].Value.ToUpperInvariant()
		$key = "$guid|$($match.Groups[2].Value.Trim())|$($match.Groups[3].Value.Trim())"
		$registry.BuildMap[$key] = $true
	}

	$configsToIndex = @($Config, "Debug", "Release") | Select-Object -Unique
	foreach ($cfg in $configsToIndex) {
		foreach ($arch in $Platforms) {
			foreach ($projName in $registry.ProjectOrder) {
				$guid = $registry.Projects[$projName]
				$matrixKey = "$guid|$cfg|$arch"
				if (-not $registry.BuildMap.ContainsKey($matrixKey)) {
					$global:DisabledTargets["$cfg|$arch|$projName"] = $true
				}
			}
		}
	}

	return $registry
}

<#
.SYNOPSIS
	Computes the topologically ordered project subset to compile.
.DESCRIPTION
	Validates requested targets case-insensitively and computes the transitive closure of
	upstream dependencies in valid topological build order.
#>
function Resolve-TargetClosure([hashtable]$SlnRegistry, [string[]]$RequestedTargets, [bool]$IncludeUnitTestApps = $false) {
	if ($RequestedTargets.Count -eq 0) {
		if ($IncludeUnitTestApps) {
			return @($SlnRegistry.ProjectOrder)
		}
		return @($SlnRegistry.ProjectOrder | Where-Object { $_ -notmatch '\.UnitTests$' })
	}

	$needed = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
	$stack = [System.Collections.Generic.Stack[string]]::new()

	foreach ($t in $RequestedTargets) {
		if ([string]::IsNullOrWhiteSpace($t)) { continue }
		if (-not $SlnRegistry.CanonicalNames.ContainsKey($t)) {
			throw ($l.TargetNotFound -f $t, $SolutionFileName)
		}
		$canonical = $SlnRegistry.CanonicalNames[$t]
		if ($needed.Add($canonical)) {
			$stack.Push($canonical)
		}
	}

	while ($stack.Count -gt 0) {
		$curr = $stack.Pop()
		if ($SlnRegistry.Dependencies.ContainsKey($curr)) {
			foreach ($dep in $SlnRegistry.Dependencies[$curr]) {
				if ($needed.Add($dep)) {
					$stack.Push($dep)
				}
			}
		}
	}

	return @($SlnRegistry.ProjectOrder | Where-Object { $needed.Contains($_) })
}

<#
.SYNOPSIS
	Executes MSBuild in Project -> Architecture topological order.
.DESCRIPTION
	For each project in topological order, compiles all enabled target architectures before
	advancing to the next project. Uses per-architecture MSBuild.exe and PlatformToolset
	mappings (allowing ARM32 to downgrade cleanly to <= v143 when primary toolset is v145).
#>
function Invoke-MSBuildPass {
	param(
		[hashtable]$Toolchain,
		[hashtable]$SlnRegistry,
		[string]$TargetConfig,
		[string[]]$TargetProjects,
		[bool]$IsRebuild,
		[string]$MetricFormat,
		[ref]$CurrentWeightRef,
		[double]$PassWeight,
		[double]$TotalWeight
	)

	$orderedSubset = @(Resolve-TargetClosure -SlnRegistry $SlnRegistry -RequestedTargets $TargetProjects -IncludeUnitTestApps $IncludeTests.IsPresent)
	$archCount = $Platforms.Count

	$archTimers = @{}
	$archExecuted = @{}
	foreach ($arch in $Platforms) {
		$archTimers[$arch] = [System.Diagnostics.Stopwatch]::new()
		$archExecuted[$arch] = $false
	}

	# Build flat work queue ordered by: Project (topological) -> Architectures.
	$workItems = [System.Collections.Generic.List[hashtable]]::new()
	for ($pi = 0; $pi -lt $orderedSubset.Count; $pi++) {
		$projName = $orderedSubset[$pi]
		for ($ai = 0; $ai -lt $archCount; $ai++) {
			$arch = $Platforms[$ai]
			if ($global:DisabledTargets.ContainsKey("$TargetConfig|$arch|$projName")) {
				Write-Host ($l.BuildSkipSln -f $projName, $TargetConfig, $arch) -ForegroundColor DarkGray
				continue
			}
			$workItems.Add(@{
				ProjectName  = $projName
				ProjectIndex = $pi + 1
				ProjectTotal = $orderedSubset.Count
				Architecture = $arch
				ArchIndex    = $ai + 1
			})
		}
	}

	if ($workItems.Count -eq 0) {
		$CurrentWeightRef.Value += $PassWeight
		foreach ($arch in $Platforms) {
			$metrics[($MetricFormat -f $arch)] = @{ Elapsed = [timespan]::Zero; Status = "Success" }
		}
		return 0
	}

	$stepWeight = $PassWeight / $workItems.Count
	$buildTarget = if ($IsRebuild) { "Rebuild" } else { "Build" }

	foreach ($item in $workItems) {
		$projName     = $item.ProjectName
		$Architecture = $item.Architecture
		$archSpec     = $Toolchain.PerArch[$Architecture]
		$archToolset  = $archSpec.Toolset
		$archMsbuild  = $archSpec.MSBuildExe
		$script:buildSequence++

		$pctNow = [int][Math]::Floor([Math]::Min(100.0, ($CurrentWeightRef.Value / [Math]::Max(1.0, $TotalWeight)) * 100.0))
		Set-HudProgress `
			-Title ($l.TitleBuild -f $SolutionName, $pctNow, $projName, $item.ProjectIndex, $item.ProjectTotal, $TargetConfig, $Architecture, $item.ArchIndex, $archCount) `
			-CurrentWeight $CurrentWeightRef.Value `
			-TotalWeight $TotalWeight

		$startTime = Get-Date -Format "HH:mm:ss"
		$bannerTemplate = if ($IsRebuild) { $l.RebuildStart } else { $l.BuildStart }
		Write-Host ($bannerTemplate -f $script:buildSequence, $startTime, $SolutionName, $projName, $TargetConfig, $Architecture, $archToolset) -ForegroundColor Yellow

		$projGuid = $SlnRegistry.Projects[$projName]
		$projFilePath = $SlnRegistry.ProjectPaths[$projName]
		$activeKey = "$projGuid|$TargetConfig|$Architecture"

		$effectiveConfig = $TargetConfig
		$effectivePlatform = $Architecture
		if ($SlnRegistry.ActiveCfgMap.ContainsKey($activeKey)) {
			$mapped = $SlnRegistry.ActiveCfgMap[$activeKey]
			$effectiveConfig = $mapped.Config
			$effectivePlatform = $mapped.Platform
		}

		$buildArgs = @(
			$projFilePath,
			"/t:$buildTarget",
			"/p:BuildProjectReferences=false",
			"/p:Configuration=$effectiveConfig",
			"/p:Platform=$effectivePlatform",
			"/p:PlatformToolset=$archToolset",
			"/p:SolutionDir=$SolutionDirWithSlash",
			"/p:SolutionName=$SolutionName",
			"/p:SolutionPath=$SolutionPath",
			"/p:SolutionFileName=$SolutionFileName",
			"/p:SolutionExt=.sln"
		)

		if (-not [string]::IsNullOrWhiteSpace($Verbosity)) { $buildArgs += "/v:$Verbosity" }
		if ($NoLogo) { $buildArgs += "/nologo" }

		if (-not $EnableSigning) {
			$buildArgs += "/p:AppxPackageSigningEnabled=false"
			$buildArgs += "/p:SignManifests=false"
		}
		if (-not $BuildAppxBundle) {
			$buildArgs += "/p:AppxBundle=Never"
		}

		$archExecuted[$Architecture] = $true
		$archTimers[$Architecture].Start()
		& $archMsbuild @buildArgs | Out-Host
		$exitCode = $LASTEXITCODE
		$archTimers[$Architecture].Stop()

		if ($exitCode -ne 0) {
			foreach ($arch in $Platforms) {
				if ($archExecuted[$arch]) {
					$status = if ($arch -eq $Architecture) { "Failed" } else { "Success" }
					$metrics[($MetricFormat -f $arch)] = @{ Elapsed = $archTimers[$arch].Elapsed; Status = $status }
				}
			}
			Set-HudProgress `
				-Title ($l.TitleBuild -f $SolutionName, $pctNow, $projName, $item.ProjectIndex, $item.ProjectTotal, $TargetConfig, $Architecture, $item.ArchIndex, $archCount) `
				-CurrentWeight $CurrentWeightRef.Value `
				-TotalWeight $TotalWeight `
				-IsError $true
			Write-Host ($l.BuildFail -f "$projName ($TargetConfig|$Architecture)", $exitCode) -ForegroundColor Red
			Write-Host $l.AbortPipeline -ForegroundColor Red
			return $exitCode
		}

		$CurrentWeightRef.Value += $stepWeight
		$pctDone = [int][Math]::Floor([Math]::Min(100.0, ($CurrentWeightRef.Value / [Math]::Max(1.0, $TotalWeight)) * 100.0))
		Set-HudProgress `
			-Title ($l.TitleBuild -f $SolutionName, $pctDone, $projName, $item.ProjectIndex, $item.ProjectTotal, $TargetConfig, $Architecture, $item.ArchIndex, $archCount) `
			-CurrentWeight $CurrentWeightRef.Value `
			-TotalWeight $TotalWeight
	}

	foreach ($arch in $Platforms) {
		$metrics[($MetricFormat -f $arch)] = @{ Elapsed = $archTimers[$arch].Elapsed; Status = "Success" }
	}

	return 0
}

# ============================================================================
# 4. ARTIFACT STAGING & NUGET PACKAGING HELPERS
# ============================================================================

<#
.SYNOPSIS
	Maps a solution platform name to its lowercase architecture, NuGet RID, and binary output folder.
#>
function Get-PlatformMappings([string]$Platform) {
	$arch = $Platform.ToLowerInvariant()
	$outDirectoryName = if ($arch -eq "x86") { "x86" } else { $Platform }
	return @{ Arch = $arch; Rid = "win-$arch"; OutDirName = $outDirectoryName }
}

<#
.SYNOPSIS
	Copies public C++ header files (.h) from a project directory into the NuGet include/ tree.
#>
function Copy-ProjectHeaders([string]$SourceDirectory, [string]$DestinationDirectory) {
	if (-not (Test-Path $SourceDirectory)) { return }
	Get-ChildItem -Path $SourceDirectory -Filter *.h -File -Recurse |
		Where-Object {
			$_.FullName -notmatch '\\(\.vs|x64|x86|ARM|ARM64|Generated Files|bin|obj|Testing|internal)\\' -and
			$_.Name -notin @('pch.h', 'targetver.h')
		} |
		ForEach-Object {
			$relativeHeaderPath = $_.FullName.Substring($SourceDirectory.Length).TrimStart('\')
			$targetPath = Join-Path $DestinationDirectory $relativeHeaderPath
			$null = New-Item -ItemType Directory -Path (Split-Path $targetPath) -Force
			Copy-Item $_.FullName $targetPath -Force
		}
}

<#
.SYNOPSIS
	Copies localized XML IntelliSense documentation files from Docs/ into the staged package.
#>
function Copy-ProjectDocumentation([string]$ProjectDirectory, [string]$DestinationDirectory) {
	$docsPath = Join-Path $ProjectDirectory "Docs"
	if (-not (Test-Path $docsPath)) { return }

	Get-ChildItem -Path $docsPath -Filter "*.xml" -Recurse -File | ForEach-Object {
		$relativeXmlPath = $_.FullName.Substring($docsPath.Length).TrimStart('\')
		$targetXmlPath = Join-Path $DestinationDirectory $relativeXmlPath
		$null = New-Item -ItemType Directory -Path (Split-Path $targetXmlPath) -Force
		Copy-Item $_.FullName $targetXmlPath -Force
	}
}

<#
.SYNOPSIS
	Creates the directory skeleton inside $TmpStage for either a WinRT or pure Native package.
#>
function Initialize-StageDirs([string]$ProjectId, [switch]$WinRT) {
	$destinationRoot = Join-Path $TmpStage $ProjectId
	if ($WinRT) {
		return @{
			Root             = $destinationRoot
			BuildNative      = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "build\native") -Force
			BuildTransNative = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "buildTransitive\native") -Force
			LibUap           = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "lib\uap10.0") -Force
		}
	}

	return @{
		Root             = $destinationRoot
		Include          = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "include") -Force
		BuildNative      = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "build\native") -Force
		BuildUap         = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "build\uap10.0") -Force
		BuildTransNative = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "buildTransitive\native") -Force
		BuildTransUap    = New-Item -ItemType Directory -Path (Join-Path $destinationRoot "buildTransitive\uap10.0") -Force
	}
}

<#
.SYNOPSIS
	Emits MSBuild platform normalization and validation rules for consumer NuGet .props/.targets.
#>
function Get-MSBuildPlatformRouting {
	return @"
  <PropertyGroup>
	<AlStackPlatform Condition="'`$(Platform)' == 'Win32' Or '`$(Platform)' == 'x86'">x86</AlStackPlatform>
	<AlStackPlatform Condition="'`$(Platform)' == 'x64'">x64</AlStackPlatform>
	<AlStackPlatform Condition="'`$(Platform)' == 'ARM'">arm</AlStackPlatform>
	<AlStackPlatform Condition="'`$(Platform)' == 'ARM64'">arm64</AlStackPlatform>
  </PropertyGroup>
  <Target Name="_ValidateAlStackPlatform" BeforeTargets="PrepareForBuild">
	<Error Condition="'`$(AlStackPlatform)' == ''"
	       Text="AlStack contains native binaries and does not support Platform='`$(Platform)' (e.g. AnyCPU). Select an explicit target architecture: x86, x64, ARM, or ARM64." />
  </Target>
"@
}

<#
.SYNOPSIS
	Writes UTF-8 with BOM XML content deterministically to disk.
#>
function Write-XmlFile([string]$FilePath, [string]$Content) {
	$utf8WithBom = [System.Text.UTF8Encoding]::new($true)
	[System.IO.File]::WriteAllText($FilePath, $Content, $utf8WithBom)
}

<#
.SYNOPSIS
	Stages a C++/CX Windows Runtime component package (.winmd, .dll, .pri, Docs, .props, .targets).
#>
function Stage-WinRTPackage([string]$ProjectId, [string]$WinRtProjectName, [string]$FilePrefix = "") {
	$stagingDirectories = Initialize-StageDirs -ProjectId $ProjectId -WinRT
	if (-not $FilePrefix) { $FilePrefix = "$WinRtProjectName." }

	Copy-ProjectDocumentation -ProjectDirectory (Join-Path $AlStackRoot "src\$WinRtProjectName") -DestinationDirectory $stagingDirectories.LibUap.FullName

	$newestWinmdTimestamp = [datetime]::MinValue
	$winmdStaged = $false

	foreach ($Architecture in $Platforms) {
		if ($global:DisabledTargets.ContainsKey("$Config|$Architecture|$WinRtProjectName")) { continue }

		$platformMapping = Get-PlatformMappings $Architecture
		$sourceWinRT = Join-Path $ArtifactsRoot "bin\$Config\$($platformMapping.OutDirName)\$WinRtProjectName"

		if (-not (Test-Path $sourceWinRT)) {
			throw ($l.ErrStaging -f $Architecture, $sourceWinRT)
		}

		$nativeBinariesDirectory = New-Item -ItemType Directory -Path (Join-Path $stagingDirectories.Root "runtimes\$($platformMapping.Rid)\native") -Force

		Get-ChildItem $sourceWinRT -File |
			Where-Object { $_.Name.StartsWith($FilePrefix, [System.StringComparison]::OrdinalIgnoreCase) -and $_.Extension -match '^\.(dll|pri)$' } |
			Copy-Item -Destination $nativeBinariesDirectory.FullName -Force

		$metadataFiles = @(Get-ChildItem $sourceWinRT -File |
			Where-Object { $_.Name.StartsWith($FilePrefix, [System.StringComparison]::OrdinalIgnoreCase) -and $_.Extension -match '^\.(winmd|xml)$' })
		$winmdCandidate = $metadataFiles | Where-Object { $_.Extension -eq '.winmd' } | Select-Object -First 1

		if ($null -ne $winmdCandidate -and $winmdCandidate.LastWriteTimeUtc -gt $newestWinmdTimestamp) {
			$metadataFiles | Copy-Item -Destination $stagingDirectories.LibUap.FullName -Force
			$newestWinmdTimestamp = $winmdCandidate.LastWriteTimeUtc
			$winmdStaged = $true
		}
	}

	if (-not $winmdStaged) {
		Write-Warning ($l.WarnNoWinmd -f $WinRtProjectName)
	}

	$msbuildRouting = Get-MSBuildPlatformRouting
	$propsContent = @"
<?xml version="1.0" encoding="utf-8"?>
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
$msbuildRouting
  <ItemDefinitionGroup>
	<Link>
	  <AdditionalLibraryDirectories>`$(MSBuildThisFileDirectory)..\..\runtimes\win-`$(AlStackPlatform)\native;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
	</Link>
  </ItemDefinitionGroup>
</Project>
"@

	$targetsContent = @"
<?xml version="1.0" encoding="utf-8"?>
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup>
	<Reference Include="`$(MSBuildThisFileDirectory)..\..\lib\uap10.0\$WinRtProjectName.winmd">
	  <IsWinMDFile>true</IsWinMDFile>
	  <IsWinRTReference>true</IsWinRTReference>
	  <Private>true</Private>
	  <Implementation>$WinRtProjectName.dll</Implementation>
	</Reference>
	<ReferenceCopyLocalPaths Include="`$(MSBuildThisFileDirectory)..\..\runtimes\win-`$(AlStackPlatform)\native\$WinRtProjectName.dll" />
	<ReferenceCopyLocalPaths Include="`$(MSBuildThisFileDirectory)..\..\runtimes\win-`$(AlStackPlatform)\native\$WinRtProjectName.pri" />
  </ItemGroup>
</Project>
"@

	Write-XmlFile (Join-Path $stagingDirectories.BuildNative.FullName "$ProjectId.props") $propsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildNative.FullName "$ProjectId.targets") $targetsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransNative.FullName "$ProjectId.props") $propsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransNative.FullName "$ProjectId.targets") $targetsContent
}

<#
.SYNOPSIS
	Stages a pure ISO C++17 static library package (.h headers, .lib binaries, Docs, .props).
#>
function Stage-NativePackage([string]$ProjectId, [string]$NativeProjectName, [string]$SourceRoot = "src") {
	$projectDir = Join-Path $AlStackRoot "$SourceRoot\$NativeProjectName"
	$stagingDirectories = Initialize-StageDirs -ProjectId $ProjectId
	Copy-ProjectHeaders -SourceDirectory $projectDir -DestinationDirectory $stagingDirectories.Include.FullName
	Copy-ProjectDocumentation -ProjectDirectory $projectDir -DestinationDirectory $stagingDirectories.Include.FullName

	foreach ($Architecture in $Platforms) {
		if ($global:DisabledTargets.ContainsKey("$Config|$Architecture|$NativeProjectName")) { continue }

		$platformMapping = Get-PlatformMappings $Architecture
		$nativeLibraryPath = Join-Path $ArtifactsRoot "bin\$Config\$($platformMapping.OutDirName)\$NativeProjectName\$NativeProjectName.lib"

		if (Test-Path $nativeLibraryPath) {
			$nativeBinariesDirectory = New-Item -ItemType Directory -Path (Join-Path $stagingDirectories.Root "runtimes\$($platformMapping.Rid)\native") -Force
			Copy-Item $nativeLibraryPath $nativeBinariesDirectory.FullName -Force
		} else {
			throw ($l.ErrStaging -f $Architecture, $nativeLibraryPath)
		}
	}

	$msbuildRouting = Get-MSBuildPlatformRouting
	$nativePropsContent = @"
<?xml version="1.0" encoding="utf-8"?>
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
$msbuildRouting
  <ItemDefinitionGroup>
	<ClCompile>
	  <AdditionalIncludeDirectories>`$(MSBuildThisFileDirectory)..\..\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
	</ClCompile>
	<Link>
	  <AdditionalDependencies>`$(MSBuildThisFileDirectory)..\..\runtimes\win-`$(AlStackPlatform)\native\$NativeProjectName.lib;%(AdditionalDependencies)</AdditionalDependencies>
	</Link>
  </ItemDefinitionGroup>
</Project>
"@

	Write-XmlFile (Join-Path $stagingDirectories.BuildNative.FullName "$ProjectId.props") $nativePropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildUap.FullName "$ProjectId.props") $nativePropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransNative.FullName "$ProjectId.props") $nativePropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransUap.FullName "$ProjectId.props") $nativePropsContent
}

<#
.SYNOPSIS
	Stages the dual-configuration (Debug + Release) unit test utilities static library package.
#>
function Stage-TestLibraryPackage([string]$ProjectId, [string]$NativeProjectName, [string]$SourceRoot = "Tests") {
	$projectDir = Join-Path $AlStackRoot "$SourceRoot\$NativeProjectName"
	$stagingDirectories = Initialize-StageDirs -ProjectId $ProjectId
	Copy-ProjectHeaders -SourceDirectory $projectDir -DestinationDirectory $stagingDirectories.Include.FullName
	Copy-ProjectDocumentation -ProjectDirectory $projectDir -DestinationDirectory $stagingDirectories.Include.FullName

	$configVariants = @("Debug", "Release")
	foreach ($variant in $configVariants) {
		foreach ($Architecture in $Platforms) {
			if ($global:DisabledTargets.ContainsKey("$variant|$Architecture|$NativeProjectName")) { continue }

			$platformMapping = Get-PlatformMappings $Architecture
			$nativeLibraryPath = Join-Path $ArtifactsRoot "bin\$variant\$($platformMapping.OutDirName)\$NativeProjectName\$NativeProjectName.lib"

			if (Test-Path $nativeLibraryPath) {
				$ridSuffix = if ($variant -eq "Debug") { "-debug" } else { "" }
				$nativeBinariesDirectory = New-Item -ItemType Directory -Path (Join-Path $stagingDirectories.Root "runtimes\$($platformMapping.Rid)$ridSuffix\native") -Force
				Copy-Item $nativeLibraryPath $nativeBinariesDirectory.FullName -Force
			} else {
				throw ($l.ErrStaging -f "$variant|$Architecture", $nativeLibraryPath)
			}
		}
	}

	$msbuildRouting = Get-MSBuildPlatformRouting
	$testLibPropsContent = @"
<?xml version="1.0" encoding="utf-8"?>
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
$msbuildRouting
  <PropertyGroup>
	<AlStackTestConfig Condition="'`$(Configuration)' == 'Debug' Or '`$(Configuration)' == 'UnitTestDebug'">-debug</AlStackTestConfig>
	<AlStackTestConfig Condition="'`$(AlStackTestConfig)' == ''"></AlStackTestConfig>
  </PropertyGroup>
  <ItemDefinitionGroup>
	<ClCompile>
	  <AdditionalIncludeDirectories>`$(MSBuildThisFileDirectory)..\..\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
	</ClCompile>
	<Link>
	  <AdditionalDependencies>`$(MSBuildThisFileDirectory)..\..\runtimes\win-`$(AlStackPlatform)`$(AlStackTestConfig)\native\$NativeProjectName.lib;%(AdditionalDependencies)</AdditionalDependencies>
	</Link>
  </ItemDefinitionGroup>
</Project>
"@

	Write-XmlFile (Join-Path $stagingDirectories.BuildNative.FullName "$ProjectId.props") $testLibPropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildUap.FullName "$ProjectId.props") $testLibPropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransNative.FullName "$ProjectId.props") $testLibPropsContent
	Write-XmlFile (Join-Path $stagingDirectories.BuildTransUap.FullName "$ProjectId.props") $testLibPropsContent
}

# ============================================================================
# 5. MAIN PIPELINE EXECUTION
# ============================================================================
function Write-ConsoleTable([object[]]$Rows, [int]$IndentWidth = 2, [int]$TabWidth = 8) {
	if ($Rows.Count -eq 0) { return }
	if ($IndentWidth -lt 0) { throw 'IndentWidth must be zero or greater.' }
	if ($TabWidth -lt 1) { throw 'TabWidth must be greater than zero.' }

	$longestLabelLength = ($Rows | ForEach-Object { $_.Label.Length } | Measure-Object -Maximum).Maximum
	$separatorTabStop = [int][Math]::Floor(($IndentWidth + $longestLabelLength) / $TabWidth) + 1

	foreach ($row in $Rows) {
		$currentLabelColumn = $IndentWidth + $row.Label.Length
		$currentTabStop = [int][Math]::Floor($currentLabelColumn / $TabWidth)
		$tabCount = [Math]::Max(1, $separatorTabStop - $currentTabStop)
		Write-Host ((' ' * $IndentWidth) + $row.Label) -NoNewline -ForegroundColor DarkGray
		Write-Host (("`t" * $tabCount) + '| ') -NoNewline -ForegroundColor DarkGray
		Write-Host $row.Value -ForegroundColor $row.Color
	}
}
try {
	[Console]::OutputEncoding = $utf8ConsoleEncoding
	$OutputEncoding = $utf8ConsoleEncoding
	$Pack = $Pack -or ($Action -eq "pack")

	$shouldBuild = $Action -in @("build", "rebuild")
	$toolchain = if ($shouldBuild) { Resolve-Toolchain -RequestedToolset $Toolset -TargetPlatforms $Platforms } else { $null }
	$primaryMsbuildExe = if ($null -ne $toolchain) { $toolchain.PrimaryMSBuild } else { "" }
	$effectiveToolsetDisplay = if ($null -ne $toolchain) {
		if ($toolchain.ArmDowngraded) {
			"$($toolchain.PrimaryToolset) (ARM -> $($toolchain.ArmToolset))"
		} else {
			$toolchain.PrimaryToolset
		}
	} else {
		if ([string]::IsNullOrWhiteSpace($Toolset)) { "N/A (pack)" } else { $Toolset }
	}

	Write-Host "`n  [$($l.InitOps)]" -ForegroundColor Cyan
	Write-Host "  ------------------------------------------------------------" -ForegroundColor DarkGray
	$actionDescription = switch ($Action) {
		"build"   { $l.ActionBuild }
		"rebuild" { $l.ActionRebuild }
		"pack"    { $l.ActionPack }
	}
	$summaryRows = @(
		[pscustomobject]@{ Label = $l.OpMode; Value = $actionDescription; Color = 'Magenta' }
		[pscustomobject]@{ Label = $l.RootPath; Value = $AlStackRoot; Color = 'White' }
		[pscustomobject]@{ Label = $l.Targets; Value = ($Platforms -join ', '); Color = 'Green' }
		[pscustomobject]@{ Label = $l.Configuration; Value = "$Config (Toolset: $effectiveToolsetDisplay)"; Color = 'Yellow' }
		[pscustomobject]@{ Label = $l.Verbosity; Value = $displayVerbosity; Color = 'Magenta' }
		[pscustomobject]@{ Label = $l.OutputHub; Value = $NuGetOut; Color = 'White' }
	)
	Write-ConsoleTable -Rows $summaryRows
	Write-Host "  ------------------------------------------------------------`n" -ForegroundColor DarkGray

	if ($null -ne $toolchain -and $toolchain.ArmDowngraded) {
		Write-Host ("  " + ($l.ArmDowngrade -f $toolchain.PrimaryToolset, $toolchain.ArmToolset, $toolchain.ArmVsLabel, $toolchain.ArmArchitecture) + "`n") -ForegroundColor Yellow
	}

	Initialize-TaskbarHelper -MSBuildExe $primaryMsbuildExe
	Set-HudProgress -Title ($l.TitleInit -f $SolutionName) -CurrentWeight 1.5 -TotalWeight 100.0

	$slnRegistry = Initialize-SlnRegistry -SlnPath $SolutionPath
	$effectiveClosure = @(Resolve-TargetClosure -SlnRegistry $slnRegistry -RequestedTargets $BuildTargets -IncludeUnitTestApps $IncludeTests.IsPresent)

	# AlStack.UnitTests.Utilities ships both Release and Debug binaries inside a single .nupkg.
	$testLibProject = "AlStack.UnitTests.Utilities"
	$complementaryConfig = if ($Config -eq "Release") { "Debug" } else { "Release" }
	$shouldCompBuild = $shouldBuild -and ($testLibProject -in $effectiveClosure)

	# Normalized progress weights across pipeline stages.
	$buildWeight = if ($shouldBuild) { 80.0 } else { 0.0 }
	$compWeight  = if ($shouldCompBuild) { 10.0 } else { 0.0 }
	$stageWeight = 5.0
	$packWeight  = if ($Pack) { 5.0 } else { 0.0 }
	$totalWeight = [Math]::Max(1.0, $buildWeight + $compWeight + $stageWeight + $packWeight)
	$currentWeight = 0.0

	# Phase 1: Primary & complementary MSBuild compilation passes (Project -> Architecture).
	if ($shouldBuild) {
		$buildExit = Invoke-MSBuildPass `
			-Toolchain $toolchain `
			-SlnRegistry $slnRegistry `
			-TargetConfig $Config `
			-TargetProjects $BuildTargets `
			-IsRebuild ($Action -eq "rebuild") `
			-MetricFormat ($l.MetricBuild -f $Config, "{0}") `
			-CurrentWeightRef ([ref]$currentWeight) `
			-PassWeight $buildWeight `
			-TotalWeight $totalWeight

		if ($buildExit -ne 0) {
			$pipelineExitCode = $buildExit
			return
		}

		if ($shouldCompBuild) {
			Write-Host ("`n  -> " + ($l.CompBuildNotice -f $testLibProject, $complementaryConfig)) -ForegroundColor Cyan

			$compExit = Invoke-MSBuildPass `
				-Toolchain $toolchain `
				-SlnRegistry $slnRegistry `
				-TargetConfig $complementaryConfig `
				-TargetProjects @($testLibProject) `
				-IsRebuild ($Action -eq "rebuild") `
				-MetricFormat ($l.MetricComp -f $testLibProject, $complementaryConfig, "{0}") `
				-CurrentWeightRef ([ref]$currentWeight) `
				-PassWeight $compWeight `
				-TotalWeight $totalWeight

			if ($compExit -ne 0) {
				$pipelineExitCode = $compExit
				return
			}
		}
	} else {
		Write-Host $l.PackSkip -ForegroundColor DarkGray
	}

	# Phase 2: Atomic NuGet layout staging inside $TmpStage followed by directory swap into $StageRoot.
	$stagingTimer = [System.Diagnostics.Stopwatch]::StartNew()
	$null = New-Item -ItemType Directory -Path $TmpStage -Force

	$allStageManifest = @(
		@{ Id = "AlStack.Text";                 Fn = { Stage-WinRTPackage  "AlStack.Text" "AlStack.Text" } },
		@{ Id = "AlStack.Data.Encoding";        Fn = { Stage-WinRTPackage  "AlStack.Data.Encoding" "AlStack.Data.Encoding" } },
		@{ Id = "AlStack.System";               Fn = { Stage-WinRTPackage  "AlStack.System" "AlStack.System" } },
		@{ Id = "AlStack.UI.Xaml.Controls";     Fn = { Stage-WinRTPackage  "AlStack.UI.Xaml.Controls" "AlStack.UI.Xaml.Controls" -FilePrefix "AlStack.UI.Xaml.Controls." } },
		@{ Id = "AlStack.Text.Native";          Fn = { Stage-NativePackage "AlStack.Text.Native" "AlStack.Text.Native" } },
		@{ Id = "AlStack.Data.Encoding.Native"; Fn = { Stage-NativePackage "AlStack.Data.Encoding.Native" "AlStack.Data.Encoding.Native" } },
		@{ Id = "AlStack.System.Native";        Fn = { Stage-NativePackage "AlStack.System.Native" "AlStack.System.Native" } },
		@{ Id = "AlStack.UnitTests.Utilities";  Fn = { Stage-TestLibraryPackage "AlStack.UnitTests.Utilities" "AlStack.UnitTests.Utilities" } }
	)

	$stageManifest = if ($BuildTargets.Count -gt 0) {
		@($allStageManifest | Where-Object { $_.Id -in $effectiveClosure })
	} else {
		$allStageManifest
	}

	if ($stageManifest.Count -gt 0) {
		$stageStepWeight = $stageWeight / $stageManifest.Count
		for ($si = 0; $si -lt $stageManifest.Count; $si++) {
			$stageEntry = $stageManifest[$si]
			$pctStage = [int][Math]::Floor([Math]::Min(100.0, ($currentWeight / $totalWeight) * 100.0))
			Write-Host ("  -> " + ($l.PackageStageStart -f $stageEntry.Id, ($si + 1), $stageManifest.Count)) -ForegroundColor DarkCyan
			Set-HudProgress `
				-Title ($l.TitleStaging -f $SolutionName, $pctStage, $stageEntry.Id, ($si + 1), $stageManifest.Count) `
				-CurrentWeight $currentWeight `
				-TotalWeight $totalWeight
			& $stageEntry.Fn
			$currentWeight += $stageStepWeight
		}
	} else {
		$currentWeight += $stageWeight
	}

	if (Test-Path $StageRoot) { Remove-Item $StageRoot -Recurse -Force }
	Move-Item $TmpStage $StageRoot -Force
	$stagingTimer.Stop()
	$metrics[$l.MetricStaging] = @{ Elapsed = $stagingTimer.Elapsed; Status = "Success" }
	Write-Host ($l.StagingSucc -f $StageRoot) -ForegroundColor Green

	# Phase 3: NuGet .nupkg archive generation.
	if ($Pack) {
		$packagingTimer = [System.Diagnostics.Stopwatch]::StartNew()
		$nugetExecutable = Resolve-NuGet
		if (-not (Test-Path $NuGetOut)) { $null = New-Item -ItemType Directory -Path $NuGetOut -Force }

		$nuspecManifests = @(
			"AlStack.Text.nuspec", "AlStack.Data.Encoding.nuspec", "AlStack.System.nuspec",
			"AlStack.Text.Native.nuspec", "AlStack.Data.Encoding.Native.nuspec", "AlStack.System.Native.nuspec",
			"AlStack.UI.Xaml.Controls.nuspec", "AlStack.UnitTests.Utilities.nuspec"
		)
		if ($Packages.Count -gt 0) {
			$requestedPackageIds = @($Packages | ForEach-Object { $_.Split(',') } | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne "" })
			$knownPackageIds = @($nuspecManifests | ForEach-Object { [System.IO.Path]::GetFileNameWithoutExtension($_) })
			$unknownPackageIds = @($requestedPackageIds | Where-Object { $_ -notin $knownPackageIds })
			if ($unknownPackageIds.Count -gt 0) {
				$pipelineExitCode = 1
				throw ($l.UnknownPackages -f ($unknownPackageIds -join ", "))
			}
			$wanted = @($requestedPackageIds | ForEach-Object { "$_.nuspec" })
			$nuspecManifests = @($nuspecManifests | Where-Object { $_ -in $wanted })
		} elseif ($BuildTargets.Count -gt 0) {
			$stagedManifestFiles = @($stageManifest | ForEach-Object { "$($_.Id).nuspec" })
			$nuspecManifests = @($nuspecManifests | Where-Object { $_ -in $stagedManifestFiles })
		}
		if ($nuspecManifests.Count -eq 0) {
			$pipelineExitCode = 1
			throw $l.ErrNoPackages
		}

		$packToolsetProp = if ($null -ne $toolchain) { $toolchain.PrimaryToolset } elseif (-not [string]::IsNullOrWhiteSpace($Toolset)) { $Toolset } else { "v143" }
		$packagesEmitted = 0
		$packTotal = $nuspecManifests.Count
		$packStepWeight = $packWeight / [Math]::Max(1, $packTotal)

		for ($pi = 0; $pi -lt $packTotal; $pi++) {
			$nuspecFile = $nuspecManifests[$pi]
			$packageId = [System.IO.Path]::GetFileNameWithoutExtension($nuspecFile)
			$pctPack = [int][Math]::Floor([Math]::Min(100.0, ($currentWeight / $totalWeight) * 100.0))
			Write-Host ("  -> " + ($l.PackageCreationStart -f $packageId, ($pi + 1), $packTotal)) -ForegroundColor DarkCyan
			Set-HudProgress `
				-Title ($l.TitlePacking -f $SolutionName, $pctPack, $nuspecFile, ($pi + 1), $packTotal) `
				-CurrentWeight $currentWeight `
				-TotalWeight $totalWeight

			$nuspecPath = Join-Path $scriptDir $nuspecFile
			if (-not (Test-Path $nuspecPath)) {
				$pipelineExitCode = 1
				throw ($l.WarnNoNuspec -f $nuspecPath)
			}

			$packagingArguments = @(
				"pack", $nuspecPath,
				"-BasePath", $StageRoot,
				"-OutputDirectory", $NuGetOut,
				"-Properties", "Configuration=$Config;Toolset=$packToolsetProp",
				"-NoPackageAnalysis",
				"-Verbosity", "quiet"
			)

			& $nugetExecutable $packagingArguments | Out-Host
			$exitCode = $LASTEXITCODE
			if ($exitCode -ne 0) {
				$packagingTimer.Stop()
				$metrics[$l.MetricPacking] = @{ Elapsed = $packagingTimer.Elapsed; Status = "Failed" }
				Set-HudProgress `
					-Title ($l.TitlePacking -f $SolutionName, $pctPack, $nuspecFile, ($pi + 1), $packTotal) `
					-CurrentWeight $currentWeight `
					-TotalWeight $totalWeight `
					-IsError $true
				Write-Host ($l.PackCLIError -f $exitCode, $nuspecFile) -ForegroundColor Red
				$pipelineExitCode = $exitCode
				return
			}
			$packagesEmitted++
			$currentWeight += $packStepWeight
		}

		if ($packagesEmitted -eq 0) {
			$pipelineExitCode = 1
			throw $l.ErrNoPackages
		}

		$packagingTimer.Stop()
		$metrics[$l.MetricPacking] = @{ Elapsed = $packagingTimer.Elapsed; Status = "Success" }
	}

	Set-HudProgress -Title "${SolutionName}: 100%" -CurrentWeight $totalWeight -TotalWeight $totalWeight
}
finally {
	Reset-HudProgress

	if (Test-Path $TmpStage) {
		Remove-Item $TmpStage -Recurse -Force -ErrorAction SilentlyContinue
	}

	$globalTimer.Stop()

	$allLabels = @($metrics.Keys) + @($l.TotalTime)
	$labelWidth = [Math]::Max(24, (($allLabels | ForEach-Object { $_.Length } | Measure-Object -Maximum).Maximum + 1))

	Write-Host "`n============================================================" -ForegroundColor DarkGray
	Write-Host ("  {0} ({1})" -f $l.ReportTitle, $l.TimeFormatHint) -ForegroundColor White
	Write-Host "============================================================" -ForegroundColor DarkGray

	foreach ($metricKey in $metrics.Keys) {
		$metricData = $metrics[$metricKey]
		$timestamp = $metricData.Elapsed
		$formattedDuration = "{0:00}:{1:00}.{2:000}" -f $timestamp.Minutes, $timestamp.Seconds, $timestamp.Milliseconds

		if ($metricData.Status -eq "Success") {
			Write-Host ("  [{0}] {1,-$labelWidth} : {2}" -f $l.StatusSuccess, $metricKey, $formattedDuration) -ForegroundColor Green
		} else {
			Write-Host ("  [{0}] {1,-$labelWidth} : {2}" -f $l.StatusFailure, $metricKey, $formattedDuration) -ForegroundColor Red
		}
	}

	$totalTimestamp = $globalTimer.Elapsed
	$formattedTotalDuration = "{0:00}:{1:00}.{2:000}" -f $totalTimestamp.Minutes, $totalTimestamp.Seconds, $totalTimestamp.Milliseconds
	Write-Host "  ----------------------------------------------------------" -ForegroundColor DarkGray
	Write-Host ("       {0,-$labelWidth} : {1}" -f $l.TotalTime, $formattedTotalDuration) -ForegroundColor White
	Write-Host "============================================================`n" -ForegroundColor DarkGray

	try {
		[Console]::OutputEncoding = $script:OriginalConsoleOutputEncoding
		$OutputEncoding = $script:OriginalPowerShellOutputEncoding
	} catch {}

	if ($pipelineExitCode -ne 0) {
		exit $pipelineExitCode
	}
}