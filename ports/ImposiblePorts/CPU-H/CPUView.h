#ifndef CPU_VIEW_H
#define CPU_VIEW_H

#include <View.h>
#include <Font.h>
#include <String.h>

class CPUView : public BView {
public:
    CPUView(BRect frame);
    virtual void Draw(BRect updateRect);
    virtual void AttachedToWindow();

private:
    void _DrawCPUInfo();
    BString fCPUInfo;
    BFont fFont;
};

#endif // CPU_VIEW_H