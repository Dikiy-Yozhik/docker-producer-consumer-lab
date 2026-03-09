// src/task_generator.h
#ifndef TASK_GENERATOR_H
#define TASK_GENERATOR_H

#include "task.h"
#include <vector>
#include <random>
#include <chrono>

class TaskGenerator {
private:
    int nextId;
    int totalTasks;
    long long baseIterations;
    std::mt19937 rng;
    
public:
    TaskGenerator(int count, long long iterations) 
        : nextId(1), totalTasks(count), baseIterations(iterations) {
        // Используем случайный seed на основе времени
        auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
        rng.seed(seed);
    }
    
    // Генерация всех задач с вариацией нагрузки
    std::vector<Task> generateAll() {
        std::vector<Task> tasks;
        tasks.reserve(totalTasks);
        
        std::uniform_real_distribution<> loadDist(0.8, 1.2);  // ±20%
        std::uniform_int_distribution<> typeDist(0, 2);
        
        for (int i = 0; i < totalTasks; ++i) {
            long long actualIters = static_cast<long long>(baseIterations * loadDist(rng));
            int type = typeDist(rng);
            tasks.emplace_back(nextId++, actualIters, type);
        }
        
        return tasks;
    }
    
    // Для экспериментов - детерминированная генерация
    std::vector<Task> generateFixed() {
        std::vector<Task> tasks;
        tasks.reserve(totalTasks);
        
        for (int i = 0; i < totalTasks; ++i) {
            // Четные задачи - легкие (50% нагрузки), нечетные - тяжелые (150% нагрузки)
            long long iters = (i % 2 == 0) ? baseIterations * 0.5 : baseIterations * 1.5;
            tasks.emplace_back(i + 1, iters, i % 3);
        }
        
        return tasks;
    }
};

#endif