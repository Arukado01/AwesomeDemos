// Veinte ciclos de menú a juego sin crecer ni tocar récords.
#include "Core/Engine.h"
#include "Core/EngineConfig.h"
#include "ProjectRegistry.h"
#include "Scene/SceneUtils.h"
#include "TempWorkspace.h"
#include "TestSupport.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "SceneCycles.h"

namespace {
  namespace fs = std::filesystem;
  using Json = nlohmann::json;

  constexpr int CYCLES = 20;
  const sf::Time WAIT = sf::milliseconds(8); // pausa entre frames, como en una partida corta

  // Récords de la copia que ninguna partida de prueba alcanza.
  const Json RECORDS = {
      {"Bounce:High Score", 4321}, {"Breakout:High Score", 8765}, {"Clicker:Best Time", 1.25}, {"Runner:High Distance", 9876}, {"Tetris:High Score", 5432}};

  Json ReadJson(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    return file ? Json::parse(file, nullptr, false) : Json();
  }

  // Pulsa lo necesario para empezar, como Enter en Pong.
  void Begin(Engine &engine, const std::string &game) {
    if (game == "Pong") {
      SceneCycles::Key(engine, sf::Keyboard::Key::Enter, sf::Keyboard::Scan::Enter);
    }
  }

  // Un ciclo como el de un jugador, del menú al menú.
  bool Cycle(Engine &engine, SceneCycles::Host &host, const std::string &game) {
    using namespace SceneCycles;
    EngineContext &ctx = engine.Context();
    if (ctx.scenes.CurrentScene() != "Menu") {
      return false;
    }
    // Entrar como el botón del menú, y su música suena.
    const bool asked = ctx.scenes.ChangeScene(game);
    Frames(engine, 2, WAIT);
    Begin(engine, game);
    Frames(engine, 3, WAIT);
    const bool entered = asked && ctx.scenes.CurrentScene() == game && !ctx.time.IsPaused() && ctx.audio.Stats().playing > 0;
    // Reiniciar con R vuelve a empezar el mismo juego.
    Key(engine, sf::Keyboard::Key::R, sf::Keyboard::Scan::R);
    Frames(engine, 2, WAIT);
    Begin(engine, game);
    Frames(engine, 3, WAIT);
    const bool restarted = ctx.scenes.CurrentScene() == game && !ctx.time.IsPaused() && ctx.audio.Stats().playing > 0;
    // Sin foco se paran reloj y música, y al volver siguen.
    Focus(engine, host, false);
    const sf::Time stopped = ctx.time.GetGameTime();
    Frames(engine, 3, WAIT);
    const bool unfocused = ctx.time.IsPaused() && ctx.time.GetGameTime() == stopped && ctx.audio.Stats().playing == 0;
    Focus(engine, host, true);
    Frames(engine, 3, WAIT);
    const bool focused = ctx.scenes.CurrentScene() == game && !ctx.time.IsPaused() && ctx.time.GetGameTime() > stopped && ctx.audio.Stats().playing > 0;
    // La pausa con Esc para el reloj y la música.
    Key(engine, sf::Keyboard::Key::Escape, sf::Keyboard::Scan::Escape);
    Frames(engine, 2, WAIT);
    const bool paused = engine.IsPauseMenuOpen() && ctx.time.IsPaused() && ctx.audio.Stats().playing == 0;
    // El botón «Menu» vuelve al menú y el juego calla.
    Click(engine, PauseButton(engine, host, OverlaySelection::Menu));
    Frames(engine, 3, WAIT);
    const bool back = ctx.scenes.CurrentScene() == "Menu" && !engine.IsPauseMenuOpen() && ctx.audio.Stats().playing == 0;
    if (!(entered && restarted && unfocused && focused && paused && back)) {
      std::printf("  %s: entered %d, restarted %d, unfocused %d, focused %d, paused %d, back %d (now in '%s')\n", game.c_str(), entered, restarted, unfocused, focused, paused,
                  back, ctx.scenes.CurrentScene().c_str());
    }
    return entered && restarted && unfocused && focused && paused && back;
  }
} // namespace

int main() {
  if (std::getenv("AE_TEST_FORCE_FAIL")) {
    EXPECT_TRUE(false); // la prueba negativa comprueba que un fallo se ve
  }
  // Los ocho botones en orden y luego la escena sin botón.
  std::vector<std::string> games;
  for (const GameEntry &game : gConfig.games) {
    games.push_back(game.name);
  }
  EXPECT_TRUE(games.size() == 8);
  for (const std::string_view id : GeneratedProjects::PROJECT_IDS) {
    if (std::ranges::find(games, std::string(id)) == games.end()) {
      games.emplace_back(id);
    }
  }
  EXPECT_TRUE(games.size() == 9 && games.back() == "Bounce");

  const fs::path run = fs::current_path(); // carpeta de ejecución, solo de lectura
  // Abre aquí la fuente para poder borrar la copia temporal.
  (void)GetDefaultFont();
  const TestSupport::TempWorkspace workspace("demos_cycles");
  SceneCycles::CopyContent(run / "Content", workspace.Content());
  std::ofstream(workspace.Content() / "Save.json", std::ios::binary) << RECORDS.dump(4);
  const SceneCycles::HiddenWindow hidden;
  EXPECT_TRUE(hidden.Handle() != nullptr);
  if (hidden.Handle() == nullptr) {
    return TestSupport::Result();
  }
  {
    sf::RenderWindow window(hidden.Handle());
    SceneCycles::Host host(window);
    Engine engine(&host);
    EngineContext &ctx = engine.Context();
    ctx.audio.SetGlobalVolume(0.f); // en silencio desde antes del primer frame
    SceneCycles::UseQuietInput(engine);
    SceneCycles::Frames(engine, 3, WAIT); // el primer frame entra en el menú
    EXPECT_TRUE(ctx.scenes.CurrentScene() == "Menu" && ctx.save.Values() == RECORDS);
    {
      const SceneCycles::Probe probe(engine, window, host);
      // Una vuelta previa llena la caché de recursos.
      int failed = 0;
      for (const std::string &game : games) {
        failed += Cycle(engine, host, game) ? 0 : 1;
      }
      std::vector<SceneCycles::Sample> samples;
      for (int cycle = 0; cycle < CYCLES; ++cycle) {
        failed += Cycle(engine, host, games[static_cast<std::size_t>(cycle) % games.size()]) ? 0 : 1;
        samples.push_back(probe.Measure());
      }
      EXPECT_TRUE(failed == 0);
      std::printf("first: %s\n", SceneCycles::Describe(samples.front()).c_str());
      std::printf("last:  %s\n", SceneCycles::Describe(samples.back()).c_str());
      std::printf("private KB after each cycle: %s\n", SceneCycles::PrivateSeries(samples).c_str());
      const std::vector<std::string> problems = SceneCycles::Problems(samples);
      for (const std::string &problem : problems) {
        std::printf("  %s\n", problem.c_str());
      }
      EXPECT_TRUE(problems.empty());
      // De vuelta al menú no queda nada del juego.
      const SceneCycles::Sample &last = samples.back();
      EXPECT_TRUE(last.audioGroups == games.size() && last.audioPlaying == 0 && last.particles == 0 && last.animations == 0);
      EXPECT_TRUE(!last.captured && !last.confined && !last.pauseOpen && !last.timePaused && !last.inputPaused);
      EXPECT_TRUE(last.policy == ScenePolicy() && last.render == RenderPolicy() && last.cursorVisible && last.cursorSpeed == gConfig.cursorSpeed);
    }
    // Récords intactos y nada pendiente de guardar.
    EXPECT_TRUE(ctx.save.Values() == RECORDS && !ctx.save.HasPendingChanges());
  }
  // Al cerrar, la copia guarda los mismos récords y nada más.
  EXPECT_TRUE(ReadJson(workspace.Content() / "Save.json") == RECORDS);
  EXPECT_FALSE(hidden.Shown());
  return TestSupport::Result();
}
