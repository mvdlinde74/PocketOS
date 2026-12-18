#pragma once
namespace pocketos {
// Unitless 0..1 rotary control, independent of drawing and physical units.
class PocketGUIKnobModel {
public:
    float value() const { return value_; }
    void set(float value) { value_=!(value>=0)?0:value>1?1:value; }
    void begin(int x) { dragging_=true; start_x_=x; start_=value_; }
    bool dragging() const { return dragging_; }
    void drag(int x) { if(dragging_)set(start_+(float(x)-float(start_x_))/100.0f); }
    void end() { dragging_=false; }
    void tap() { set(value_>=0.999f?0:value_+0.1f); }
private:
    float value_=0,start_=0; int start_x_=0; bool dragging_=false;
};
}
