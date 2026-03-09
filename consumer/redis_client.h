#ifndef REDIS_CLIENT_H
#define REDIS_CLIENT_H

#include <iostream>
#include <string>
#include <hiredis/hiredis.h>

class RedisClient {
private:
    redisContext* context;
    bool connected;
    
public:
    RedisClient() : context(nullptr), connected(false) {}
    
    ~RedisClient() {
        disconnect();
    }
    
    bool connect(const std::string& host, int port, int timeout_sec = 5) {
        struct timeval timeout = { timeout_sec, 0 };
        context = redisConnectWithTimeout(host.c_str(), port, timeout);
        
        if (context == nullptr || context->err) {
            if (context) {
                std::cerr << "❌ Ошибка подключения: " << context->errstr << std::endl;
                redisFree(context);
                context = nullptr;
            } else {
                std::cerr << "❌ Не удалось выделить память для контекста" << std::endl;
            }
            connected = false;
            return false;
        }
        
        connected = true;
        std::cout << "✅ Подключено к Redis " << host << ":" << port << std::endl;
        return true;
    }
    
    void disconnect() {
        if (context != nullptr) {
            redisFree(context);
            context = nullptr;
            connected = false;
            std::cout << "🔌 Отключено от Redis" << std::endl;
        }
    }
    
    bool isConnected() const {
        return connected && context != nullptr;
    }
    
    bool ping() {
        if (!isConnected()) {
            std::cerr << "❌ Нет подключения к Redis" << std::endl;
            return false;
        }
        
        redisReply* reply = (redisReply*)redisCommand(context, "PING");
        if (reply == nullptr) {
            std::cerr << "❌ Ошибка выполнения PING" << std::endl;
            return false;
        }
        
        bool result = (reply->type == REDIS_REPLY_STATUS && 
                      reply->str != nullptr && 
                      std::string(reply->str) == "PONG");
        
        freeReplyObject(reply);
        return result;
    }
    
    bool set(const std::string& key, const std::string& value) {
        if (!isConnected()) {
            std::cerr << "❌ Нет подключения к Redis" << std::endl;
            return false;
        }
        
        redisReply* reply = (redisReply*)redisCommand(context, "SET %s %s", 
                                                      key.c_str(), value.c_str());
        if (reply == nullptr) {
            std::cerr << "❌ Ошибка выполнения SET" << std::endl;
            return false;
        }
        
        bool success = (reply->type != REDIS_REPLY_ERROR);
        freeReplyObject(reply);
        return success;
    }
    
    std::string get(const std::string& key) {
        if (!isConnected()) {
            std::cerr << "❌ Нет подключения к Redis" << std::endl;
            return "";
        }
        
        redisReply* reply = (redisReply*)redisCommand(context, "GET %s", key.c_str());
        if (reply == nullptr) {
            std::cerr << "❌ Ошибка выполнения GET" << std::endl;
            return "";
        }
        
        std::string result;
        if (reply->type == REDIS_REPLY_STRING && reply->str) {
            result = reply->str;
        }
        
        freeReplyObject(reply);
        return result;
    }
    
    bool del(const std::string& key) {
        if (!isConnected()) {
            std::cerr << "❌ Нет подключения к Redis" << std::endl;
            return false;
        }
        
        redisReply* reply = (redisReply*)redisCommand(context, "DEL %s", key.c_str());
        if (reply == nullptr) {
            std::cerr << "❌ Ошибка выполнения DEL" << std::endl;
            return false;
        }
        
        bool success = (reply->type != REDIS_REPLY_ERROR);
        freeReplyObject(reply);
        return success;
    }
    
    // Для работы с очередями (RPUSH - добавить в конец)
    bool rpush(const std::string& queue, const std::string& value) {
        if (!isConnected()) return false;
        
        redisReply* reply = (redisReply*)redisCommand(context, "RPUSH %s %s", 
                                                      queue.c_str(), value.c_str());
        if (reply == nullptr) return false;
        
        freeReplyObject(reply);
        return true;
    }
    
    // BLPOP - блокирующее получение из очереди (ждет, пока появится элемент)
    std::string blpop(const std::string& queue, int timeout = 0) {
        if (!isConnected()) return "";
        
        redisReply* reply = (redisReply*)redisCommand(context, "BLPOP %s %d", 
                                                      queue.c_str(), timeout);
        if (reply == nullptr || reply->type != REDIS_REPLY_ARRAY) {
            if (reply) freeReplyObject(reply);
            return "";
        }
        
        // BLPOP возвращает массив из 2 элементов: [queue_name, value]
        std::string result;
        if (reply->element[1] && reply->element[1]->str) {
            result = reply->element[1]->str;
        }
        
        freeReplyObject(reply);
        return result;
    }
};

#endif