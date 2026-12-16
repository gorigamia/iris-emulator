#include "SDLInput.h"

JaguarInputState SDLInput::pollJaguar()
{
    JaguarInputState s;
    if (!m_initialized) return s;

    SDL_PumpEvents();
    const Uint8* keys = SDL_GetKeyboardFocus() ? SDL_GetKeyboardState(nullptr) : m_keystate;

    s.up     = active(InputAction::JagUp,keys);
    s.down   = active(InputAction::JagDown,keys);
    s.left   = active(InputAction::JagLeft,keys);
    s.right  = active(InputAction::JagRight,keys);
    s.a      = active(InputAction::JagA,keys);
    s.b      = active(InputAction::JagB,keys);
    s.c      = active(InputAction::JagC,keys);
    s.option = active(InputAction::JagOption,keys);
    s.pause  = active(InputAction::JagPause,keys);
    s.n1     = active(InputAction::Jag1,keys);
    s.n2     = active(InputAction::Jag2,keys);
    s.n3     = active(InputAction::Jag3,keys);
    s.n4     = active(InputAction::Jag4,keys);
    s.n5     = active(InputAction::Jag5,keys);
    s.n6     = active(InputAction::Jag6,keys);
    s.n7     = active(InputAction::Jag7,keys);
    s.n8     = active(InputAction::Jag8,keys);
    s.n9     = active(InputAction::Jag9,keys);
    s.star   = active(InputAction::JagStar,keys);
    s.n0     = active(InputAction::Jag0,keys);
    s.hash   = active(InputAction::JagHash,keys);

    if (m_controller) {
        Sint16 lx = SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_LEFTX);
        Sint16 ly = SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_LEFTY);
        if (lx < -AXIS_DEADZONE) s.left = true;
        if (lx >  AXIS_DEADZONE) s.right = true;
        if (ly < -AXIS_DEADZONE) s.up = true;
        if (ly >  AXIS_DEADZONE) s.down = true;
    }

    return s;
}
