#ifndef LAB5_FILE_TASKS_H_
#define LAB5_FILE_TASKS_H_

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace lab5 {

inline constexpr int kMaxNumberCount = 10000;
inline constexpr int kMaxMatrixSize = 100;
inline constexpr int kMaxPassengers = 100;
inline constexpr int kMaxItemsPerPassenger = 20;
inline constexpr int kMaxMassGrams = 1000000;
inline constexpr int kGramsPerKilogram = 1000;
inline constexpr int kLuggageNameSize = 64;

struct LuggageItem {
  char name[kLuggageNameSize] = {};
  int mass_grams = 0;
};

struct PassengerAverage {
  int passenger_number;
  double average_kg;
  std::vector<std::string> item_names;
};

struct LuggageResult {
  double overall_average_kg;
  std::vector<PassengerAverage> matches;
};

struct ExtremeLines {
  std::string shortest;
  std::string longest;
};

// Operates on the source and result files for all six tasks.
class FileTasks {
 public:
  static bool FillBinaryNumbers(const std::filesystem::path& path, int count);
  static bool FillTextNumbers(const std::filesystem::path& path, int count,
                              int numbers_per_line);

  static std::optional<std::vector<int>> CopyEvenNumbers(
      const std::filesystem::path& source,
      const std::filesystem::path& destination);
  static std::optional<std::vector<int>> SwapRowExtrema(
      const std::filesystem::path& source, int size);

  static bool FillLuggageFile(
      const std::filesystem::path& path,
      const std::vector<std::vector<LuggageItem>>& luggage);
  static std::optional<LuggageResult> FindLuggageByAverage(
      const std::filesystem::path& source, int tolerance_grams);

  static std::optional<std::int64_t> DifferenceOfHalfSums(
      const std::filesystem::path& source);
  static std::optional<std::int64_t> SumTextNumbers(
      const std::filesystem::path& source);

  static bool WriteTextLines(const std::filesystem::path& path,
                             const std::vector<std::string>& lines);
  static std::optional<ExtremeLines> CopyExtremeLines(
      const std::filesystem::path& source,
      const std::filesystem::path& destination);
};

}  // namespace lab5

#endif  // LAB5_FILE_TASKS_H_
