int PortInput_PhotoEvent(const SDL_Event *ev){
    if(gPortInputCapture||gPortOverlayOpen||gPortChatTyping||gPortTboTyping||sKeySwallow||!Photo_Active())return 0;
    SDL_Window *window=GsDraw_Window();
    if(!window||!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS))return 0;
    if(ev->type==SDL_EVENT_MOUSE_MOTION && (ev->motion.state&SDL_BUTTON_LMASK) && !Photo_Play()){
        Photo_Mouse((int)ev->motion.xrel,(int)ev->motion.yrel,0);return 1;
    }
    if(ev->type==SDL_EVENT_MOUSE_WHEEL && !Photo_Play()){
        Photo_Mouse(0,0,(ev->wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-100:100)*ev->wheel.y);return 1;
    }
    if(ev->type==SDL_EVENT_KEY_DOWN && !ev->key.repeat){
        SDL_Scancode k=ev->key.scancode;
        if(k==SDL_SCANCODE_V && Photo_Local()){Photo_Action(1,0);return 1;}
        if(Photo_Play())return 0;
        if(k==SDL_SCANCODE_H){Photo_Action(3,0);return 1;}
        if(k==SDL_SCANCODE_P&&Photo_Local()){Photo_Action(2,0);return 1;}
        if(k==SDL_SCANCODE_R){Photo_Action(4,0);return 1;}
        Photo_Action(0,0);
    }
    if((ev->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||ev->type==SDL_EVENT_GAMEPAD_BUTTON_UP||ev->type==SDL_EVENT_GAMEPAD_AXIS_MOTION)&&!sSwallow){
        SDL_Gamepad *pad=pad_of(0);
        if(!pad||SDL_GetGamepadID(pad)!=(ev->type==SDL_EVENT_GAMEPAD_AXIS_MOTION?ev->gaxis.which:ev->gbutton.which))return 0;
        if(ev->type==SDL_EVENT_GAMEPAD_AXIS_MOTION){if(abs(ev->gaxis.value)>14000)Photo_Action(0,1);return 0;}
        int b=ev->gbutton.button;
        if(b==SDL_GAMEPAD_BUTTON_RIGHT_STICK&&Photo_Local()){
            if(ev->type==SDL_EVENT_GAMEPAD_BUTTON_UP)Photo_Action(1,1);
            return 1;
        }
        if(Photo_Play()||ev->type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN)return 0;
        if(b==SDL_GAMEPAD_BUTTON_NORTH&&Photo_Local()){Photo_Action(2,1);return 1;}
        if(b==SDL_GAMEPAD_BUTTON_WEST){Photo_Action(3,1);return 1;}
        if(b==SDL_GAMEPAD_BUTTON_EAST){Photo_Action(4,1);return 1;}
        Photo_Action(0,1);
    }
    return 0;
}
