#include <iostream>
#include "tasks.h"
using namespace std;

enum class MenuChoice { EXIT = 0, RACE = 1, APARTMENTS = 2, PHILOSOPHERS = 3 };
int main() {
    while (true) {
        cout << "\n1. Гонка символов и синхронизация\n2. Квартиры (вариант 21)\n3. Обедающие философы (вариант 2)\n0. Выход\nВыберите задание: ";
        int input;
        if (!(cin >> input)) return 0;
        switch (static_cast<MenuChoice>(input)) {
            case MenuChoice::RACE: if (runRace() != 0) return 1; break;
            case MenuChoice::APARTMENTS: if (runApartments() != 0) return 1; break;
            case MenuChoice::PHILOSOPHERS: if (runPhilosophers() != 0) return 1; break;
            case MenuChoice::EXIT: return 0;
            default: cout << "Нет такого пункта меню.\n";
        }
    }
}
