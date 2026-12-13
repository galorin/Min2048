// grid header file

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

enum class Direction : std::uint8_t {
  Up,
  Down,
  Left,
  Right,
};

enum class GameState : std::uint8_t {
  Playing,      // Valid moves left
  NoValidMoves, // No moves left, but undo available
  GameOver,     // no valid moves and no undo available
  GameWon,      // Hit 2048, game won.
};

struct Undo {
  std::vector<uint16_t> undo_grid_;
  uint32_t score_{0};
  uint32_t moves_{0};
};

class Grid {
private:
  int width_;
  int height_;
  std::vector<uint16_t> cells_;
  Undo undo_;

  uint32_t score_{0};
  uint32_t moves_{0};
  uint8_t undos_{0};
  uint16_t max_factor_{2};
  GameState state_{GameState::Playing};

  [[nodiscard]] constexpr auto index(int gridX, int gridY) const -> int {
    return (gridY * width_) + gridX;
  }
  std::mt19937 rng_{std::random_device{}()};
  auto spawn_tile() -> bool;
  [[nodiscard]] auto has_valid_moves() const -> bool;
  [[nodiscard]] auto shift(Direction dir) -> bool;
  auto slide_line(std::vector<uint16_t> line) -> std::vector<uint16_t>;

  // void addUndo();

public:
  Grid(const Grid &) = default;
  Grid(Grid &&) = default;
  auto operator=(const Grid &) -> Grid & = default;
  auto operator=(Grid &&) -> Grid & = default;
  Grid(int width, int height)
      : width_(width), height_(height), cells_(static_cast<size_t>(width * height), 0) {
    reset();
  }
  ~Grid() = default;
  void reset();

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

  [[nodiscard]] auto step(Direction dir) -> bool;

  [[nodiscard]] auto width() const -> int { return width_; }
  [[nodiscard]] auto height() const -> int { return height_; }
  [[nodiscard]] auto score() const noexcept -> uint32_t { return score_; }
  [[nodiscard]] auto finalscore() const noexcept -> uint32_t;
  [[nodiscard]] auto moves() const noexcept -> uint32_t { return moves_; }
  [[nodiscard]] auto state() const -> GameState;
  [[nodiscard]] auto undo_count() const -> uint16_t { return undos_; }
  [[nodiscard]] auto undo() -> bool;
};
