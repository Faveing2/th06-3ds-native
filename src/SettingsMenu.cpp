#include "SettingsMenu.hpp"
#include "GameWindow.hpp"
#include "Supervisor.hpp"

#include <string>

SettingsMenu::SettingsMenu(){

    //C2D_Prepare();
    //this->bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    this->internalState = STATE_INACTIVE;
    this->selected = DISPLAY_MODE;

    this->config[DISPLAY_MODE] = GFX_NORMAL;
    this->config[ASPECT_RATIO] = FULLSCREEN;
    this->config[FRAMESKIP] = 0;
    this->config[DEBUG] = 0;

    //this->maxConfig = {2,1,1};

    this->dirtySettings = false;
    this->dirtyMenu = false;
    this->isActive = false;

    g_Supervisor.cfg.frameskipConfig = 0;
}

void SettingsMenu::update(){
    hidScanInput();

    u32 held = hidKeysHeld();

    if(this->prevHeld == held){
        goto Draw;
    }

    if(held & KEY_SELECT){
        if(this->internalState == STATE_INACTIVE){
            this->internalState = STATE_ACTIVE;
            this->isActive = true;
            this->dirtyMenu = true;
        }else{
            this->internalState = STATE_INACTIVE;
            this->isActive = false;
            printf("\x1b[2J\x1b[H");
        }
    }

    if(this->internalState == STATE_INACTIVE){
        goto Draw;
    }

    if(held & KEY_UP){
        if(this->selected == 0){
            return;
        }
        this->selected -= 1;
        this->dirtyMenu = true;
    }

    if(held & KEY_DOWN){
        if(this->selected == (MENUITEMS - 1)){
            return;
        }
        this->selected += 1;
        this->dirtyMenu = true;
    }

    if(held & KEY_A){
        if(this->config[this->selected] == this->maxConfig[this->selected]){
            this->config[this->selected] = 0;
        }else{
            this->config[this->selected] += 1;
        }
        this->dirtySettings = true;
        this->dirtyMenu = true;
    }

Draw:
    this->prevHeld = held;
    if(this->dirtySettings){
        this->applySettings();
        this->dirtySettings = false;
    }
    this->draw();
}

void SettingsMenu::applySettings(){
    switch (this->selected)
    {
    case DISPLAY_MODE:
        if(g_GfxBackend->getSysModel() == CFG_MODEL_2DS){
            this->config[DISPLAY_MODE] -= 1;
            break;
        }

        if(g_GfxBackend->getDisplayMode() == GFX_3D){
            this->config[DISPLAY_MODE] -= 1;
            break;
        }
        g_GfxBackend->SetDisplayMode(static_cast<DisplayMode>(this->config[this->selected]));
        break;
    
    case ASPECT_RATIO:
        g_GfxBackend->SetFullScreen(!this->config[ASPECT_RATIO]);
        break;

    case FRAMESKIP:
        if(this->config[FRAMESKIP] == 0){
            g_Supervisor.cfg.frameskipConfig = 0;
        }else if(this->config[FRAMESKIP] == 1){
            g_Supervisor.cfg.frameskipConfig = 1;
        }
    case DEBUG:
        if(this->config[DEBUG] == 0){
            g_Supervisor.enableDebug = 0;
        }else if(this->config[DEBUG] == 1){
            g_Supervisor.enableDebug = 1;
        }
    default:
        break;
    }
}

bool SettingsMenu::getActive(){
    return this->isActive;
}

void SettingsMenu::draw(){

    if(this->internalState == STATE_INACTIVE){
        return;
    }

    if(!this->dirtyMenu){
        return;
    }

    printf("\x1b[2J\x1b[H");
    printf("Settings\n\n");

    std::string displayModeText = "";

    switch (this->config[DISPLAY_MODE])
    {
    case GFX_NORMAL:
        displayModeText = "Normal";
        break;
    case GFX_WIDE:
        displayModeText = "Wide";
        break;
    case GFX_WIDE_AA:
        displayModeText = "WideAA";
        break;
    }

    printf("%s Display Mode: %s\n",
           selected == DISPLAY_MODE ? ">" : " ",
           displayModeText.c_str());

    printf("%s Aspect Ratio: %s\n",
           selected == 1 ? ">" : " ",
           this->config[ASPECT_RATIO] ? "4:3" : "5:3");

    printf("%s FPS: %s\n",
        selected == 2 ? ">" : " ",
        this->config[FRAMESKIP] ? "30fps" : "60fps");

    printf("%s Debug: %s\n",
        selected == 3 ? ">" : " ",
        this->config[DEBUG] ? "ON" : "OFF");

    this->dirtyMenu = false;

}
