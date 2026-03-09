#ifndef RESULT_H
#define RESULT_H

#include <string>
#include <sstream>
#include <ctime>

struct TaskResult {
    int task_id;
    int consumer_id;
    std::time_t start_time;
    std::time_t end_time;
    long long iterations_done;
    
    std::string serialize() const {
        std::ostringstream oss;
        oss << task_id << "|" 
            << consumer_id << "|"
            << start_time << "|"
            << end_time << "|"
            << iterations_done;
        return oss.str();
    }
    
    static TaskResult deserialize(const std::string& data) {
        TaskResult res;
        std::istringstream iss(data);
        std::string token;
        
        std::getline(iss, token, '|'); res.task_id = std::stoi(token);
        std::getline(iss, token, '|'); res.consumer_id = std::stoi(token);
        std::getline(iss, token, '|'); res.start_time = std::stoll(token);
        std::getline(iss, token, '|'); res.end_time = std::stoll(token);
        std::getline(iss, token, '|'); res.iterations_done = std::stoll(token);
        
        return res;
    }
};

#endif