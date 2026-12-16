CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic -pthread

.PHONY: all cpp go run-cpp run-go clean

all: cpp go

cpp: lab4_cpp

go: lab4_go

lab4_cpp: cpp/main.cpp cpp/race.cpp cpp/apartments.cpp cpp/philosophers.cpp cpp/tasks.h
	$(CXX) $(CXXFLAGS) cpp/main.cpp cpp/race.cpp cpp/apartments.cpp cpp/philosophers.cpp -o $@

lab4_go: go/main.go go/race.go go/apartments.go go/philosophers.go go/go.mod
	cd go && go build -o ../lab4_go .

run-cpp: cpp
	./lab4_cpp

run-go: go
	./lab4_go

clean:
	rm -f lab4_cpp lab4_go
