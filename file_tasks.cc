#include "file_tasks.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <istream>
#include <numeric>
#include <optional>
#include <ostream>
#include <random>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace lab5 {
namespace {

constexpr int kMinRandomNumber = -100;
constexpr int kMaxRandomNumber = 100;

struct LuggageTotals {
  std::int64_t mass_grams = 0;
  int item_count = 0;
  std::vector<std::string> item_names;
};

template <typename Record>
bool ReadRecord(std::istream& input, Record& record) {
  return static_cast<bool>(
      input.read(reinterpret_cast<char*>(&record), sizeof(record)));
}

template <typename Record>
void WriteRecord(std::ostream& output, const Record& record) {
  output.write(reinterpret_cast<const char*>(&record), sizeof(record));
}

std::optional<std::vector<int>> ReadBinaryNumbers(
    const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return std::nullopt;
  }
  std::vector<int> numbers;
  int number = 0;
  while (ReadRecord(input, number)) {
    numbers.push_back(number);
  }
  const bool read_ok = input.eof() && !input.bad() && input.gcount() == 0;
  input.clear();
  input.close();
  if (!read_ok || !input) {
    return std::nullopt;
  }
  return numbers;
}

std::optional<std::vector<int>> ReadTextNumbers(
    const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input) {
    return std::nullopt;
  }
  std::vector<int> numbers;
  while (input >> std::ws && !input.eof()) {
    int number = 0;
    if (!(input >> number) ||
        (!input.eof() && !std::isspace(input.peek()))) {
      input.close();
      return std::nullopt;
    }
    numbers.push_back(number);
  }
  const bool read_ok = input.eof() && !input.bad();
  input.clear();
  input.close();
  if (!read_ok || !input) {
    return std::nullopt;
  }
  return numbers;
}

bool SameFile(const std::filesystem::path& source,
              const std::filesystem::path& destination) {
  std::error_code error;
  return std::filesystem::equivalent(source, destination, error);
}

double AverageKg(const LuggageTotals& totals) {
  return static_cast<double>(totals.mass_grams) / totals.item_count /
         kGramsPerKilogram;
}

std::size_t LineLength(const std::string& line) {
  return std::count_if(line.begin(), line.end(), [](unsigned char byte) {
    return (byte & 0xC0) != 0x80;
  });
}

}  // namespace

std::optional<std::vector<int>> FileTasks::FillBinaryNumbers(
    const std::filesystem::path& path, int count) {
  std::ofstream output(path, std::ios::binary);
  if (!output) {
    return std::nullopt;
  }
  std::mt19937 generator{std::random_device{}()};
  std::uniform_int_distribution<int> distribution(kMinRandomNumber,
                                                   kMaxRandomNumber);
  std::vector<int> numbers;
  for (int i = 0; i < count; ++i) {
    const int number = distribution(generator);
    WriteRecord(output, number);
    numbers.push_back(number);
  }
  output.close();
  if (!output) {
    return std::nullopt;
  }
  return numbers;
}

bool FileTasks::FillTextNumbers(const std::filesystem::path& path, int count,
                                int numbers_per_line) {
  if (numbers_per_line < 1) {
    return false;
  }
  std::ofstream output(path);
  if (!output) {
    return false;
  }
  std::mt19937 generator{std::random_device{}()};
  std::uniform_int_distribution<int> distribution(kMinRandomNumber,
                                                   kMaxRandomNumber);
  for (int i = 0; i < count; ++i) {
    const int remaining = count - i - 1;
    const bool full_line = (i + 1) % numbers_per_line == 0;
    const bool single_number_left = numbers_per_line > 1 && remaining == 1;
    const bool end_of_line =
        remaining == 0 || (full_line && !single_number_left);
    output << distribution(generator) << (end_of_line ? '\n' : ' ');
  }
  output.close();
  return static_cast<bool>(output);
}

std::optional<std::vector<int>> FileTasks::CopyEvenNumbers(
    const std::filesystem::path& source,
    const std::filesystem::path& destination) {
  const auto numbers = ReadBinaryNumbers(source);
  if (!numbers || SameFile(source, destination)) {
    return std::nullopt;
  }
  std::ofstream output(destination, std::ios::binary);
  std::vector<int> evens;
  for (int number : *numbers) {
    if (number % 2 == 0) {
      WriteRecord(output, number);
      evens.push_back(number);
    }
  }
  output.close();
  if (!output) {
    return std::nullopt;
  }
  return evens;
}

std::optional<std::vector<int>> FileTasks::SwapRowExtrema(
    const std::filesystem::path& source, int size) {
  if (size < 1 || size > kMaxMatrixSize) {
    return std::nullopt;
  }
  auto matrix = ReadBinaryNumbers(source);
  if (!matrix) {
    return std::nullopt;
  }
  matrix->resize(size * size, 0);
  for (auto row = matrix->begin(); row != matrix->end(); row += size) {
    const auto minimum = std::min_element(row, row + size);
    const auto maximum = std::max_element(row, row + size);
    std::iter_swap(minimum, maximum);
  }
  return matrix;
}

bool FileTasks::FillLuggageFile(
    const std::filesystem::path& path,
    const std::vector<std::vector<LuggageItem>>& luggage) {
  std::ofstream output(path, std::ios::binary);
  const int passenger_count = static_cast<int>(luggage.size());
  WriteRecord(output, passenger_count);
  for (const auto& items : luggage) {
    const int item_count = static_cast<int>(items.size());
    WriteRecord(output, item_count);
    for (const LuggageItem& item : items) {
      WriteRecord(output, item);
    }
  }
  output.close();
  return static_cast<bool>(output);
}

std::optional<LuggageResult> FileTasks::FindLuggageByAverage(
    const std::filesystem::path& source, int tolerance_grams) {
  if (tolerance_grams < 0 || tolerance_grams > kMaxMassGrams) {
    return std::nullopt;
  }
  std::ifstream input(source, std::ios::binary);
  if (!input) {
    return std::nullopt;
  }
  int passenger_count = 0;
  if (!ReadRecord(input, passenger_count) || passenger_count < 1 ||
      passenger_count > kMaxPassengers) {
    input.close();
    return std::nullopt;
  }

  std::vector<LuggageTotals> passengers(passenger_count);
  LuggageTotals overall;
  for (LuggageTotals& passenger : passengers) {
    if (!ReadRecord(input, passenger.item_count) || passenger.item_count < 1 ||
        passenger.item_count > kMaxItemsPerPassenger) {
      input.close();
      return std::nullopt;
    }
    for (int i = 0; i < passenger.item_count; ++i) {
      LuggageItem item;
      if (!ReadRecord(input, item) || item.mass_grams < 1 ||
          item.mass_grams > kMaxMassGrams) {
        input.close();
        return std::nullopt;
      }
      const char* const name_end = item.name + sizeof(item.name);
      const char* const name = item.name;
      const char* const terminator = std::find(name, name_end, '\0');
      if (terminator == name_end) {
        input.close();
        return std::nullopt;
      }
      passenger.item_names.emplace_back(name, terminator);
      passenger.mass_grams += item.mass_grams;
    }
    overall.mass_grams += passenger.mass_grams;
    overall.item_count += passenger.item_count;
  }
  const bool read_ok = input.peek() == std::char_traits<char>::eof() &&
                       !input.bad();
  input.clear();
  input.close();
  if (!read_ok || !input) {
    return std::nullopt;
  }

  LuggageResult result{AverageKg(overall), {}};
  for (int i = 0; i < passenger_count; ++i) {
    LuggageTotals& passenger = passengers[i];
    const std::int64_t difference = std::abs(
        passenger.mass_grams * overall.item_count -
        overall.mass_grams * passenger.item_count);
    const std::int64_t limit = static_cast<std::int64_t>(tolerance_grams) *
                              passenger.item_count * overall.item_count;
    if (difference <= limit) {
      result.matches.push_back(
          {i + 1, AverageKg(passenger), std::move(passenger.item_names)});
    }
  }
  return result;
}

std::optional<std::int64_t> FileTasks::DifferenceOfHalfSums(
    const std::filesystem::path& source) {
  const auto numbers = ReadTextNumbers(source);
  if (!numbers || numbers->empty() || numbers->size() % 2 != 0) {
    return std::nullopt;
  }
  const auto middle = numbers->begin() + numbers->size() / 2;
  const auto first_sum =
      std::accumulate(numbers->begin(), middle, std::int64_t{0});
  const auto second_sum =
      std::accumulate(middle, numbers->end(), std::int64_t{0});
  return first_sum - second_sum;
}

std::optional<std::int64_t> FileTasks::SumTextNumbers(
    const std::filesystem::path& source) {
  const auto numbers = ReadTextNumbers(source);
  if (!numbers) {
    return std::nullopt;
  }
  return std::accumulate(numbers->begin(), numbers->end(), std::int64_t{0});
}

bool FileTasks::WriteTextLines(const std::filesystem::path& path,
                               const std::vector<std::string>& lines) {
  std::ofstream output(path);
  for (const std::string& line : lines) {
    output << line << '\n';
  }
  output.close();
  return static_cast<bool>(output);
}

std::optional<ExtremeLines> FileTasks::CopyExtremeLines(
    const std::filesystem::path& source,
    const std::filesystem::path& destination) {
  if (SameFile(source, destination)) {
    return std::nullopt;
  }
  std::ifstream input(source);
  if (!input) {
    return std::nullopt;
  }
  std::string line;
  if (!std::getline(input, line)) {
    input.close();
    return std::nullopt;
  }
  ExtremeLines lines{line, line};
  std::size_t min_length = LineLength(line);
  std::size_t max_length = min_length;
  while (std::getline(input, line)) {
    const std::size_t length = LineLength(line);
    if (length < min_length) {
      lines.shortest = line;
      min_length = length;
    }
    if (length > max_length) {
      lines.longest = line;
      max_length = length;
    }
  }
  const bool read_ok = input.eof() && !input.bad();
  input.clear();
  input.close();
  if (!read_ok || !input ||
      !WriteTextLines(destination, {lines.shortest, lines.longest})) {
    return std::nullopt;
  }
  return lines;
}

}  // namespace lab5
