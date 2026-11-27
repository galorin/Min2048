// #include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
// #include <string>
#include <print>
// #include <utility>
// #include <algorithm>
#include <random>
#include <ranges>
#include <utility>
#include <vector>
// #include <cstdint>

using std::print;
using std::println;

enum class Direction : std::uint8_t {
  Up,
  Down,
  Left,
  Right,
};

enum class GameState : std::uint8_t {
  Playing,
  GameOver,
};

// struct SlideResult {
//   std::vector<uint16_t> line_;
//   uint32_t points_earned_{0};
// };

class Grid {
private:
  int width_;
  int height_;
  std::vector<uint16_t> cells_;
  std::vector<uint16_t> undo_;

  uint32_t score_{0};
  uint32_t moves_{0};
  GameState state_{GameState::Playing};

  [[nodiscard]] constexpr auto index(int gridX, int gridY) const -> int {
    return (gridY * width_) + gridX;
  }
  std::mt19937 rng_{std::random_device{}()};
  auto spawn_tile() -> bool;
  [[nodiscard]] auto has_valid_moves() const -> bool;
  [[nodiscard]] auto shift(Direction dir) -> bool;
  auto slide_line(std::vector<uint16_t> line) -> std::vector<uint16_t>;

public:
  Grid(const Grid &) = default;
  Grid(Grid &&) = default;
  auto operator=(const Grid &) -> Grid & = default;
  auto operator=(Grid &&) -> Grid & = default;
  Grid(int width, int height)
      : width_(width), height_(height), cells_(static_cast<size_t>(width * height), 0) {}
  ~Grid() = default;

  // C++23 multi-dimensional subscript: non-const for read/write
  auto operator[](int gridX, int gridY) -> uint16_t & {
    assert(gridX >= 0 && gridX < width_ && gridY >= 0 && gridY < height_);
    return cells_[index(gridX, gridY)];
  }

  // C++23 multi-dimensional subscript: const for read-only
  auto operator[](int gridX, int gridY) const -> uint16_t {
    assert(gridX >= 0 && gridX < width_ && gridY >= 0 && gridY < height_);
    return cells_[index(gridX, gridY)];
  }

  auto step(Direction dir) -> bool;

  [[nodiscard]] auto width() const -> int { return width_; }
  [[nodiscard]] auto height() const -> int { return height_; }
  [[nodiscard]] auto score() const noexcept -> uint32_t { return score_; }
  [[nodiscard]] auto moves() const noexcept -> uint32_t { return moves_; }
  [[nodiscard]] auto state() const noexcept -> GameState { return state_; }
};

auto Grid::slide_line(std::vector<uint16_t> line) -> std::vector<uint16_t> {
  const auto original_size = line.size();

  std::erase_if(line, [](uint16_t val) -> bool { return val == 0; });

  for (size_t i = 0; i + 1 < line.size(); ++i) {
    if (line[i] == line[i + 1]) {
      line[i] *= 2;
      score_ += line[i]; // e.g. two 4s merge into 8 -> +8 points
      line[i + 1] = 0;
      ++i;
    }
  }

  std::erase_if(line, [](uint16_t val) -> bool { return val == 0; });
  line.resize(original_size, 0);

  return line;
}

auto Grid::has_valid_moves() const -> bool {
  for (int grid_y = 0; grid_y < height_; ++grid_y) {
    for (int grid_x = 0; grid_x < width_; ++grid_x) {
      const uint16_t current = (*this)[grid_x, grid_y];
      if (current == 0) {
        return true;
      }
      if (grid_x + 1 < width_ && current == (*this)[grid_x + 1, grid_y]) {
        return true;
      }
      if (grid_y + 1 < height_ && current == (*this)[grid_x, grid_y + 1]) {
        return true;
      }
    }
  }
  return false;
}

auto Grid::spawn_tile() -> bool {
  std::vector<size_t> empty_cells;
  empty_cells.reserve(cells_.size());

  for (size_t idx = 0; idx < cells_.size(); ++idx) {
    if (cells_[idx] == 0) {
      empty_cells.push_back(idx);
    }
  }

  if (empty_cells.empty()) {
    return false;
  }

  std::uniform_int_distribution<size_t> index_dist(0, empty_cells.size() - 1);
  const size_t target = empty_cells[index_dist(rng_)];

  cells_[target] = 2;

  return true;
}

auto Grid::shift(Direction dir) -> bool {
  bool changed = false;

  const bool is_horizontal = (dir == Direction::Left || dir == Direction::Right);
  const int num_lines = is_horizontal ? height_ : width_;
  const int line_len = is_horizontal ? width_ : height_;

  // std::vector<uint16_t> line;
  // line.reserve(static_cast<size_t>(line_len));

  auto get_coords = [&](int line_idx, int step) -> std::pair<int, int> {
    switch (dir) {
    case Direction::Up:
      return {line_idx, step};
    case Direction::Down:
      return {line_idx, height_ - 1 - step};
    case Direction::Left:
      return {step, line_idx};
    case Direction::Right:
      return {width_ - 1 - step, line_idx};
    }
    std::unreachable();
  };

  for (int line : std::views::iota(0, num_lines)) {
    // 1. Extract via a lazy projected view
    auto line_view = std::views::iota(0, line_len) | std::views::transform([&](int step) {
                       auto [cell_x, cell_y] = get_coords(line, step);
                       return (*this)[cell_x, cell_y];
                     });

    // Materialize into vector (C++23 std::ranges::to)
    auto newline = std::ranges::to<std::vector<uint16_t>>(line_view);

    // 2. Slide
    auto result = slide_line(std::move(newline));

    // 3. Write back with zip
    for (auto [step, new_val] : std::views::zip(std::views::iota(0, line_len), result)) {
      auto [x_in, y_in] = get_coords(line, step);
      if ((*this)[x_in, y_in] != new_val) {
        (*this)[x_in, y_in] = new_val;
        changed = true;
      }
    }
  }
  return changed;
}

auto Grid::step(Direction dir) -> bool {
  if (state_ == GameState::GameOver) {
    return false;
  }

  if (!shift(dir)) {
    return false; // Invalid/no-op move doesn't increment moves_ or spawn
  }

  ++moves_;
  spawn_tile();

  if (!has_valid_moves()) {
    state_ = GameState::GameOver;
  }

  return true;
}

// Simple ANSI terminal renderer
void render(const Grid &grid) {
  // Clear screen and home cursor using std::print
  print("\033[2J\033[H");
  println("=== MIN2048 CLI ({}x{}) ===\n", grid.width(), grid.height());

  for (int grid_y = 0; grid_y < grid.height(); ++grid_y) {
    for (int grid_x = 0; grid_x < grid.width(); ++grid_x) {
      uint16_t val = grid[grid_x, grid_y];
      if (val == 0) {
        print("[    ]");

      } else {
        print("[{:4}]", val);
      }

      if (grid.width() - 1 == grid_x) {
        switch (grid_y) {
        case 0:
          grid.state() == GameState::Playing ? print(" Game On") : print("Game Over");
          continue;
        case 1:
          print(" Score: {}", grid.score());
          continue;
        case 2:
          print(" Moves: {}", grid.moves());
          continue;
        default:
          continue;
        }
      }
    }
    std::print("\n\n");
  }

  println("Controls: W (Up), A (Left), S (Down), D (Right), U (Undo), Q (Quit)");
  print("Action > ");
}

auto main() -> int {
  // doTests();
  //  Let's start with a classic 4x4 or a 3x5 rectangle to test the layout
  int width = 4;
  int height = 4;

  Grid board(width, height);

  // Seed a couple of initial 2s manually for testing view
  board[0, 0] = 2;
  board[3, 2] = 4;
  board[2, 0] = 2;

  char input = '\0';
  while (true) {
    render(board);
    std::cin >> input;

    if (input == 'q' || input == 'Q') {
      std::cout << "\nExiting...\n";
      break;
    }

    switch (input) {
    case 'w':
    case 'W':
      std::cout << "Moving Up...\n";
      if (board.step(Direction::Up)) {
        render(board);
      }
      break;
    case 'a':
    case 'A':
      std::cout << "Moving Left...\n";
      if (board.step(Direction::Left)) {
        render(board);
      }
      break;
    case 's':
    case 'S':
      std::cout << "Moving Down...\n";
      if (board.step(Direction::Down)) {
        render(board);
      }
      break;
    case 'd':
    case 'D':
      std::cout << "Moving Right...\n";
      if (board.step(Direction::Right)) {
        render(board);
      }
      break;
    case 'u':
    case 'U':
      std::cout << "Undoing...\n";
      break;
    default:
      std::cout << "Invalid input. Use W/A/S/D or Q.\n";
      break;
    }

    // Small pause so you can read feedback if needed
    // (Or just loop right back)
  }

  return 0;
}