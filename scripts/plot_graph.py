import matplotlib.pyplot as plt
import pandas as pd
import sys
import os

# Находим последнюю папку с результатами
results_dir = sys.argv[1] if len(sys.argv) > 1 else None

if not results_dir or not os.path.exists(results_dir):
    # Ищем самую свежую папку в ..\results
    base_dir = os.path.join("..", "results")
    folders = [f for f in os.listdir(base_dir) if os.path.isdir(os.path.join(base_dir, f))]
    if not folders:
        print("No results folders found")
        sys.exit(1)
    
    folders.sort(reverse=True)
    results_dir = os.path.join(base_dir, folders[0])

print(f"Using results from: {results_dir}")

# Читаем summary.csv
csv_file = os.path.join(results_dir, "summary.csv")
if not os.path.exists(csv_file):
    print(f"summary.csv not found in {results_dir}")
    sys.exit(1)

df = pd.read_csv(csv_file)

# Считаем ускорение
base_time = df[df['consumers'] == 1]['total_seconds'].values[0]
df['speedup'] = base_time / df['total_seconds']
df['ideal'] = base_time / df['consumers']

# Создаем график
plt.figure(figsize=(10, 6))

# Реальное ускорение
plt.plot(df['consumers'], df['total_seconds'], 'bo-', linewidth=2, markersize=8, label='Actual')

# Идеальное ускорение
plt.plot(df['consumers'], df['ideal'], 'r--', linewidth=2, label='Ideal (linear)')

plt.xlabel('Number of Consumers', fontsize=12)
plt.ylabel('Execution Time (seconds)', fontsize=12)
plt.title('Performance Scaling: Actual vs Ideal', fontsize=14)
plt.grid(True, alpha=0.3)
plt.legend()

# Добавляем подписи точек
for i, row in df.iterrows():
    plt.annotate(f"{row['total_seconds']:.1f}s", 
                (row['consumers'], row['total_seconds']),
                textcoords="offset points", 
                xytext=(0,10), 
                ha='center')

# Сохраняем
output_file = os.path.join(results_dir, 'performance_plot.png')
plt.savefig(output_file, dpi=100, bbox_inches='tight')
print(f"Graph saved to: {output_file}")

# Показываем таблицу в консоли
print("\n" + "="*60)
print("RESULTS TABLE")
print("="*60)
print(f"{'Consumers':<10} {'Tasks':<10} {'Time (s)':<12} {'Speedup':<10}")
print("-"*60)
for i, row in df.iterrows():
    print(f"{int(row['consumers']):<10} {int(row['tasks']):<10} {row['total_seconds']:<12.2f} {row['speedup']:<10.2f}")
print("="*60)

# Показываем график (если запущено не в терминале)
plt.show()