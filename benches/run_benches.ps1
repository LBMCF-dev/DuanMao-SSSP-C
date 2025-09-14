# PowerShell script to run all C benchmarks, similar to 'cargo bench -F full'
# This builds all benchmarks and then executes them sequentially
# Open PowerShell in the benches directory.
# Run .\run_benches.ps1
# Note: Ensure cmake and the C compiler are in your PATH.
# If you need to rebuild after changes, run cmake --build . from the benches/ directory.

Write-Host "Building all benchmarks..."
& cmake .
if ($LASTEXITCODE -ne 0) {
    Write-Error "CMake configure failed. Exiting."
    exit 1
}
& cmake --build .
if ($LASTEXITCODE -ne 0) {
    Write-Error "CMake build failed. Exiting."
    exit 1
}

Write-Host "Running benchmarks..."

# List of benchmark executables
$benchmarks = @(
    "rome.exe",
    "rome_parallel.exe",
    "livejournal.exe",
    "livejournal_parallel.exe",
    "wiki.exe",
    "wiki_parallel.exe",
    "wiki2.exe",
    "v1_vs_v2.exe"
)

foreach ($bench in $benchmarks) {
    if (Test-Path $bench) {
        Write-Host "Running $bench..."
        & .\$bench
        if ($LASTEXITCODE -ne 0) {
            Write-Warning "Benchmark $bench exited with code $LASTEXITCODE"
        }
    } else {
        Write-Warning "Benchmark executable $bench not found. Skipping."
    }
}

Write-Host "All benchmarks completed."