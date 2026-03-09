FROM ubuntu:22.04

RUN apt-get update && apt-get install -y g++ libhiredis-dev && rm -rf /var/lib/apt/lists/*

COPY redis_client.h task.h result.h consumer.cpp .

RUN g++ -std=c++17 -O2 consumer.cpp -o consumer -lhiredis

ENV REDIS_HOST=localhost REDIS_PORT=6379 CONSUMER_ID=1

ENTRYPOINT ["./consumer"]