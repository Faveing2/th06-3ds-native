#pragma once

#include "GfxInterface.hpp"
#include <3ds.h>
#include <stdio.h>

enum state{
    STATE_INACTIVE,
    STATE_ACTIVE,
};

enum options{
    DISPLAY_MODE,
    ASPECT_RATIO,
    FRAMESKIP,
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

    private:
        state internalState;

        u8 maxConfig[3] = {2,1,1};
        u8 config[3];

        u8 selected;

        u32 prevHeld;

        bool dirtySettings;
        bool dirtyMenu;
        bool isActive;
};
