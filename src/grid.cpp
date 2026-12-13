// grid cpp file

#include "../include/grid.hpp"
#include <algorithm>
#include <cstdint>
#include <functional>
#include <ranges>
#include <utility>

void Grid::reset() {
  std::ranges::fill(cells_, 0);
  score_ = 0;
  moves_ = 0;
  state_ = GameState::Playing;
  max_factor_ = 2;
  spawn_tile();
  spawn_tile();
  // addUndo();
}
/* void Grid::addUndo() {
  std::ranges::copy(cells_, std::back_inserter(undo_.undo_grid_));
  undo_.moves_ = moves_;
  undo_.score_ = score_;
} */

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

auto Grid::finalscore() const noexcept -> uint32_t {
  uint32_t score = std::ranges::fold_left(cells_.begin(), cells_.end(), 0, std::plus<uint32_t>());
  score -= std::ranges::max(cells_);
  score += score_;

  return score;
}

auto Grid::state() const -> GameState {

  if (undos_ == 0 && !has_valid_moves()) {
    return GameState::GameOver;
  }
  if (undos_ > 0 && !has_valid_moves()) {
    return GameState::NoValidMoves;
  }
  if (max_factor_ == 2048) {
    return GameState::GameWon;
  }

  return GameState::Playing;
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
  Undo tempundo;
  tempundo.undo_grid_ = cells_;
  tempundo.moves_ = moves_;
  tempundo.score_ = score_;
  // auto prev_grid = cells_;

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
        if (new_val > max_factor_) {
          max_factor_ = std::max(max_factor_, new_val);
          undos_++; // uncapped from 5, standard 2048 will only give 9 undos total
        }
      }
    }
  }
  if (changed) {
    undo_ = std::move(tempundo);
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

  moves_++;
  spawn_tile();

  return true;
}

auto Grid::undo() -> bool {
  bool to_return{false};
  if (0 < undos_) {
    if (undo_.undo_grid_ != cells_) {
      cells_ = undo_.undo_grid_;
      undos_--;
      score_ = undo_.score_;
      moves_ = undo_.moves_;
      to_return = true;
    }
  }
  return to_return;
}
