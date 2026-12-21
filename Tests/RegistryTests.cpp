#include "Core/EngineConfig.h"
#include "ProjectRegistry.h"
#include "TestSupport.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

// El registro repite el menú base, ocho botones y Bounce interno.
int main() {
  if (std::getenv("AE_TEST_FORCE_FAIL")) {
    EXPECT_TRUE(false); // la prueba negativa comprueba que un fallo se ve
  }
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
  EXPECT_TRUE(gConfig.configuredGames == 0); // sin catálogo manual, el menú sale de los descriptores
  EXPECT_TRUE(gConfig.issues.empty()); // el Content/Config.json del run es válido
  EXPECT_TRUE(gConfig.windowTitle == "Awesome Engine");

  // Nueve escenas por ID, Bounce incluida aunque no tenga botón.
  const auto &ids = GeneratedProjects::PROJECT_IDS;
  EXPECT_TRUE(ids.size() == 9);
  EXPECT_TRUE(std::ranges::find(ids, "Bounce") != ids.end());
  EXPECT_TRUE(std::ranges::find(names, "Bounce") == names.end());

  // Las demos no declaran catálogos de personajes.
  EXPECT_TRUE(GeneratedProjects::CatalogReferences().empty());
  return TestSupport::Result();
}
