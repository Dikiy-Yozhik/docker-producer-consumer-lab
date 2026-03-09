param(
    [int[]]$consumerList = @(1,2,3,4,5,6),
    [int]$tasks = 40,
    [int]$iters = 10000000
)

Write-Host "=" * 50
Write-Host "STARTING EXPERIMENT SERIES"
Write-Host "=" * 50
Write-Host "Runs: $($consumerList.Count)"
Write-Host "Tasks: $tasks, Iterations: $iters"
Write-Host ""

# Create results folder with timestamp
$timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$resultDir = "..\results\$timestamp"
New-Item -ItemType Directory -Force -Path $resultDir | Out-Null

# Summary CSV file - используем простой Out-File
$summaryFile = "$resultDir\summary.csv"
"consumers,tasks,iters,total_seconds" | Out-File -FilePath $summaryFile -Encoding utf8

# Run all experiments
foreach ($n in $consumerList) {
    Write-Host "▶️  Running with $n consumer(s)" -ForegroundColor Yellow
    
    # Run experiment
    & .\run_experiment.ps1 -consumers $n -tasks $tasks -iters $iters -outDir $resultDir
    
    # Add to summary - читаем meta файл
    $metaFile = "$resultDir\meta_$n.txt"
    if (Test-Path $metaFile) {
        $metaContent = Get-Content $metaFile
        $meta = @{}
        foreach ($line in $metaContent) {
            $key, $value = $line -split '='
            $meta[$key] = $value
        }
        "$n,$tasks,$iters,$($meta.total_seconds)" | Out-File -FilePath $summaryFile -Encoding utf8 -Append
    }
    
    Write-Host "✅ Completed $n consumer(s)" -ForegroundColor Green
    Write-Host ""
}

Write-Host "=" * 50
Write-Host "✅ ALL EXPERIMENTS COMPLETED"
Write-Host "Results folder: $resultDir"
Write-Host "Summary table: $summaryFile"
Write-Host "=" * 50