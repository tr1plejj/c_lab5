#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "file_tasks.h"

namespace lab5 {
namespace {

namespace fs = std::filesystem;

std::optional<int> ReadInt(std::string_view prompt, int minimum, int maximum,
                           int step = 1) {
  std::string line;
  while (std::cout << prompt && std::getline(std::cin, line)) {
    std::istringstream input(line);
    int number = 0;
    if (input >> number && (input >> std::ws).eof() && number >= minimum &&
        number <= maximum && number % step == 0) {
      return number;
    }
    std::cout << "Введите одно " << (step == 2 ? "чётное " : "")
              << "целое число от " << minimum << " до " << maximum << ".\n";
  }
  return std::nullopt;
}

std::optional<int> ReadMass(std::string_view prompt, int minimum_grams) {
  std::string line;
  while (std::cout << prompt && std::getline(std::cin, line)) {
    std::istringstream input(line);
    std::string mass_text;
    if (input >> mass_text && (input >> std::ws).eof() &&
        mass_text.find_first_not_of("0123456789.,") == std::string::npos) {
      const auto separator = mass_text.find_first_of(".,");
      if (separator == std::string::npos || mass_text.size() - separator <= 4) {
        std::replace(mass_text.begin(), mass_text.end(), ',', '.');
        std::istringstream decimal(mass_text);
        double kilograms = 0.0;
        if (decimal >> kilograms && decimal.eof() &&
            kilograms <= kMaxMassGrams / kGramsPerKilogram) {
          const int grams =
              static_cast<int>(std::lround(kilograms * kGramsPerKilogram));
          if (grams >= minimum_grams) {
            return grams;
          }
        }
      }
    }
    std::cout << "Введите массу от "
              << (minimum_grams == 0 ? "0" : "0,001")
              << " до 1000 кг с точностью до грамма.\n";
  }
  return std::nullopt;
}

bool ReadLuggageName(LuggageItem& item) {
  std::string name;
  while (std::cout << "Название: " && std::getline(std::cin, name)) {
    if (name.size() < sizeof(item.name) &&
        name.find_first_not_of(" \t\r\f\v") != std::string::npos &&
        name.find('\0') == std::string::npos) {
      name.copy(item.name, name.size());
      return true;
    }
    std::cout << "Введите непустое название длиной до "
              << sizeof(item.name) - 1 << " байта в UTF-8.\n";
  }
  return false;
}

std::optional<fs::path> MakeRunDirectory() {
  constexpr int kMaxRunDirectories = 10000;
  for (int number = 1; number <= kMaxRunDirectories; ++number) {
    const fs::path directory = "lab5-run-" + std::to_string(number);
    std::error_code error;
    if (fs::create_directory(directory, error)) {
      return directory;
    }
    if (error && error != std::errc::file_exists) {
      std::cerr << "Не удалось создать каталог: " << error.message() << '\n';
      return std::nullopt;
    }
  }
  std::cerr << "Не удалось подобрать имя каталога для файлов.\n";
  return std::nullopt;
}

bool RunTask1(const fs::path& directory) {
  const auto count = ReadInt("Сколько чисел записать? ", 1, kMaxNumberCount);
  if (!count) {
    return false;
  }
  const fs::path source = directory / "task1_input.bin";
  const fs::path destination = directory / "task1_even.bin";
  const auto numbers = FileTasks::FillBinaryNumbers(source, *count);
  if (!numbers) {
    return false;
  }
  const auto evens = FileTasks::CopyEvenNumbers(source, destination);
  if (!evens) {
    return false;
  }
  std::cout << "Сгенерированные числа:";
  for (int number : *numbers) {
    std::cout << ' ' << number;
  }
  std::cout << "\nЧётные числа:";
  for (int number : *evens) {
    std::cout << ' ' << number;
  }
  if (evens->empty()) {
    std::cout << " нет";
  }
  std::cout << "\nИсходный файл: " << source.string()
            << "\nРезультат: " << destination.string() << '\n';
  return true;
}

bool RunTask2(const fs::path& directory) {
  const auto count = ReadInt("Сколько чисел записать? ", 1, kMaxNumberCount);
  if (!count) {
    return false;
  }
  const auto size = ReadInt("Размер матрицы n: ", 1, kMaxMatrixSize);
  if (!size) {
    return false;
  }
  const fs::path source = directory / "task2_input.bin";
  if (!FileTasks::FillBinaryNumbers(source, *count)) {
    return false;
  }
  const auto matrix = FileTasks::SwapRowExtrema(source, *size);
  if (!matrix) {
    return false;
  }
  std::cout << "Матрица после перестановки:\n";
  for (int i = 0; i < *size * *size; ++i) {
    std::cout << (*matrix)[i] << ((i + 1) % *size == 0 ? '\n' : ' ');
  }
  std::cout << "Исходный файл: " << source.string() << '\n';
  return true;
}

bool RunTask3(const fs::path& directory) {
  const auto count = ReadInt("Число пассажиров: ", 1, kMaxPassengers);
  if (!count) {
    return false;
  }
  std::vector<std::vector<LuggageItem>> luggage(*count);
  for (int i = 0; i < *count; ++i) {
    std::cout << "Пассажир " << i + 1 << '\n';
    const auto item_count =
        ReadInt("Число единиц багажа: ", 1, kMaxItemsPerPassenger);
    if (!item_count) {
      return false;
    }
    luggage[i].resize(*item_count);
    for (LuggageItem& item : luggage[i]) {
      if (!ReadLuggageName(item)) {
        return false;
      }
      const auto mass = ReadMass("Масса (кг): ", 1);
      if (!mass) {
        return false;
      }
      item.mass_grams = *mass;
    }
  }
  const auto tolerance = ReadMass("Допустимое отклонение m (кг): ", 0);
  if (!tolerance) {
    return false;
  }

  const fs::path source = directory / "task3_luggage.bin";
  if (!FileTasks::FillLuggageFile(source, luggage)) {
    return false;
  }
  const auto result = FileTasks::FindLuggageByAverage(source, *tolerance);
  if (!result) {
    return false;
  }
  std::cout << std::fixed << std::setprecision(3)
            << "Общая средняя масса: " << result->overall_average_kg
            << " кг\n";
  if (result->matches.empty()) {
    std::cout << "Подходящего багажа нет.\n";
  }
  for (const PassengerAverage& match : result->matches) {
    std::cout << "Пассажир " << match.passenger_number << " ("
              << match.average_kg << " кг в среднем):";
    for (const std::string& name : match.item_names) {
      std::cout << " [" << name << ']';
    }
    std::cout << '\n';
  }
  std::cout << "Исходный файл: " << source.string() << '\n';
  return true;
}

bool RunTask4(const fs::path& directory) {
  const auto count =
      ReadInt("Сколько чисел записать (чётное число)? ", 2, kMaxNumberCount, 2);
  if (!count) {
    return false;
  }
  const fs::path source = directory / "task4_input.txt";
  if (!FileTasks::FillTextNumbers(source, *count, 1)) {
    return false;
  }
  const auto difference = FileTasks::DifferenceOfHalfSums(source);
  if (!difference) {
    return false;
  }
  std::cout << "Разность сумм половин: " << *difference
            << "\nИсходный файл: " << source.string() << '\n';
  return true;
}

bool RunTask5(const fs::path& directory) {
  const auto count = ReadInt("Сколько чисел записать? ", 2, kMaxNumberCount);
  if (!count) {
    return false;
  }
  const auto per_line = ReadInt("Чисел в строке: ", 2, *count);
  if (!per_line) {
    return false;
  }
  const fs::path source = directory / "task5_input.txt";
  if (!FileTasks::FillTextNumbers(source, *count, *per_line)) {
    return false;
  }
  const auto sum = FileTasks::SumTextNumbers(source);
  if (!sum) {
    return false;
  }
  std::cout << "Сумма чисел: " << *sum << "\nИсходный файл: " << source.string()
            << '\n';
  return true;
}

bool RunTask6(const fs::path& directory) {
  const auto count = ReadInt("Сколько строк записать? ", 1, kMaxNumberCount);
  if (!count) {
    return false;
  }
  std::vector<std::string> lines(*count);
  for (int i = 0; i < *count; ++i) {
    std::cout << "Строка " << i + 1 << ": ";
    if (!std::getline(std::cin, lines[i])) {
      return false;
    }
  }

  const fs::path source = directory / "task6_input.txt";
  const fs::path destination = directory / "task6_extreme.txt";
  if (!FileTasks::WriteTextLines(source, lines)) {
    return false;
  }
  const auto extremes = FileTasks::CopyExtremeLines(source, destination);
  if (!extremes) {
    return false;
  }
  std::cout << "Короткая строка: [" << extremes->shortest << "]\n"
            << "Длинная строка: [" << extremes->longest << "]\n"
            << "Исходный файл: " << source.string()
            << "\nРезультат: " << destination.string() << '\n';
  return true;
}

constexpr std::string_view kMenu = R"(
Лабораторная работа №5
1. Бинарный файл: скопировать чётные числа
2. Бинарный файл: поменять минимум и максимум в каждой строке
3. Бинарный файл: найти багаж по средней массе
4. Текстовый файл: вычислить разность сумм половин
5. Текстовый файл: вычислить сумму чисел
6. Текстовый файл: скопировать самую короткую и самую длинную строки
0. Выход
)";

}  // namespace
}  // namespace lab5

int main() {
  using Task = bool (*)(const std::filesystem::path&);
  constexpr Task kTasks[] = {lab5::RunTask1, lab5::RunTask2, lab5::RunTask3,
                             lab5::RunTask4, lab5::RunTask5, lab5::RunTask6};
  std::optional<std::filesystem::path> directory;
  while (true) {
    std::cout << lab5::kMenu;
    const auto choice = lab5::ReadInt("Выберите задание: ", 0, 6);
    if (!choice || *choice == 0) {
      return 0;
    }
    if (!directory) {
      directory = lab5::MakeRunDirectory();
      if (!directory) {
        return 1;
      }
    }
    if (!kTasks[*choice - 1](*directory)) {
      if (!std::cin) {
        return 0;
      }
      std::cerr << "Не удалось обработать файлы задания.\n";
    }
  }
}
