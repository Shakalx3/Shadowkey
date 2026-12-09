#ifndef SHADOWKEY_STEP182_MODEL_H_
#define SHADOWKEY_STEP182_MODEL_H_
namespace shadowkey_gui {
struct Rect {
    int x, y, width, height;
    Rect() : x(0), y(0), width(0), height(0) {}
    Rect(int ax, int ay, int aw, int ah)
        : x(ax), y(ay), width(aw), height(ah) {}
};
struct Layout {
    Rect up, down, left, right, center, exit;
    int width, height;
};
inline Layout MakeLayout(int width, int height) {
    const int cx=width/2, cy=height/2, arm=42, thick=28, gap=5, margin=12;
    const int button_height=height/7;
    Layout l;
    l.up=Rect(cx-thick/2,cy-arm-gap,thick,arm);
    l.down=Rect(cx-thick/2,cy+gap,thick,arm);
    l.left=Rect(cx-arm-gap,cy-thick/2,arm,thick);
    l.right=Rect(cx+gap,cy-thick/2,arm,thick);
    l.center=Rect(cx-thick/2,cy-thick/2,thick,thick);
    l.exit=Rect(margin,height-button_height-margin,width-2*margin,button_height);
    l.width=width; l.height=height;
    return l;
}
class Model {
public:
    Model() : running_(true), up_(false), down_(false), left_(false),
        right_(false), egl_tested_(false), egl_stage_(0) {}
    bool running() const { return running_; }
    void PressUp() { up_=!up_; }
    void PressDown() { down_=!down_; }
    void PressLeft() { left_=!left_; }
    void PressRight() { right_=!right_; }
    bool up() const { return up_; }
    bool down() const { return down_; }
    bool left() const { return left_; }
    bool right() const { return right_; }
    void SetEglStage(int s) { egl_stage_=s; egl_tested_=true; }
    int egl_stage() const { return egl_stage_; }
    bool egl_tested() const { return egl_tested_; }
    void Exit() { running_=false; }
private:
    bool running_, up_, down_, left_, right_, egl_tested_;
    int egl_stage_;
};
}
#endif
