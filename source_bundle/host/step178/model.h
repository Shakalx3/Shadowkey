#ifndef SHADOWKEY_STEP178_MODEL_H_
#define SHADOWKEY_STEP178_MODEL_H_
namespace shadowkey_gui {
struct Rect { int x,y,width,height; };
struct Layout { Rect up,down,left,right,center,exit; int width,height; };
constexpr Layout MakeLayout(int w,int h) {
 const int cx=w/2,cy=h/2,arm=42,thick=28,gap=5,margin=12,bh=h/7;
 return {{cx-thick/2,cy-arm-gap,thick,arm},{cx-thick/2,cy+gap,thick,arm},
 {cx-arm-gap,cy-thick/2,arm,thick},{cx+gap,cy-thick/2,arm,thick},
 {cx-thick/2,cy-thick/2,thick,thick},{margin,h-bh-margin,w-2*margin,bh},w,h};
}
class Model {
 public:
 bool running() const{return running_;}
 void PressUp(){up_=!up_;} void PressDown(){down_=!down_;}
 void PressLeft(){left_=!left_;} void PressRight(){right_=!right_;}
 bool up()const{return up_;} bool down()const{return down_;}
 bool left()const{return left_;} bool right()const{return right_;}
 void SetResult(int v){result_=v;tested_=true;}
 bool tested()const{return tested_;} int result()const{return result_;}
 void Exit(){running_=false;}
 private:
 bool running_=true,up_=false,down_=false,left_=false,right_=false,tested_=false;
 int result_=0;
};
}
#endif
