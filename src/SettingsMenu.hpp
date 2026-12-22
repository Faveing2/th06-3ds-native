#pragma once

#include "GfxInterface.hpp"
#include <3ds.h>
#include <stdio.h>

#define MENUITEMS 12

// If the settings menu is changed in a way where the defaults must be loaded on the users 3ds, then increment this
#define SETTINGS_VERSION 4

constexpr const char* CONFIG_FILE = "/th06/config.bin";

enum state{
    STATE_INACTIVE,
    STATE_ACTIVE,
};

enum options{
    DISPLAY_MODE,
    ASPECT_RATIO,
    FRAMESKIP,
    RENDER_BOMB,
    RENDER_FOG,
    TEXTURE_FILTERING,
    MIPMAP_FILTERING,
    BGM_VOL,
    SFX_VOL,
    DEBUG,
    DEFAULTS,
    SAVE_SETTINGS,
};

enum TEXTURE_FILTER_OPTIONS{
    TEXTURE_NEAREST,
    TEXTURE_LINEAR,
};

enum DISPLAY_MODE_OPTIONS{
    OPT_NORMAL,
    OPT_WIDE,
    OPT_WIDEAA,
};

enum ASPECT_RATIO_OPTIONS{
    FULLSCREEN,
    FOURBYTHREE,
};

struct SettingsMenu
{
    SettingsMenu();
    ~SettingsMenu();

    virtual void update();
    virtual void draw();
    virtual void applySetting();
    virtual void applySettings();
    virtual bool getActive();
    virtual bool getRenderBomb();
    virtual bool getRenderFog();
    virtual TEXTURE_FILTER_OPTIONS getTextureFiltering();
    virtual TEXTURE_FILTER_OPTIONS getMipMapFiltering();
    virtual float getBGMVol();
    virtual float getSFXVol();
    virtual bool loadConfig();
    virtual bool saveConfig();
    virtual void setDefaults();

    private:
        state internalState;

        int settingsVersion;

        // Someday find a better way to implement this
        u8 maxConfig[MENUITEMS] = {2,1,1,1,1,1,1,100,100,1,1,1};
        u8 config[MENUITEMS];

        u8 selected;

        u32 prevHeld;

        u8 sysModel;

        bool saved;

        bool dirtySettings;
        bool dirtyMenu;
        bool isActive;
        bool renderBomb;
        bool renderFog;
};
