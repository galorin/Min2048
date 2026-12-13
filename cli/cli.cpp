#include "../include/grid.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <print>

using std::print;
using std::println;

// Simple ANSI terminal renderer
void render(const Grid &grid) {
  // Clear screen and home cursor using std::print
  print("\033[2J\033[H");
  println("=== MIN2048 CLI ({}x{}) ===\n", grid.width(), grid.height());
  // TODO:: If board size increases or max factor increases, calculate max undos.
  println("Undo count : {} / 9 max", grid.undo_count());
  if (grid.state() == GameState::GameOver || grid.state() == GameState::GameWon) {
    println("Board score : {}", grid.finalscore());
  }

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
          switch (grid.state()) {

          case GameState::Playing:
            print(" Game On");
            continue;
          case GameState::NoValidMoves:
            print(" Only undo");
            continue;
          case GameState::GameOver:
            print(" Game Over");
            continue;
          default:
            continue;
          }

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

  switch (grid.state()) {
  case GameState::Playing:
    println("Controls: W (Up), A (Left), S (Down), D (Right), U (Undo), Q (Quit)");
    print("Action > ");
    break;
  case GameState::NoValidMoves:
    println("Controls: U (Undo), Q (Quit)");
    print("Action > ");
    break;
  case GameState::GameOver:
    println("Controls: Q (Quit)");
    print("Action > ");
    break;
  default:
    break;
  }
}

void process_input(Grid &board, char &input) {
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
      if (board.step(Direction::Up)) {
        render(board);
      }
      break;
    case 'a':
    case 'A':
      if (board.step(Direction::Left)) {
        render(board);
      }
      break;
    case 's':
    case 'S':
      if (board.step(Direction::Down)) {
        render(board);
      }
      break;
    case 'd':
    case 'D':
      if (board.step(Direction::Right)) {
        render(board);
      }
      break;
    case 'u':
    case 'U':
      if (board.undo()) {
        render(board);
      }
      break;
    default:
      break;
    }
  }
}
auto main() -> int {
  // doTests();
  //  Let's start with a classic 4x4 or a 3x5 rectangle to test the layout
  int width = 4;
  int height = 4;

  Grid board(width, height);

  char input = '\0';

  process_input(board, input);

  return 0;
}
