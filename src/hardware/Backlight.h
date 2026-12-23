#ifndef BACKLIGHT_H
#define BACKLIGHT_H

class Backlight {
public:
    Backlight();
    void setBrightness(int brt) const;
    static int getBrightness();
};

#endif // BACKLIGHT_H
