#ifndef SHADOWKEY_MODEL_H_
#define SHADOWKEY_MODEL_H_
namespace shadowkey_gui {
struct Rect { int x, y, width, height; };
struct Layout {
  Rect up, down, left, right, center, exit;
  int width;
  int height;
};
constexpr Layout MakeLayout(int width, int height) {
  const int cx = width / 2, cy = height / 2;
  const int arm = 42, thick = 28, gap = 5;
  const int margin = 12;
  const int button_height = height / 7;
  return {
    {cx-thick/2, cy-arm-gap, thick, arm},
    {cx-thick/2, cy+gap, thick, arm},
    {cx-arm-gap, cy-thick/2, arm, thick},
    {cx+gap, cy-thick/2, arm, thick},
    {cx-thick/2, cy-thick/2, thick, thick},
    {margin, height-button_height-margin, width-2*margin, button_height},
    width, height
  };
}
class Model {
 public:
  constexpr bool running() const { return running_; }
  constexpr void PressUp() { up_ = !up_; }
  constexpr void PressDown() { down_ = !down_; }
  constexpr void PressLeft() { left_ = !left_; }
  constexpr void PressRight() { right_ = !right_; }
  constexpr void Activate() { center_ = !center_; }
  constexpr bool up() const { return up_; }
  constexpr bool down() const { return down_; }
  constexpr bool left() const { return left_; }
  constexpr bool right() const { return right_; }
  constexpr bool center() const { return center_; }
  constexpr void SetEglResult(bool ok) { egl_tested_ = true; egl_ok_ = ok; }
  constexpr bool egl_tested() const { return egl_tested_; }
  constexpr bool egl_ok() const { return egl_ok_; }
  constexpr void Exit() { running_ = false; }
 private:
  bool running_ = true;
  bool up_ = false, down_ = false, left_ = false, right_ = false, center_ = false;
  bool egl_tested_ = false, egl_ok_ = false;
};
}
#endif
