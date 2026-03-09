// src/task.h
#ifndef TASK_H
#define TASK_H

#include <string>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>

struct Task {
    int id;
    long long iterations;
    std::time_t created_at;
    int type;
    
    Task() : id(0), iterations(0), created_at(0), type(0) {}
    
    Task(int i, long long it, int t = 0) : id(i), iterations(it), type(t) {
        created_at = std::time(nullptr);
    }
    
    std::string serialize() const {
        std::ostringstream oss;
        oss << id << "|" << iterations << "|" << created_at << "|" << type;
        return oss.str();
    }
    
    static Task deserialize(const std::string& data) {
        Task task;
        std::istringstream iss(data);
        std::string token;
        
        std::getline(iss, token, '|'); task.id = std::stoi(token);
        std::getline(iss, token, '|'); task.iterations = std::stoll(token);
        std::getline(iss, token, '|'); task.created_at = std::stoll(token);
        std::getline(iss, token, '|'); task.type = std::stoi(token);
        
        return task;
    }
    
    std::string getTimeStr() const {
        std::tm* tm = std::localtime(&created_at);
        char buffer[20];
        std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm);
        return std::string(buffer);
    }
};

#endif