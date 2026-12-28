#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <set>
#include <cmath>
#include <locale>
#include <string>
#include <vector>
#include <limits>
#include <cstdlib>
#include <ctime>
#include "absl/time/civil_time.h"
#include <windows.h>

using namespace std;

// Перевірка, чи є дата коректною
bool isValidDate(int day, int month, int year) {
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    tm date = {};
    date.tm_mday = day;
    date.tm_mon = month - 1;
    date.tm_year = year - 1900;
    date.tm_isdst = -1;

    if (mktime(&date) == -1) {
        return false;
    }

    return date.tm_mday == day &&
        date.tm_mon == month - 1 &&
        date.tm_year == year - 1900;
}

// Розбір рядка формату ДД.ММ.РРРР та перевірка коректності дати
bool parseDate(const string& text, int& day, int& month, int& year) {
    char dot1 = '\0', dot2 = '\0';
    stringstream ss(text);

    if (!(ss >> day >> dot1 >> month >> dot2 >> year)) {
        return false;
    }

    // Перевіряємо роздільники та відсутність зайвих символів у кінці
    if (dot1 != '.' || dot2 != '.' || !(ss >> ws).eof()) {
        return false;
    }

    return isValidDate(day, month, year);
}

// Перетворення дати у числовий ключ РРРРММДД для швидкого пошуку
int dateKey(const tm& date) {
    return (date.tm_year + 1900) * 10000 + (date.tm_mon + 1) * 100 + date.tm_mday;
}

// Перевірка, чи припадає дата на суботу або неділю
bool isWeekend(const tm& date) {
    const absl::CivilDay civilDay(date.tm_year + 1900,
        date.tm_mon + 1,
        date.tm_mday);
    const absl::Weekday weekday = absl::GetWeekday(civilDay);
    return weekday == absl::Weekday::saturday ||
        weekday == absl::Weekday::sunday;
}

// Перевірка, чи є день буднім (пн–пт)
bool isWeekday(const tm& date) {
    return !isWeekend(date);
}

// Завантаження святкових днів із файлу
bool loadHolidays(const string& filename, set<int>& holidays) {
    ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    holidays.clear();
    string line;

    while (getline(file, line)) {
        // Пропускаємо порожні рядки або рядки лише з пробілів
        stringstream check(line);
        string trimmed;
        if (!(check >> trimmed)) {
            continue;
        }

        int day = 0, month = 0, year = 0;
        if (!parseDate(line, day, month, year)) {
            continue;
        }

        tm holiday = {};
        holiday.tm_mday = day;
        holiday.tm_mon = month - 1;
        holiday.tm_year = year - 1900;
        holiday.tm_isdst = -1;

        if (mktime(&holiday) != -1) {
            holidays.insert(dateKey(holiday));
        }
    }

    return true;
}

// Перевірка, чи є день робочим (будній день і не свято)
bool isWorkingDay(const tm& date, const set<int>& holidays) {
    return isWeekday(date) && holidays.find(dateKey(date)) == holidays.end();
}

// Обчислення результату за датою та кількістю робочих днів (обидва значення - текст).
// Повертає дату ДД.ММ.РРРР або "ПОМИЛКА", якщо дані некоректні.
string calculate(const string& dateText, const string& daysText, const set<int>& holidays) {
    const string error = "ПОМИЛКА";
    const int maxWorkdays = 100000; // захист від надто довгих обчислень

    int day = 0, month = 0, year = 0;
    if (!parseDate(dateText, day, month, year)) {
        return error;
    }

    // Нормалізуємо кому на крапку для незалежного від локалі розбору дробових чисел
    string normalizedDays = daysText;
    size_t commaCount = 0;
    for (char& ch : normalizedDays) {
        if (ch == ',') {
            commaCount++;
            ch = '.';
        }
    }
    if (commaCount > 1 || normalizedDays.find('.') != normalizedDays.rfind('.')) {
        return error;
    }

    stringstream ss(normalizedDays);
    ss.imbue(locale::classic());
    double rawWorkdays = 0.0;
    if (!(ss >> rawWorkdays) || !(ss >> ws).eof() || !isfinite(rawWorkdays)) {
        return error;
    }

    const double rounded = round(rawWorkdays);
    if (!isfinite(rounded) ||
        rounded > static_cast<double>(maxWorkdays) ||
        rounded < static_cast<double>(-maxWorkdays)) {
        return error;
    }

    const int workdays = static_cast<int>(llround(rawWorkdays));

    tm date = {};
    date.tm_mday = day;
    date.tm_mon = month - 1;
    date.tm_year = year - 1900;
    date.tm_isdst = -1;
    mktime(&date);

    int direction = (workdays >= 0) ? 1 : -1;
    int remaining = abs(workdays);

    while (remaining > 0) {
        date.tm_mday += direction;
        date.tm_isdst = -1;
        if (mktime(&date) == -1) {
            return error; // вихід за межі дат, які підтримує система
        }

        if (isWorkingDay(date, holidays)) {
            remaining--;
        }
    }

    stringstream result;
    result << setfill('0') << setw(2) << date.tm_mday << "."
        << setw(2) << (date.tm_mon + 1) << "."
        << setw(4) << (date.tm_year + 1900);
    return result.str();
}

// Обробка одного рядка "ДД.ММ.РРРР N" (використовується тестами)
string process(const string& input) {
    set<int> holidays;
    stringstream ss(input);
    string dateText, daysText, extra;

    if (!loadHolidays("holidays.txt", holidays) ||
        !(ss >> dateText >> daysText) || (ss >> extra)) {
        return "ПОМИЛКА";
    }

    return calculate(dateText, daysText, holidays);
}

// Звичайна робота програми. Повертає код завершення: 0 - успіх, 1 - помилка.
int process() {
    set<int> holidays;
    if (!loadHolidays("holidays.txt", holidays)) {
        cout << "Помилка: не вдається відкрити holidays.txt" << endl;
        return 1;
    }

    string repeat;

    do {
        string inputDate, inputDays;

        cout << "Впишіть дату (ДД.ММ.РРРР): ";
        if (!getline(cin, inputDate)) {
            return 0;
        }

        cout << "Впишіть кількість робочих днів: ";
        if (!getline(cin, inputDays)) {
            return 0;
        }

        const string result = calculate(inputDate, inputDays, holidays);
        if (result == "ПОМИЛКА") {
            cout << "Помилка: некоректна дата або кількість робочих днів." << endl;
        }
        else {
            cout << "Результат: " << result << endl;
        }

        while (true) {
            cout << "Повторити програму? (y/n): ";
            if (!getline(cin, repeat)) {
                return 0;
            }
            if (repeat == "y" || repeat == "Y" || repeat == "n" || repeat == "N") {
                break;
            }
            cout << "Помилка: впишіть y або n." << endl;
        }
    } while (repeat == "y" || repeat == "Y");

    return 0;
}

struct TestCase
{
    std::string input; // що подаємо на вхід
    std::string expected; // що очікуємо на виході
};

int runTests()
{
    std::vector<TestCase> cases = {
    { "10.10.2026 0", "10.10.2026" },
    { "12.10.2026 10", "26.10.2026" },
    { "10.10.2026 -10", "28.09.2026" },
    { "", "ПОМИЛКА" },
    { "10.11.2026 0,5", "11.11.2026" },
    { "10102026 10", "ПОМИЛКА" }
    };
    int passed = 0;
    for (const TestCase& c : cases)
    {
        std::string actual = process(c.input);
        bool ok = (actual == c.expected);
        if (ok) passed++;
        std::cout << (ok ? "ЗБІГ " : "ПОМИЛКА ")
            << "вхід «" << c.input
            << "» очікується «" << c.expected
            << "» фактично «" << actual << "»" << std::endl;
    }
    std::cout << "Пройшло " << passed << " з " << cases.size()
        << std::endl;
    return static_cast<int>(cases.size()) - passed;
}

int main(int argc, char* argv[])
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    if (argc > 1 && std::string(argv[1]) == "--test")
        return runTests();
    // звичайна робота програми
    return process();
}