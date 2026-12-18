#import <GameController/GameController.h>
struct Pad {
    double x=0,y=0;
    bool a=false,b=false,xButton=false,yButton=false,brake=false,menuButton=false,release=false,districtButton=false,details=false;
    static double dead(double value){
        return std::copysign(std::max(0.,(std::abs(value)-.16)/.84),value);
    }
    static Pad read(GCExtendedGamepad *g){
        if(!g)return {};
        auto axis=[](float stick,float dpad){return dead(std::abs(dpad)>.5?dpad:stick);};
        return {axis(g.leftThumbstick.xAxis.value,g.dpad.xAxis.value),
                axis(g.leftThumbstick.yAxis.value,g.dpad.yAxis.value),
                bool(g.buttonA.pressed),bool(g.buttonB.pressed),bool(g.buttonX.pressed),
                bool(g.buttonY.pressed),bool(g.leftTrigger.value>.18),bool(g.buttonMenu.pressed),bool(g.rightShoulder.pressed),bool(g.leftShoulder.pressed),bool(g.rightTrigger.value>.55)};
    }
};
static Pad pad;
static GCExtendedGamepad *connected;
static double horizontal(){return std::clamp(pad.x+int(keys[2]||keys[124])-int(keys[0]||keys[123]),-1.,1.);}
static double vertical(){return std::clamp(pad.y+int(keys[13]||keys[126])-int(keys[1]||keys[125]),-1.,1.);}
