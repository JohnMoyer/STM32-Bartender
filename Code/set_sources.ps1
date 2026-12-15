# Use tools already on PATH, then look in STM32Cube bundles and CubeIDE plugins.
$toolBundleRoot = Join-Path $env:LOCALAPPDATA 'stm32cube\bundles'
$toolPluginRoots = @(Get-Item -Path "${env:SystemDrive}\ST\STM32CubeIDE*\STM32CubeIDE\plugins", "${env:ProgramFiles}\STMicroelectronics\STM32Cube\STM32CubeIDE*\plugins" -ErrorAction SilentlyContinue)
$toolPackages = [ordered]@{
    'cmake.exe'                = 'cmake'
    'ninja.exe'                = 'ninja'
    'arm-none-eabi-gcc.exe'    = 'gnu-tools-for-stm32'
    'STM32_Programmer_CLI.exe' = 'programmer'
}
foreach ($toolName in $toolPackages.Keys) {
    if (Get-Command $toolName -CommandType Application -ErrorAction SilentlyContinue) { continue }
    $package = $toolPackages[$toolName]
    $candidates = @(Get-ChildItem -Path "$toolBundleRoot\$package\*\bin\$toolName" -File -ErrorAction SilentlyContinue)
    if (!$candidates) {
        foreach ($pluginRoot in $toolPluginRoots) {
            $candidates += @(Get-ChildItem -Path "$($pluginRoot.FullName)\com.st.stm32cube.ide.mcu.externaltools.*\tools\bin\$toolName" -File -ErrorAction SilentlyContinue)
        }
    }
    if ($candidates) {
        $bin = ($candidates | Sort-Object LastWriteTime -Descending | Select-Object -First 1).DirectoryName
        $env:Path = "$bin;$env:Path"
    }
}