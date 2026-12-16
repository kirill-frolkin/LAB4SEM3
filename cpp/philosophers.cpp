#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include "tasks.h"
using namespace std;

// Ограничитель допуска не позволяет всем философам одновременно занять свои вилки.
class AdmissionGate {
    mutex guard;
    condition_variable changed;
    int available;
public:
    explicit AdmissionGate(int count) : available(count - 1) {}
    void enter() {
        unique_lock<mutex> lock(guard);
        changed.wait(lock, [this] { return available > 0; });
        --available;
    }
    void leave() {
        { lock_guard<mutex> lock(guard); ++available; }
        changed.notify_one();
    }
};

void dine(int id, int count, int meals, vector<mutex>& forks,
          AdmissionGate& gate, mutex& output, vector<int>& eaten) {
    int ownFork = id;
    int neighborFork = (id + 1) % count;
    for (int meal = 1; meal <= meals; ++meal) {
        {
            lock_guard<mutex> lock(output);
            cout << "Философ " << id + 1 << ": размышляет\n";
        }
        this_thread::sleep_for(chrono::milliseconds(1));
        {
            lock_guard<mutex> lock(output);
            cout << "Философ " << id + 1 << ": хочу есть; слуга запрашивает вилки\n";
        }
        gate.enter();
        {
            // Слуга занимает свою вилку и запрашивает вилку соседа.
            lock_guard<mutex> own(forks[ownFork]);
            lock_guard<mutex> neighbor(forks[neighborFork]);
            {
                lock_guard<mutex> lock(output);
                cout << "Слуга " << id + 1 << ": вилки " << ownFork + 1 << " и "
                     << neighborFork + 1 << " получены; философ " << id + 1
                     << " ест (приём " << meal << ")\n";
            }
            this_thread::sleep_for(chrono::milliseconds(1));
            ++eaten[id];
            {
                lock_guard<mutex> lock(output);
                cout << "Философ " << id + 1 << ": закончил; слуга возвращает вилки\n";
            }
        }
        gate.leave();
    }
}

int runPhilosophers() {
    int count, meals;
    cout << "Число философов (2..10) и приёмов пищи каждого (1..20): ";
    if (!(cin >> count >> meals) || count < 2 || count > 10 || meals < 1 || meals > 20) {
        cerr << "Некорректные параметры задачи философов.\n";
        return 1;
    }
    vector<mutex> forks(count);
    vector<int> eaten(count, 0);
    AdmissionGate gate(count);
    mutex output;
    vector<thread> philosophers;
    for (int id = 0; id < count; ++id)
        philosophers.emplace_back(dine, id, count, meals, ref(forks), ref(gate), ref(output), ref(eaten));
    for (thread& philosopher : philosophers) philosopher.join();
    cout << "Результат:\n";
    for (int id = 0; id < count; ++id)
        cout << "Философ " << id + 1 << ": приёмов пищи " << eaten[id] << '\n';
    cout << "Все философы завершили работу.\n";
    return 0;
}
