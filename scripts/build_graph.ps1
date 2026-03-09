param(
    [string]$resultsDir = ""
)

# Если папка не указана, берем последнюю
if ($resultsDir -eq "") {
    $latest = Get-ChildItem "..\results" -Directory | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $latest) {
        Write-Host "No results folders found"
        exit 1
    }
    $resultsDir = $latest.FullName
}

Write-Host "Generating graph from: $resultsDir"

# Запускаем Python скрипт
python plot_graph.py $resultsDir

if ($LASTEXITCODE -eq 0) {
    Write-Host "✅ Graph generated successfully"
    
    # Пытаемся открыть график
    $graphFile = Join-Path $resultsDir "performance_plot.png"
    if (Test-Path $graphFile) {
        Start-Process $graphFile
    }
} else {
    Write-Host "❌ Failed to generate graph"
}