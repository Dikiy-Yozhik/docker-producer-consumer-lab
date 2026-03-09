#!/usr/bin/env python3
import sys
import os
from collections import defaultdict

def analyze_file(filename):
    results = []
    with open(filename, 'r') as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            # task_id:consumer_id:start:end:iters
            parts = line.split(':')
            if len(parts) == 5:
                results.append({
                    'task_id': int(parts[0]),
                    'consumer_id': int(parts[1]),
                    'start': int(parts[2]),
                    'end': int(parts[3]),
                    'iters': int(parts[4])
                })
    
    if not results:
        print("Нет данных")
        return
    
    # Статистика по consumer'ам
    consumer_stats = defaultdict(lambda: {'tasks': 0, 'total_time': 0})
    total_time = 0
    
    for r in results:
        consumer_stats[r['consumer_id']]['tasks'] += 1
        task_time = r['end'] - r['start']
        consumer_stats[r['consumer_id']]['total_time'] += task_time
        total_time = max(total_time, r['end']) - min(r['start'] for r in results)
    
    print("\n📊 СТАТИСТИКА ВЫПОЛНЕНИЯ")
    print("=" * 50)
    print(f"Всего задач: {len(results)}")
    print(f"Общее время: {total_time} сек")
    print(f"Среднее время задачи: {total_time/len(results):.2f} сек")
    print("\n📈 Распределение по consumer'ам:")
    print("-" * 40)
    print(f"{'Consumer':<10} {'Задач':<10} {'Время':<10}")
    print("-" * 40)
    
    for cid in sorted(consumer_stats.keys()):
        stats = consumer_stats[cid]
        print(f"{cid:<10} {stats['tasks']:<10} {stats['total_time']:<10} сек")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Использование: python collector.py <raw_data_file>")
        sys.exit(1)
    
    analyze_file(sys.argv[1])