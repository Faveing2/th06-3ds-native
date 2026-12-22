#include "SettingsMenu.hpp"
#include "GameWindow.hpp"
#include "Supervisor.hpp"
#include "SoundPlayer.hpp"
#include <SDL2/SDL.h>

#include <string>
#include <stdio.h>
#include <3ds.h>

SettingsMenu::SettingsMenu(){

    this->internalState = STATE_INACTIVE;
    this->selected = DISPLAY_MODE;

    if(!this->loadConfig()){
        SDL_Log("Settings file not loaded, using defaults");
        this->setDefaults();
    }else{
        SDL_Log("Settings file loaded");
    }

    Result res = cfguInit();
    CFGU_GetSystemModel(&this->sysModel);
    cfguExit();

    this->dirtySettings = false;
    this->dirtyMenu = false;
    this->isActive = false;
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

    if((held & KEY_A) || (held & KEY_RIGHT)){

        // Cursed ah solution
        if(this->selected == DISPLAY_MODE && (g_GfxBackend->getDisplayMode() == GFX_3D)){
            goto Draw;
        }

        if(this->config[this->selected] == this->maxConfig[this->selected]){
            this->config[this->selected] = 0;
        }else{
            this->config[this->selected] += 1;
        }
        this->dirtySettings = true;
        this->dirtyMenu = true;
    }

    if((held & KEY_B) || (held & KEY_LEFT)){

        // Cursed ah solution
        if(this->selected == DISPLAY_MODE && (g_GfxBackend->getDisplayMode() == GFX_3D)){
            goto Draw;
        }

        if(this->config[this->selected] == 0){
            this->config[this->selected] = this->maxConfig[this->selected];
        }else{
            this->config[this->selected] -= 1;
        }

        this->dirtySettings = true;
        this->dirtyMenu = true;
    }

Draw:
    this->prevHeld = held;
    if(this->dirtySettings){
        this->applySetting();
        this->dirtySettings = false;
    }
    this->draw();
}

void SettingsMenu::applySetting(){

    this->saved = false;

    switch (this->selected)
    {
    case DISPLAY_MODE:
        if(this->sysModel == CFG_MODEL_2DS){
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
        break;
    case DEBUG:
        if(this->config[DEBUG] == 0){
            g_Supervisor.enableDebug = 0;
        }else if(this->config[DEBUG] == 1){
            g_Supervisor.enableDebug = 1;
        }
        break;
    case RENDER_BOMB:
        if(this->config[RENDER_BOMB] == 0){
            this->renderBomb = false;
        }else{
            this->renderBomb = true;
        }
        break;
    case RENDER_FOG:
        if(this->config[RENDER_FOG] == 0){
            this->renderFog = false;
        }else{
            this->renderFog = true;
        }
        break;
    case BGM_VOL:
        g_SoundPlayer.setBgmVol((float)this->config[BGM_VOL]/100.0f);
        break;
    case SFX_VOL:
        g_SoundPlayer.setSfxVol((float)this->config[SFX_VOL]/100.0f);
        break;
    case DEFAULTS:
        this->setDefaults();
        this->applySettings();
        break;
    case SAVE_SETTINGS:
        this->saveConfig();
        break;
    default:
        break;
    }
}

void SettingsMenu::applySettings(){

    if(g_GfxBackend){
        g_GfxBackend->SetDisplayMode((DisplayMode)this->config[DISPLAY_MODE]);
        g_GfxBackend->SetFullScreen(!this->config[ASPECT_RATIO]);
    }

    if(this->config[FRAMESKIP] == 0){
        g_Supervisor.cfg.frameskipConfig = 0;
    }else if(this->config[FRAMESKIP] == 1){
        g_Supervisor.cfg.frameskipConfig = 1;
    }

    if(this->config[DEBUG] == 0){
        g_Supervisor.enableDebug = 0;
    }else if(this->config[DEBUG] == 1){
        g_Supervisor.enableDebug = 1;
    }

    if(this->config[RENDER_BOMB] == 0){
        this->renderBomb = false;
    }else{
        this->renderBomb = true;
    }

    if(this->config[RENDER_FOG] == 0){
        this->renderFog = false;
    }else{
        this->renderFog = true;
    }

    g_SoundPlayer.setBgmVol((float)this->config[BGM_VOL]/100.0f);
    g_SoundPlayer.setSfxVol((float)this->config[SFX_VOL]/100.0f);
}

bool SettingsMenu::loadConfig(){

    SDL_Log("Loading setting file %s", CONFIG_FILE);

    int settings_file_version;

    FILE* file = fopen(CONFIG_FILE, "rb");

    if (!file)
    {
        return false;
    }

    size_t read2 = fread(&settings_file_version, sizeof(int), 1, file);

    SDL_Log("Loaded settings file version %i", settings_file_version);

    if(settings_file_version != SETTINGS_VERSION){
        SDL_Log("Different version, resetting to defaults");
        return false;
    }else{
        this->settingsVersion = settings_file_version;
    }

    size_t read = fread(config, sizeof(u8), MENUITEMS, file);

    if (read != MENUITEMS)
    {
        return false;
    }

    fclose(file);

    // Check and make sure all values are in the acceptable bounds
    for(int i = 0; i < MENUITEMS; i++){
        if(this->config[i] > this->maxConfig[i]){
            return false;
        }
        if(this->config[i] < 0 ){
            return false;
        }
    }

    return true;
}

bool SettingsMenu::saveConfig(){
    SDL_Log("Saved settings file %s", CONFIG_FILE);

    FILE* file = fopen(CONFIG_FILE, "wb");

    if (!file){
        SDL_Log("Failed to save settings file %s", CONFIG_FILE);
        return false;
    }

    fwrite(&this->settingsVersion, sizeof(int), 1, file);

    size_t written = fwrite(config, sizeof(u8), MENUITEMS, file);

    fclose(file);



    this->saved = true;
    return true;
}

void SettingsMenu::setDefaults(){
    if((this->sysModel == CFG_MODEL_N3DS) || (this->sysModel == CFG_MODEL_N3DSXL) || (this->sysModel == CFG_MODEL_N2DSXL)){
        this->config[DISPLAY_MODE] = GFX_WIDE_AA;
        this->config[ASPECT_RATIO] = FULLSCREEN;
        this->config[FRAMESKIP] = 0;
        this->config[DEBUG] = 0;
        this->config[RENDER_BOMB] = 1;
        this->config[RENDER_FOG] = 1;
        this->config[SAVE_SETTINGS] = 0;
        this->config[BGM_VOL] = 50;
        this->config[SFX_VOL] = 50;
        this->config[TEXTURE_FILTERING] = TEXTURE_LINEAR;
        this->config[MIPMAP_FILTERING] = TEXTURE_LINEAR;

        this->renderBomb = true;
        this->renderFog = true;

        this->settingsVersion = SETTINGS_VERSION;

        g_Supervisor.cfg.frameskipConfig = 0;    
    }else{
        this->config[DISPLAY_MODE] = GFX_NORMAL;
        this->config[ASPECT_RATIO] = FULLSCREEN;
        this->config[FRAMESKIP] = 0;
        this->config[DEBUG] = 0;
        this->config[RENDER_BOMB] = 1;
        this->config[RENDER_FOG] = 1;
        this->config[SAVE_SETTINGS] = 0;
        this->config[BGM_VOL] = 50;
        this->config[SFX_VOL] = 50;
        this->config[TEXTURE_FILTERING] = TEXTURE_NEAREST;
        this->config[MIPMAP_FILTERING] = TEXTURE_NEAREST;

        this->renderBomb = true;
        this->renderFog = true;

        this->settingsVersion = SETTINGS_VERSION;

        g_Supervisor.cfg.frameskipConfig = 0;
    }
}

bool SettingsMenu::getRenderBomb(){
    return this->renderBomb;
}

bool SettingsMenu::getRenderFog(){
    return this->renderFog;
}

float SettingsMenu::getBGMVol(){
    float vol;
    vol = (float)this->config[BGM_VOL]/100.0f;
    return vol;
}

float SettingsMenu::getSFXVol(){
    float vol;
    vol = (float)this->config[SFX_VOL]/100.0f;
    return vol;
}

TEXTURE_FILTER_OPTIONS SettingsMenu::getTextureFiltering(){
    return (TEXTURE_FILTER_OPTIONS)this->config[TEXTURE_FILTERING];
}

TEXTURE_FILTER_OPTIONS SettingsMenu::getMipMapFiltering(){
    return (TEXTURE_FILTER_OPTIONS)this->config[MIPMAP_FILTERING];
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

    // Why make a 2d UI when the console is right there :)

    printf("Graphics\n");

    printf("%s Display Mode: %s\n",
           selected == DISPLAY_MODE ? ">" : " ",
           displayModeText.c_str());

    printf("%s Aspect Ratio: %s\n",
           selected == ASPECT_RATIO ? ">" : " ",
           this->config[ASPECT_RATIO] ? "4:3" : "5:3");

    printf("%s FPS: %s\n",
        selected == FRAMESKIP ? ">" : " ",
        this->config[FRAMESKIP] ? "30fps" : "60fps");

    printf("%s Render Bomb Effect: %s\n",
        selected == RENDER_BOMB ? ">" : " ",
        this->config[RENDER_BOMB] ? "ON" : "OFF");

    printf("%s Render Fog Effect: %s\n",
        selected == RENDER_FOG ? ">" : " ",
        this->config[RENDER_FOG] ? "ON" : "OFF");

    printf("%s Texture (Requires restart): %s\n",
        selected == TEXTURE_FILTERING ? ">" : " ",
        this->config[TEXTURE_FILTERING] ? "Linear" : "Nearest");

    printf("%s MipMap (Requires restart): %s\n",
        selected == MIPMAP_FILTERING ? ">" : " ",
        this->config[MIPMAP_FILTERING] ? "Linear" : "Nearest");

    printf("Sound\n");

    printf("%s BGM Volume: %i%%\n",
        selected == BGM_VOL ? ">" : " ",
        this->config[BGM_VOL]);

    printf("%s SFX Volume: %i%%\n",
        selected == SFX_VOL ? ">" : " ",
        this->config[SFX_VOL]);

    printf("Developer\n");

    printf("%s Debug: %s\n",
        selected == DEBUG ? ">" : " ",
        this->config[DEBUG] ? "ON" : "OFF");

    printf("\n");

    printf("%s Restore Defaults\n", selected == DEFAULTS ? ">" : " ");

    printf("%s %s", selected == SAVE_SETTINGS ? ">" : " ", this->saved == 1 ? "Saved" : "Save Settings");

    this->dirtyMenu = false;

}
