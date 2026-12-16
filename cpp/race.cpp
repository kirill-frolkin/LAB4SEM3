#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>
#include "tasks.h"
using namespace std;

enum class SyncMethod { MUTEX, SEMAPHORE, BARRIER, SPINLOCK, SPINWAIT, MONITOR };
struct Event { int participant; char symbol; };

class Semaphore {
    mutex m;
    condition_variable cv;
    bool available = true;
public:
    void acquire() { unique_lock<mutex> lock(m); cv.wait(lock, [&] { return available; }); available = false; }
    void release() { { lock_guard<mutex> lock(m); available = true; } cv.notify_one(); }
};

class Barrier {
    mutex m;
    condition_variable cv;
    const int total;
    int waiting = 0, generation = 0;
public:
    explicit Barrier(int n) : total(n) {}
    void wait() {
        unique_lock<mutex> lock(m);
        int current = generation;
        if (++waiting == total) { waiting = 0; ++generation; cv.notify_all(); }
        else cv.wait(lock, [&] { return generation != current; });
    }
};

class Monitor {
    mutex m;
public:
    void add(vector<Event>& events, Event event) { lock_guard<mutex> lock(m); events.push_back(event); }
};

vector<Event> runMethod(SyncMethod method, const vector<string>& tracks, vector<int>& finishOrder) {
    const int count = static_cast<int>(tracks.size());
    const int length = static_cast<int>(tracks[0].size());
    vector<Event> events;
    events.reserve(count * length);
    vector<thread> workers;
    vector<char> stage(count);
    mutex m;
    mutex finishMutex;
    Semaphore semaphore;
    Barrier barrier(count);
    Barrier startLine(count);
    Monitor monitor;
    atomic_flag spin = ATOMIC_FLAG_INIT;
    for (int id = 0; id < count; ++id) {
        workers.emplace_back([&, id] {
            startLine.wait();
            for (int step = 0; step < length; ++step) {
                Event event{id, tracks[id][step]};
                switch (method) {
                    case SyncMethod::MUTEX: { lock_guard<mutex> lock(m); events.push_back(event); break; }
                    case SyncMethod::SEMAPHORE: semaphore.acquire(); events.push_back(event); semaphore.release(); break;
                    case SyncMethod::BARRIER:
                        stage[id] = event.symbol;
                        barrier.wait();
                        if (id == 0) for (int i = 0; i < count; ++i) events.push_back({i, stage[i]});
                        barrier.wait();
                        break;
                    case SyncMethod::SPINLOCK:
                        while (spin.test_and_set(memory_order_acquire)) { }
                        events.push_back(event);
                        spin.clear(memory_order_release);
                        break;
                    case SyncMethod::SPINWAIT:
                        while (spin.test_and_set(memory_order_acquire)) this_thread::yield();
                        events.push_back(event);
                        spin.clear(memory_order_release);
                        break;
                    case SyncMethod::MONITOR: monitor.add(events, event); break;
                }
            }
            lock_guard<mutex> lock(finishMutex);
            finishOrder.push_back(id);
        });
    }
    for (thread& worker : workers) worker.join();
    return events;
}

int runRace() {
    int count, length, repeats;
    cout << "Число участников (1..32), символов (1..200), повторов (1..100): ";
    if (!(cin >> count >> length >> repeats) || count < 1 || count > 32 || length < 1 || length > 200 || repeats < 1 || repeats > 100) {
        cerr << "Некорректные параметры гонки.\n"; return 1;
    }
    mt19937 generator(random_device{}());
    uniform_int_distribution<int> distribution(33, 126);
    vector<string> tracks(count, string(length, ' '));
    for (string& track : tracks) for (char& symbol : track) symbol = static_cast<char>(distribution(generator));
    const char* names[] = {"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};
    cout << "Одинаковые дорожки для всех способов:\n";
    for (int i = 0; i < count; ++i) cout << "Участник " << i + 1 << ": " << tracks[i] << '\n';
    for (int method = 0; method < 6; ++method) {
        double total = 0;
        vector<Event> events;
        vector<int> finishOrder;
        for (int repeat = 0; repeat < repeats; ++repeat) {
            auto start = chrono::steady_clock::now();
            finishOrder.clear();
            events = runMethod(static_cast<SyncMethod>(method), tracks, finishOrder);
            auto end = chrono::steady_clock::now();
            total += chrono::duration<double, micro>(end - start).count();
            vector<string> actual(count);
            for (Event e : events) actual[e.participant] += e.symbol;
            if (actual != tracks) { cerr << "Ошибка: журнал не совпадает с дорожками.\n"; return 1; }
        }
        cout << "\n" << names[method] << ": " << fixed << setprecision(2) << total / repeats << " мкс в среднем; событий: " << events.size() << "\nПорядок: ";
        for (Event e : events) cout << '[' << e.participant + 1 << ':' << e.symbol << "] ";
        cout << "\nПорядок завершения участников:\n";
        for (size_t place = 0; place < finishOrder.size(); ++place)
            cout << place + 1 << " место: участник " << finishOrder[place] + 1 << '\n';
    }
    return 0;
}
