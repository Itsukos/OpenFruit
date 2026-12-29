// What happens when somebody presses a key or clicks on a part of the picture.
#pragma once
#include "scene/scene.h"
class Controls {
public:
    Controls(Scene &s, Machine &m);
    bool key(int code, bool down);                                                      // code: of Windows. False if the layout does not use this key
    void press(SceneItem &item, bool down);
    void release_all();                                                                 // when the window is no longer in front
private:
    void input(int number, bool down); Scene &scene; Machine &machine;
};
