// Las demos leen la entrada solo por el motor.
#include "TestSupport.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace {
  namespace fs = std::filesystem;

  // Lecturas directas de dispositivos en SFML 3, los eventos valen.
  constexpr std::array<std::string_view, 12> DIRECT = {
      "sf::Joystick::isConnected",  "sf::Joystick::getAxisPosition", "sf::Joystick::isButtonPressed", "sf::Joystick::hasAxis",
      "sf::Joystick::getButtonCount", "sf::Joystick::getIdentification", "sf::Joystick::update",       "sf::Keyboard::isKeyPressed",
      "sf::Mouse::isButtonPressed", "sf::Mouse::getPosition",        "sf::Mouse::setPosition",        "sf::Touch::"};

  // Primera lectura directa del texto, o vacío.
  std::string_view FirstDirect(std::string_view text) {
    for (const std::string_view call : DIRECT) {
      if (text.find(call) != std::string_view::npos) {
        return call;
      }
    }
    return {};
  }

  std::string Read(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream bytes;
    bytes << file.rdbuf();
    return bytes.str();
  }
} // namespace

int main() {
  if (std::getenv("AE_TEST_FORCE_FAIL")) {
    EXPECT_TRUE(false); // la prueba negativa comprueba que un fallo se ve
  }
  // Detecta lecturas directas y acepta las del motor.
  EXPECT_TRUE(FirstDirect("axis = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::X) / 100.f;") == "sf::Joystick::getAxisPosition");
  EXPECT_TRUE(FirstDirect("float axis = ctx.input.GamepadAxis(pad, sf::Joystick::Axis::X);").empty());

  // Ninguna demo lee un dispositivo sin pasar por el motor.
  int files = 0;
  for (const fs::directory_entry &entry : fs::recursive_directory_iterator(fs::path(DEMOS_SOURCE_DIR) / "Games")) {
    const fs::path &path = entry.path();
    if (!entry.is_regular_file() || (path.extension() != ".cpp" && path.extension() != ".h")) {
      continue;
    }
    ++files;
    const std::string text = Read(path);
    const std::string_view call = FirstDirect(text);
    if (!call.empty()) {
      std::printf("  %s reads %.*s\n", path.generic_string().c_str(), static_cast<int>(call.size()), call.data());
    }
    EXPECT_TRUE(call.empty());
  }
  // Al menos cabecera y fuente de las nueve demos.
  EXPECT_TRUE(files >= 18);
  return TestSupport::Result();
}
