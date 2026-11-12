#include "Core/EngineConfig.h"
#include "ProjectRegistry.h"
#include "TestSupport.h"

#include <algorithm>
#include <string>
#include <vector>

// El registro de demos reproduce el menú de la línea base F2B: ocho botones en su orden y Bounce interno.
int main() {
  const std::vector<std::string> menu = {"Clicker", "MemoryCard", "TicTacToe", "MineSweeper",
                                         "Runner",  "Tetris",     "Pong",      "Breakout"};
  const std::vector<std::string> titles = {"Clicker", "Memory Card", "Tic-Tac-Toe", "Minesweeper",
                                           "Runner",  "Tetris",      "Pong",        "Breakout"};
  std::vector<std::string> names;
  std::vector<std::string> shown;
  for (const GameEntry &game : gConfig.games) {
    names.push_back(game.name);
    shown.push_back(game.title);
  }
  EXPECT_TRUE(names == menu);
  EXPECT_TRUE(shown == titles);
  EXPECT_TRUE(gConfig.configuredGames == 0); // sin catálogo manual: el menú sale de los descriptores
  EXPECT_TRUE(gConfig.issues.empty()); // el Content/Config.json del run es válido
  EXPECT_TRUE(gConfig.windowTitle == "Awesome Engine");

  // Nueve escenas registradas por su ID; Bounce está entre ellas aunque no tenga botón.
  const auto &ids = GeneratedProjects::PROJECT_IDS;
  EXPECT_TRUE(ids.size() == 9);
  EXPECT_TRUE(std::ranges::find(ids, "Bounce") != ids.end());
  EXPECT_TRUE(std::ranges::find(names, "Bounce") == names.end());

  // Las demos no declaran catálogos de personajes.
  EXPECT_TRUE(GeneratedProjects::CatalogReferences().empty());
  return TestSupport::Result();
}
