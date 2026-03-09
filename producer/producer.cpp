// src/producer.cpp
#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <signal.h>
#include <memory>
#include <cstdlib>

#include "redis_client.h"
#include "task.h"
#include "task_generator.h"

volatile bool g_running = true;

void signalHandler(int signum) {
    std::cout << "\n⏹️  Получен сигнал " << signum << ". Завершаем..." << std::endl;
    g_running = false;
}

int main(int argc, char* argv[]) {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "╔════════════════════════════════════╗" << std::endl;
    std::cout << "║     PRODUCER - Генератор задач    ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    
    // Параметры из переменных окружения (для Docker)
    const char* redis_host = std::getenv("REDIS_HOST");
    std::string host = redis_host ? redis_host : "localhost";
    
    const char* redis_port_str = std::getenv("REDIS_PORT");
    int port = redis_port_str ? std::stoi(redis_port_str) : 6379;
    
    const char* tasks_str = std::getenv("TASKS_COUNT");
    int task_count = tasks_str ? std::stoi(tasks_str) : 30;
    
    const char* iters_str = std::getenv("BASE_ITERATIONS");
    long long base_iters = iters_str ? std::stoll(iters_str) : 5000000;  // 5 млн по умолчанию
    
    const char* delay_str = std::getenv("TASK_DELAY_MS");
    int delay_ms = delay_str ? std::stoi(delay_str) : 100;
    
    std::cout << "📊 Параметры:" << std::endl;
    std::cout << "   - Redis: " << host << ":" << port << std::endl;
    std::cout << "   - Задач: " << task_count << std::endl;
    std::cout << "   - Базовые итерации: " << base_iters << std::endl;
    std::cout << "   - Задержка между задачами: " << delay_ms << " мс" << std::endl;
    
    try {
        // Подключение к Redis
        RedisClient redis;
        if (!redis.connect(host, port)) {
            std::cerr << "❌ Не удалось подключиться к Redis" << std::endl;
            return 1;
        }
        
        if (!redis.ping()) {
            std::cerr << "❌ Redis не отвечает на PING" << std::endl;
            return 1;
        }
        
        std::cout << "✅ Подключено к Redis" << std::endl;
        
        // Генератор задач
        TaskGenerator generator(task_count, base_iters);
        std::vector<Task> tasks = generator.generateAll();  // или generateFixed()
        
        std::cout << "\n📝 Начинаем отправку " << task_count << " задач..." << std::endl;
        
        auto start_time = std::chrono::steady_clock::now();
        int sent = 0;
        
        for (const auto& task : tasks) {
            if (!g_running) break;
            
            std::string task_str = task.serialize();
            if (redis.rpush("tasks", task_str)) {
                sent++;
                
                // Красивый лог с временем
                auto now = std::chrono::system_clock::now();
                std::time_t now_time = std::chrono::system_clock::to_time_t(now);
                std::tm* tm = std::localtime(&now_time);
                
                std::cout << "[" << std::put_time(tm, "%H:%M:%S") << "] "
                          << "📤 Задача #" << task.id 
                          << " | итер: " << task.iterations 
                          << " | тип: " << task.type 
                          << " | создана: " << task.getTimeStr() 
                          << std::endl;
                
                std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            } else {
                std::cerr << "❌ Ошибка отправки задачи #" << task.id << std::endl;
            }
        }
        
        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>
                       (end_time - start_time).count();
        
        std::cout << "\n✅ Отправлено задач: " << sent << std::endl;
        std::cout << "⏱️  Время: " << duration << " мс" << std::endl;
        if (sent > 0) {
            std::cout << "⚡ Скорость: " << (sent * 1000.0 / duration) << " задач/сек" << std::endl;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Ошибка: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "👋 Producer завершил работу" << std::endl;
    
    if (tasks_sent == expected_tasks) {
        return 0;  // успех
    } else {
        return 1;  // ошибка
    }
}