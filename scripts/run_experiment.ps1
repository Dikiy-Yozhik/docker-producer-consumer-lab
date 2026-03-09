param(
    [int]$consumers = 2,
    [int]$tasks = 40,
    [int]$iters = 10000000,
    [string]$outDir = "..\results"
)

Write-Host "=" * 50
Write-Host "Running experiment with $consumers consumer(s)"
Write-Host "Tasks: $tasks, iterations: $iters"
Write-Host "=" * 50

# Create results directory
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

Write-Host "[1/6] Cleaning old containers..."
docker-compose -f ..\docker-compose.yml down -v

Write-Host "[2/6] Starting Redis..."
docker-compose -f ..\docker-compose.yml up -d redis
Start-Sleep -Seconds 3

Write-Host "[3/6] Starting $consumers consumer(s)..."
docker-compose -f ..\docker-compose.yml up -d --scale consumer=$consumers consumer
Start-Sleep -Seconds 3

Write-Host "[4/6] Running producer..."
$startTime = Get-Date

# Запускаем producer и сразу удаляем контейнер после завершения
docker-compose -f ..\docker-compose.yml run --rm `
    -e TASKS_COUNT=$tasks `
    -e BASE_ITERATIONS=$iters `
    producer

if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ Producer failed!"
    exit 1
}

Write-Host "[5/6] Waiting for all tasks to complete..."
$completed = 0
while ($completed -lt $tasks) {
    Start-Sleep -Seconds 1
    $completed = docker exec lab-redis redis-cli LLEN completed 2>$null
    if (-not $completed) { $completed = 0 }
    Write-Host "   Completed: $completed of $tasks" -NoNewline
    Write-Host "`r" -NoNewline
}
Write-Host "   ✅ All tasks completed!"

$endTime = Get-Date
$totalSeconds = ($endTime - $startTime).TotalSeconds
Write-Host "   Execution time: $totalSeconds sec"

Write-Host "[6/6] Saving results..."
docker exec lab-redis redis-cli LRANGE completed 0 -1 > "$outDir\raw_$consumers.txt"

# Stop consumers but leave Redis running
docker-compose -f ..\docker-compose.yml stop consumer

# Save metadata - простой вариант
$metadata = @"
consumers=$consumers
tasks=$tasks
iters=$iters
total_seconds=$totalSeconds
date=$(Get-Date -Format "yyyy-MM-dd HH:mm:ss")
"@

# Создаем папку если её нет
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$metadata | Out-File -FilePath "$outDir\meta_$consumers.txt" -Encoding utf8

Write-Host "✅ Experiment completed! Results saved to $outDir"