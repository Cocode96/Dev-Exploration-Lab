param([Parameter(Mandatory)][string]$Workspace, [ValidateRange(0,2)][int]$Room)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
try {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (!(Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio C++ desktop tools are required for code exercises.' }
    $msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
    if (!$msbuild) { throw 'MSBuild was not found.' }
    $projectText = @'
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
 <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
 <PropertyGroup Label="Globals"><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion></PropertyGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
 <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset></PropertyGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />
 <PropertyGroup><OutDir>$(ProjectDir)bin\</OutDir><IntDir>$(ProjectDir)obj\</IntDir><TargetName>exercise</TargetName></PropertyGroup>
 <ItemDefinitionGroup><ClCompile><LanguageStandard>stdcpp20</LanguageStandard><RuntimeLibrary>MultiThreaded</RuntimeLibrary><AdditionalOptions>/utf-8 /we4715 %(AdditionalOptions)</AdditionalOptions><PreprocessorDefinitions>LESSON=ROOM_INDEX;%(PreprocessorDefinitions)</PreprocessorDefinitions></ClCompile><Link><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
 <ItemGroup><ClCompile Include="Harness.cpp" /></ItemGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
'@
    $projectPath = Join-Path $Workspace 'Exercise.vcxproj'
    [IO.File]::WriteAllText($projectPath,$projectText.Replace('ROOM_INDEX',[string]$Room),[Text.UTF8Encoding]::new($false))
    & $msbuild $projectPath /m /nologo /verbosity:minimal /p:Configuration=Release /p:Platform=x64
    if ($LASTEXITCODE -ne 0) { exit 1 }
    $process = Start-Process -FilePath (Join-Path $Workspace 'bin/exercise.exe') -WorkingDirectory $Workspace -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $Workspace 'run.log') -RedirectStandardError (Join-Path $Workspace 'run.err')
    # Keep a process handle before waiting; Windows PowerShell otherwise may lose ExitCode.
    $exerciseHandle = $process.Handle
    if (!$process.WaitForExit(5000)) {
        $process.Kill()
        $process.WaitForExit()
        Write-Output 'ERROR: runtime exceeded 5 seconds; code was preserved.'
        exit 4
    }
    $process.WaitForExit()
    Get-Content -LiteralPath (Join-Path $Workspace 'run.log') -Encoding UTF8
    Get-Content -LiteralPath (Join-Path $Workspace 'run.err') -Encoding UTF8
    $exerciseExitCode = $process.ExitCode
    if ($null -eq $exerciseExitCode) { throw 'Exercise exit code is unavailable.' }
    exit $exerciseExitCode
} catch { Write-Output $_.Exception.Message; exit 1 }
