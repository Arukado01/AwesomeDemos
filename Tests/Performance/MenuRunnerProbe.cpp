// Sonda del menú y del Runner a 120 cuadros por segundo.
#include "Core/Engine.h"
#include "Core/EngineConfig.h"
#include "Scene/SceneUtils.h"
#include "TempWorkspace.h"

#include <SFML/System/Sleep.hpp>

#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "SceneCycles.h"
#include "Performance/PerfProbe.h"

namespace {
  namespace fs = std::filesystem;
  using PerfProbe::Clock;

  constexpr int WARMUP = 240; // dos segundos de calentamiento
  constexpr int MENU_FRAMES = 1200; // diez segundos de menú
  constexpr int RUNNER_FRAMES = 2400; // veinte segundos de carreras con fin y reinicio
  constexpr auto PERIOD = std::chrono::microseconds(8333); // un cuadro cada 1/120 s, como antes
  constexpr int SWEEP = 240; // cuadros del ratón simulado para recorrer el menú
  constexpr int JUMP_EVERY = 96; // cada cuánto salta el Runner, en cuadros
  constexpr int JUMP_HOLD = 12; // cuántos cuadros mantiene el salto

  // Teclado que solo pulsa el salto cuando la sonda lo pide.
  class Scripted final : public InputDevice {
  public:
    bool jump = false;

    bool KeyDown(sf::Keyboard::Scan key) const override { return jump && key == sf::Keyboard::Scan::W; }
    bool MouseDown(sf::Mouse::Button) const override { return false; }
    bool JoystickDown(unsigned int, unsigned int) const override { return false; }
    float JoystickAxis(unsigned int, sf::Joystick::Axis) const override { return 0.f; }
  };

  // Tiempos por cuadro y memoria privada por segundo de un escenario.
  struct Frames {
    std::vector<double> logic, compose, frame, memory;
  };

  // Un cuadro del bucle del motor medido por partes.
  template <class Drive>
  Frames Measure(Engine &engine, const char *name, int measured, std::FILE *csv, Drive &&drive) {
    Frames frames;
    auto next = Clock::now();
    for (int index = 0; index < WARMUP + measured; ++index) {
      const std::vector<sf::Event> events = drive(index);
      const auto t0 = Clock::now();
      engine.ProcessEvents(events);
      engine.Update();
      const auto t1 = Clock::now();
      engine.Compose();
      const auto t2 = Clock::now();
      glFinish(); // espera a la GPU para contar su tiempo
      const auto t3 = Clock::now();
      if (index >= WARMUP) {
        frames.logic.push_back(PerfProbe::Milli(t1 - t0));
        frames.compose.push_back(PerfProbe::Milli(t2 - t1));
        frames.frame.push_back(PerfProbe::Milli(t3 - t0));
        if ((index - WARMUP) % 120 == 0) {
          frames.memory.push_back(PerfProbe::Megabytes(PerfProbe::PrivateBytes()));
        }
        std::fprintf(csv, "%s,%d,%.4f,%.4f,%.4f\n", name, index - WARMUP, frames.logic.back(), frames.compose.back(), frames.frame.back());
      }
      // Cada cuadro empieza a su hora, a 120 por segundo.
      next += PERIOD;
      const auto now = Clock::now();
      if (next > now) {
        sf::sleep(sf::microseconds(static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::microseconds>(next - now).count())));
      } else {
        next = now;
      }
    }
    return frames;
  }

  void Report(PerfProbe::Trace &trace, const char *name, const Frames &frames) {
    trace.Add(name, "logica_ms", frames.logic);
    trace.Add(name, "composicion_ms", frames.compose);
    trace.Add(name, "cuadro_ms", frames.frame);
    trace.Add(name, "privada_mb", frames.memory);
    trace.Line("%-7s | events and logic p50 %.3f p95 %.3f max %.3f ms | compose p50 %.3f p95 %.3f max %.3f ms | frame p50 %.3f p95 %.3f max %.3f ms | private %.1f MB",
               name, PerfProbe::Percentile(frames.logic, 0.5), PerfProbe::Percentile(frames.logic, 0.95), PerfProbe::Highest(frames.logic),
               PerfProbe::Percentile(frames.compose, 0.5), PerfProbe::Percentile(frames.compose, 0.95), PerfProbe::Highest(frames.compose),
               PerfProbe::Percentile(frames.frame, 0.5), PerfProbe::Percentile(frames.frame, 0.95), PerfProbe::Highest(frames.frame), PerfProbe::Highest(frames.memory));
  }
} // namespace

int main(int argc, char **argv) {
  const fs::path run = fs::current_path(); // carpeta de ejecución, solo de lectura
  const fs::path out = fs::absolute(argc > 1 ? fs::path(argv[1]) : run);
  PerfProbe::Trace trace(out);
  std::FILE *csv = std::fopen((out / "probe-frames.csv").string().c_str(), "w");
  if (!trace.Ok() || !csv) {
    std::fprintf(stderr, "cannot write to %s\n", out.string().c_str());
    return 2;
  }
  std::fprintf(csv, "scenario,frame,logic_ms,compose_ms,frame_ms\n");
  // Abre aquí la fuente para poder borrar la copia temporal.
  (void)GetDefaultFont();
  int code = 0;
  {
    const TestSupport::TempWorkspace workspace("demos_menu_runner_probe");
    SceneCycles::CopyContent(run / "Content", workspace.Content()); // sin tocar el guardado de la carpeta de juego
    const SceneCycles::HiddenWindow hidden;
    if (hidden.Handle() == nullptr) {
      std::fprintf(stderr, "cannot create the hidden window\n");
      std::fclose(csv);
      return 2;
    }
    sf::RenderWindow window(hidden.Handle());
    SceneCycles::Host host(window);
    Engine engine(&host);
    EngineContext &ctx = engine.Context();
    ctx.audio.SetGlobalVolume(0.f); // en silencio desde antes del primer cuadro
    Scripted keyboard;
    const Input::GamepadPreferences preferences = ctx.input.GetGamepadPreferences();
    ctx.input = InputManager(keyboard); // la entrada real no llega a la escena
    ctx.input.SetGamepadPreferences(preferences);
    SceneCycles::Frames(engine, 3); // el primer cuadro entra en el menú
    const sf::Vector2u size = host.Size();
    trace.Line("menu and Runner probe: engine frames in a hidden %ux%u window composed into a texture, paced at 120 per second, silent; %d warm-up frames, "
               "%d measured in the menu and %d in the Runner; glFinish after each",
               size.x, size.y, WARMUP, MENU_FRAMES, RUNNER_FRAMES);
    if (ctx.scenes.CurrentScene() != "Menu") {
      std::fprintf(stderr, "the demos did not start in the menu but in '%s'\n", ctx.scenes.CurrentScene().c_str());
      code = 1;
    } else {
      // El ratón simulado baja por el centro sobre cada botón.
      const auto sweep = [size](int index) {
        const float y = static_cast<float>(index % SWEEP) / static_cast<float>(SWEEP) * static_cast<float>(size.y);
        return std::vector<sf::Event>{sf::Event(sf::Event::MouseMoved{{static_cast<int>(size.x / 2), static_cast<int>(y)}})};
      };
      Report(trace, "menu", Measure(engine, "menu", MENU_FRAMES, csv, sweep));
      // En el Runner salta a ratos y unas carreras terminan.
      const bool entered = ctx.scenes.ChangeScene("Runner");
      SceneCycles::Frames(engine, 3);
      const auto jumps = [&keyboard](int index) {
        keyboard.jump = index % JUMP_EVERY < JUMP_HOLD;
        return std::vector<sf::Event>{};
      };
      if (!entered || ctx.scenes.CurrentScene() != "Runner") {
        std::fprintf(stderr, "the Runner did not open (now in '%s')\n", ctx.scenes.CurrentScene().c_str());
        code = 1;
      } else {
        Report(trace, "runner", Measure(engine, "runner", RUNNER_FRAMES, csv, jumps));
      }
      keyboard.jump = false;
    }
    if (hidden.Shown()) {
      std::fprintf(stderr, "the hidden window was shown\n");
      code = 1;
    }
  }
  std::fclose(csv);
  return code;
}
