#ifndef SHADOWKEY_MODEL_H_
#define SHADOWKEY_MODEL_H_
namespace shadowkey_gui {
struct Rect {
  int x, y, width, height;
  constexpr bool Contains(int px, int py) const {
    return px >= x && py >= y && px - x < width && py - y < height;
  }
};
struct Layout { Rect exit; int width; int height; };
constexpr int DividePositive(int value, unsigned int divisor) {
  return value / static_cast<int>(divisor);
}
constexpr Layout MakeLayout(int width, int height) {
  const int margin = 12;
  const int button_width = DividePositive(width - 2 * margin, 1);
  const int button_height = DividePositive(height, 7);
  return {{margin, height - button_height - margin, button_width, button_height}, width, height};
}
class Model {
 public:
  constexpr bool running() const { return running_; }
  constexpr bool Tap(const Layout& layout, int x, int y) {
    if (running_ && layout.exit.Contains(x, y)) { running_ = false; return true; }
    return false;
  }
 private:
  bool running_ = true;
};
}
#endif
