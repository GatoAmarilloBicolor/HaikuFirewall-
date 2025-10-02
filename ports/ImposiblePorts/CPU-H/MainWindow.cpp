#include "MainWindow.h"
#include "CPUView.h"
#include "AppConstants.h"

#include <Application.h>
#include <LayoutBuilder.h>
#include <TabView.h>
#include <TextView.h>

MainWindow::MainWindow(BRect frame)
    : BWindow(frame, "CPU-H", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS)
{
    BTabView* tabView = new BTabView("tabView", B_WIDTH_FROM_LABEL);
    
    BRect tabFrame = tabView->Bounds();
    tabFrame.InsetBy(5, 5); // Adjust as needed

    // CPU Tab
    BView* cpuTab = new BView(tabFrame, "CPUTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    cpuTab->SetLayout(new BGroupLayout(B_VERTICAL));
    CPUView* cpuView = new CPUView(cpuTab->Bounds());
    BLayoutBuilder::Group<>(cpuTab, B_VERTICAL)
        .Add(cpuView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* cpuBTab = new BTab();
    cpuBTab->SetLabel("CPU");
    tabView->AddTab(cpuTab, cpuBTab);

    // Other Tabs (placeholders for now)
    BView* systemTab = new BView(tabFrame, "SystemTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    systemTab->SetLayout(new BGroupLayout(B_VERTICAL));
    BTextView* systemTextView = new BTextView(systemTab->Bounds(), "SystemTextView", systemTab->Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    systemTextView->SetText("System Information will go here.");
    systemTextView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    systemTextView->MakeEditable(false);
    BLayoutBuilder::Group<>(systemTab, B_VERTICAL)
        .Add(systemTextView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* systemBTab = new BTab();
    systemBTab->SetLabel("System");
    tabView->AddTab(systemTab, systemBTab);

    BView* memoryTab = new BView(tabFrame, "MemoryTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    memoryTab->SetLayout(new BGroupLayout(B_VERTICAL));
    BTextView* memoryTextView = new BTextView(memoryTab->Bounds(), "MemoryTextView", memoryTab->Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    memoryTextView->SetText("Memory Information will go here.");
    memoryTextView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    memoryTextView->MakeEditable(false);
    BLayoutBuilder::Group<>(memoryTab, B_VERTICAL)
        .Add(memoryTextView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* memoryBTab = new BTab();
    memoryBTab->SetLabel("Memory");
    tabView->AddTab(memoryTab, memoryBTab);

    BView* motherboardTab = new BView(tabFrame, "MotherboardTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    motherboardTab->SetLayout(new BGroupLayout(B_VERTICAL));
    BTextView* motherboardTextView = new BTextView(motherboardTab->Bounds(), "MotherboardTextView", motherboardTab->Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    motherboardTextView->SetText("Motherboard Information will go here.");
    motherboardTextView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    motherboardTextView->MakeEditable(false);
    BLayoutBuilder::Group<>(motherboardTab, B_VERTICAL)
        .Add(motherboardTextView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* motherboardBTab = new BTab();
    motherboardBTab->SetLabel("Motherboard");
    tabView->AddTab(motherboardTab, motherboardBTab);

    BView* graphicsTab = new BView(tabFrame, "GraphicsTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    graphicsTab->SetLayout(new BGroupLayout(B_VERTICAL));
    BTextView* graphicsTextView = new BTextView(graphicsTab->Bounds(), "GraphicsTextView", graphicsTab->Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    graphicsTextView->SetText("Graphics Information will go here.");
    graphicsTextView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    graphicsTextView->MakeEditable(false);
    BLayoutBuilder::Group<>(graphicsTab, B_VERTICAL)
        .Add(graphicsTextView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* graphicsBTab = new BTab();
    graphicsBTab->SetLabel("Graphics");
    tabView->AddTab(graphicsTab, graphicsBTab);

    BView* aboutTab = new BView(tabFrame, "AboutTab", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    aboutTab->SetLayout(new BGroupLayout(B_VERTICAL));
    BTextView* aboutTextView = new BTextView(aboutTab->Bounds(), "AboutTextView", aboutTab->Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    aboutTextView->SetText("CPU-H: Haiku Native Port of CPU-X\n\nVersion: 0.1\nAuthor: Gemini CLI Agent\n\nThis application provides detailed information about your system's CPU, motherboard, memory, and more.");
    aboutTextView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    aboutTextView->MakeEditable(false);
    BLayoutBuilder::Group<>(aboutTab, B_VERTICAL)
        .Add(aboutTextView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
    BTab* aboutBTab = new BTab();
    aboutBTab->SetLabel("About");
    tabView->AddTab(aboutTab, aboutBTab);

    BLayoutBuilder::Group<>(this, B_VERTICAL)
        .Add(tabView)
        .SetInsets(B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING);
}

bool MainWindow::QuitRequested()
{
    be_app->PostMessage(B_QUIT_REQUESTED);
    return true;
}

void MainWindow::MessageReceived(BMessage* message)
{
    BWindow::MessageReceived(message);
}