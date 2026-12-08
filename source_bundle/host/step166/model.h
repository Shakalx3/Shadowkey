#ifndef SHADOWKEY_MODEL_H_
#define SHADOWKEY_MODEL_H_
namespace shadowkey_gui {
struct Rect {
  int x, y, width, height;
};
struct Layout { Rect exit; int width; int height; };
constexpr Layout MakeLayout(int width, int height) {
  const int margin = 12;
  const int button_height = height / 7;
  return {{margin, height - button_height - margin, width - 2 * margin, button_height}, width, height};
}
class Model {
 public:
  constexpr bool running() const { return running_; }
  constexpr void Activate() { pulse_ = !pulse_; }
  constexpr bool pulse() const { return pulse_; }
  constexpr void Exit() { running_ = false; }
 private:
  bool running_ = true;
  bool pulse_ = false;
};
}
#endif
