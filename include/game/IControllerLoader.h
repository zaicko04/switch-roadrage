#ifndef GAME_ICONTROLLERLOADER_H
#define GAME_ICONTROLLERLOADER_H

class CUserController;
class IButtonMapper;

// vtable: { LoadMappings (pure) }
class IControllerLoader {
public:
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper) = 0;
};

#endif
