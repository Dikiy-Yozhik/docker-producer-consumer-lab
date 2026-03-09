FROM ubuntu:22.04

RUN apt-get update && apt-get install -y g++ libhiredis-dev

COPY . .

RUN g++ -std=c++17 -O2 producer.cpp -o producer -lhiredis

CMD ["./producer"]