#ifndef GAME_IBUTTONEDOBJECT_H
#define GAME_IBUTTONEDOBJECT_H

// Interface for objects that receive controller button/axis input.
// vtable: { OnButton (pure) }
class IButtonedObject {
public:
    virtual int OnButton(int controllerId, int buttonId, float value) = 0;
};

#endif
