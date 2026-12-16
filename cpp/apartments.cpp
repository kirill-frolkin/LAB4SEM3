#include <sstream>
#include <random>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <thread>
#include <vector>

using namespace std;

enum class InputChoice { MANUAL = 1, GENERATE = 2 };
enum class OutputChoice { ALL = 1, FIRST_20 = 2 };

struct Apartment {
    string address;
    int rooms;
    long long price; // Стоимость в копейках.
    double distance;
};

struct Result {
    double average = 0;
    size_t count = 0;
    vector<size_t> selected;
};

// Каждый поток записывает результат только в свою ячейку.
struct Part {
    long long sum = 0;
    size_t count = 0;
    vector<size_t> selected;
};

void calculatePart(const vector<Apartment>& apartments, size_t begin, size_t end, Part& part) {
    for (size_t i = begin; i < end; ++i) {
        if (apartments[i].distance < 1.0) {
            part.sum += apartments[i].price;
            ++part.count;
        }
    }
}

void selectPart(const vector<Apartment>& apartments, size_t begin, size_t end,
                long long sum, size_t count, Part& part) {
    for (size_t i = begin; i < end; ++i) {
        if (apartments[i].distance < 1.0 && apartments[i].price * static_cast<long long>(count) < sum) {
            part.selected.push_back(i);
        }
    }
}

Result processApartments(const vector<Apartment>& apartments, size_t threadCount, bool parallel) {
    Result result;
    if (apartments.empty()) return result;
    if (!parallel) threadCount = 1;
    if (threadCount > apartments.size()) threadCount = apartments.size();
    vector<Part> parts(threadCount);
    vector<thread> threads;

    // Два прохода: сначала средняя цена, затем поиск квартир дешевле неё.
    for (size_t i = 0; i < threadCount; ++i) {
        size_t begin = apartments.size() * i / threadCount;
        size_t end = apartments.size() * (i + 1) / threadCount;
        if (parallel) threads.emplace_back(calculatePart, cref(apartments), begin, end, ref(parts[i]));
        else calculatePart(apartments, begin, end, parts[i]);
    }
    for (thread& worker : threads) worker.join();
    long long sum = 0;
    for (const Part& part : parts) {
        sum += part.sum;
        result.count += part.count;
    }
    if (result.count == 0) return result;
    result.average = static_cast<double>(sum) / result.count / 100.0;
    threads.clear();
    for (size_t i = 0; i < threadCount; ++i) {
        size_t begin = apartments.size() * i / threadCount;
        size_t end = apartments.size() * (i + 1) / threadCount;
        if (parallel) threads.emplace_back(selectPart, cref(apartments), begin, end, sum, result.count, ref(parts[i]));
        else selectPart(apartments, begin, end, sum, result.count, parts[i]);
    }
    for (thread& worker : threads) worker.join();
    for (const Part& part : parts) {
        result.selected.insert(result.selected.end(), part.selected.begin(), part.selected.end());
    }
    return result;
}

bool readDecimal(string token, double& value) {
    replace(token.begin(), token.end(), ',', '.');
    istringstream input(token);
    return (input >> value) && input.eof() && isfinite(value);
}

int runApartments() {
    int n, requestedThreads, inputMode;
    cout << "Ввод данных: 1 — вручную, 2 — случайная генерация: ";
    if (!(cin >> inputMode) || (inputMode != static_cast<int>(InputChoice::MANUAL) && inputMode != static_cast<int>(InputChoice::GENERATE))) { cerr << "Неверный способ ввода.\n"; return 1; }
    cout << "Количество квартир: ";
    if (!(cin >> n) || n < 0 || n > 1000000) { cerr << "Ошибка: количество должно быть от 0 до 1000000.\n"; return 1; }
    cout << "Количество потоков: ";
    if (!(cin >> requestedThreads) || requestedThreads < 1 || requestedThreads > 1000) { cerr << "Ошибка: количество потоков должно быть от 1 до 1000.\n"; return 1; }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    vector<Apartment> apartments(n);
    if (static_cast<InputChoice>(inputMode) == InputChoice::GENERATE) {
        mt19937 generator(random_device{}());
        uniform_int_distribution<int> rooms(1, 5), price(10000, 150000), distance(0, 3000);
        for (int i = 0; i < n; ++i) {
            apartments[i] = {"Квартира " + to_string(i + 1), rooms(generator),
                             static_cast<long long>(price(generator)) * 100, distance(generator) / 1000.0};
        }
        cout << "Сгенерировано квартир: " << n << '\n';
    } else for (int i = 0; i < n; ++i) {
        cout << "Квартира " << i + 1 << ": адрес: ";
        if (!getline(cin, apartments[i].address) || apartments[i].address.empty()) { cerr << "Ошибка: пустой адрес.\n"; return 1; }
        double priceRubles;
        while (true) {
            cout << "Комнаты, стоимость (руб.), расстояние до метро (км): ";
            string priceToken, distanceToken;
            if (!(cin >> apartments[i].rooms >> priceToken >> distanceToken) ||
                !readDecimal(priceToken, priceRubles) || !readDecimal(distanceToken, apartments[i].distance)) {
                if (cin.eof()) { cerr << "Ввод завершён.\n"; return 1; }
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cerr << "Ошибка: введите три числа. Повторите ввод данных квартиры.\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (apartments[i].rooms < 1) {
                cerr << "Ошибка: число комнат должно быть не меньше 1.\n";
            } else if (!isfinite(priceRubles) || priceRubles < 0 || priceRubles > 1000000000 ||
                       abs(priceRubles * 100 - round(priceRubles * 100)) > 0.00001) {
                cerr << "Ошибка: стоимость должна быть от 0 до 1000000000 рублей, не более двух знаков после точки.\n";
            } else if (!isfinite(apartments[i].distance) || apartments[i].distance < 0) {
                cerr << "Ошибка: расстояние должно быть неотрицательным числом.\n";
            } else {
                apartments[i].price = llround(priceRubles * 100);
                break;
            }
            cerr << "Повторите ввод трёх значений для этой квартиры.\n";
        }
    }
    auto start = chrono::steady_clock::now();
    Result sequential = processApartments(apartments, 1, false);
    auto middle = chrono::steady_clock::now();
    Result parallel = processApartments(apartments, requestedThreads, true);
    auto finish = chrono::steady_clock::now();
    cout << fixed << setprecision(2);
    cout << "\nВремя последовательной обработки: " << chrono::duration<double, micro>(middle - start).count() << " мкс\n";
    cout << "Время многопоточной обработки: " << chrono::duration<double, micro>(finish - middle).count() << " мкс\n";
    cout << "Квартир ближе 1 км: " << parallel.count << '\n';
    if (parallel.count == 0) { cout << "Средняя стоимость не определена: подходящих квартир нет.\n"; return 0; }
    cout << "Средняя стоимость: " << parallel.average << " руб.\n";
    cout << "Квартиры дешевле средней:\n";
    if (parallel.selected.empty()) cout << "Нет подходящих квартир.\n";
    cout << "Найдено квартир: " << parallel.selected.size() << '\n';
    size_t limit = parallel.selected.size();
    if (limit > 20 && static_cast<InputChoice>(inputMode) == InputChoice::GENERATE) {
        int choice;
        cout << "Вывод: 1 — все квартиры, 2 — первые 20: ";
        if (!(cin >> choice) || (choice != static_cast<int>(OutputChoice::ALL) && choice != static_cast<int>(OutputChoice::FIRST_20))) { cerr << "Неверный вариант вывода.\n"; return 1; }
        if (static_cast<OutputChoice>(choice) == OutputChoice::FIRST_20) limit = 20;
    }
    for (size_t position = 0; position < limit; ++position) {
        size_t i = parallel.selected[position];
        const Apartment& a = apartments[i];
        cout << a.address << "; комнат: " << a.rooms << "; цена: " << a.price / 100.0 << " руб.; до метро: " << a.distance << " км\n";
    }
    if (sequential.selected != parallel.selected || sequential.count != parallel.count ||
        abs(sequential.average - parallel.average) > 1e-8 * max(1.0, abs(sequential.average))) {
        cerr << "Внимание: результаты обработки различаются.\n";
        return 1;
    }
    return 0;
}
