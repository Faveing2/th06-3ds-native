#pragma once

#include "GfxInterface.hpp"
#include <3ds.h>
#include <stdio.h>

#define MENUITEMS 5

enum state{
    STATE_INACTIVE,
    STATE_ACTIVE,
};

enum options{
    DISPLAY_MODE,
    ASPECT_RATIO,
    RENDER_BOMB,
    FRAMESKIP,
    DEBUG,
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
    virtual void applySettings();
    virtual bool getActive();
    virtual bool getRenderBomb();

    private:
        state internalState;

        u8 maxConfig[MENUITEMS] = {2,1,1,1,1};
        u8 config[MENUITEMS];

        u8 selected;

        u32 prevHeld;

        bool dirtySettings;
        bool dirtyMenu;
        bool isActive;
        bool renderBomb;
};
