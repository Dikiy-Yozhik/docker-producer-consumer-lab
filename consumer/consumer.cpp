#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <signal.h>
#include <cstdlib>
#include <iomanip>
#include "redis_client.h"
#include "task.h"
#include "result.h"

volatile bool g_running = true;

void signalHandler(int signum) {
    std::cout << "\n⏹️  Получен сигнал " << signum << ". Завершаем..." << std::endl;
    g_running = false;
}

// Функция для нагрузки CPU
void do_cpu_work(long long iterations) {
    volatile long long dummy = 0;
    for (long long i = 0; i < iterations; ++i) {
        dummy += i * i / 2;  // бесполезные вычисления
    }
}

std::string current_time() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* tm = std::localtime(&now_time);
    char buffer[9];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm);
    return std::string(buffer);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "╔════════════════════════════════════╗" << std::endl;
    std::cout << "║        CONSUMER - Исполнитель     ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    
    // Параметры из переменных окружения
    const char* redis_host = std::getenv("REDIS_HOST");
    std::string host = redis_host ? redis_host : "localhost";
    
    const char* redis_port_str = std::getenv("REDIS_PORT");
    int port = redis_port_str ? std::stoi(redis_port_str) : 6379;
    
    const char* id_str = std::getenv("CONSUMER_ID");
    int consumer_id = id_str ? std::stoi(id_str) : 1;
    
    std::cout << "📊 Параметры:" << std::endl;
    std::cout << "   - Consumer ID: " << consumer_id << std::endl;
    std::cout << "   - Redis: " << host << ":" << port << std::endl;
    
    // Подключение к Redis
    RedisClient redis;
    if (!redis.connect(host, port)) {
        std::cerr << "❌ Не удалось подключиться к Redis" << std::endl;
        return 1;
    }
    
    std::cout << "✅ Подключено к Redis. Ожидаю задачи..." << std::endl;
    
    int tasks_done = 0;
    
    while (g_running) {
        // Ждем задачу (блокирующая операция)
        std::string task_str = redis.blpop("tasks", 0);  // 0 = бесконечное ожидание
        
        if (!g_running) break;
        
        if (task_str.empty()) {
            continue;
        }
        
        // Десериализуем задачу
        Task task = Task::deserialize(task_str);
        
        // Лог начала
        std::string start_time_str = current_time();
        std::cout << "[" << start_time_str << "] "
                  << "👷 Consumer #" << consumer_id 
                  << " начал задачу #" << task.id 
                  << " (итер: " << task.iterations << ")" << std::endl;
        
        // Засекаем время
        std::time_t start = std::time(nullptr);
        
        // ВЫПОЛНЯЕМ РАБОТУ (нагрузка на CPU)
        do_cpu_work(task.iterations);
        
        // Засекаем время окончания
        std::time_t end = std::time(nullptr);
        
        // Лог окончания
        std::string end_time_str = current_time();
        int duration = end - start;
        std::cout << "[" << end_time_str << "] "
                  << "✅ Consumer #" << consumer_id 
                  << " завершил задачу #" << task.id 
                  << " (время: " << duration << " сек)" << std::endl;
        
        // Отправляем результат
        TaskResult result{task.id, consumer_id, start, end, task.iterations};
        redis.rpush("completed", result.serialize());
        
        tasks_done++;
    }
    
    std::cout << "👋 Consumer #" << consumer_id 
              << " завершил работу. Выполнено задач: " << tasks_done << std::endl;
    
    return 0;
}