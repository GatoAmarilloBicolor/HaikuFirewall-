#include "CPUView.h"
#include "AppConstants.h"
#include "cpu_info_cli.h"

#include <stdio.h>
#include <string.h>
#include <LayoutBuilder.h>

CPUView::CPUView(BRect frame)
    : BView(frame, "CPUView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW | B_FRAME_EVENTS)
{
    SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    fFont.SetSize(12.0);
    SetFont(&fFont);
}

void CPUView::AttachedToWindow()
{
    _DrawCPUInfo();
}

void CPUView::Draw(BRect updateRect)
{
    // Clear the background
    FillRect(updateRect, B_SOLID_HIGH);

    // Draw the CPU information
    SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
    DrawString(fCPUInfo.String(), BPoint(10, 20));
}

void CPUView::_DrawCPUInfo()
{
    // Get CPU information using the existing CLI functions
    BString cpuCountStr, activeTimeStr, enabledStr, currentFreqStr;
    get_cpu_count_info(cpuCountStr);
    get_cpu_active_time_info(activeTimeStr);
    get_cpu_enabled_info(enabledStr);
    get_cpu_current_frequency_info(currentFreqStr);

    fCPUInfo << "CPU Count: " << cpuCountStr << "\n";
    fCPUInfo << "Active Time: " << activeTimeStr << "\n";
    fCPUInfo << "Enabled: " << enabledStr << "\n";
    fCPUInfo << "Current Frequency: " << currentFreqStr << "\n";

    Invalidate(); // Redraw the view with updated info
}