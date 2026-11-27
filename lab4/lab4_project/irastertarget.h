#ifndef IRASTERTARGET_H
#define IRASTERTARGET_H

class IRasterTarget
{
public:
    virtual ~IRasterTarget() = default;
    virtual void setPixel(int x, int y, double intensity) = 0;
};

#endif // IRASTERTARGET_H