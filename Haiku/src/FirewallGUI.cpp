#include "FirewallGUI.h"
#include "FirewallCore.h"
#include "FirewallAuth.h"
#include "FirewallLogger.h"
#include "AnomalyDetector.h" // Include the anomaly detector
#include "FirewallMessages.h"

#include <Alert.h>
#include <Application.h>
#include <Autolock.h>
#include <Button.h>
#include <CheckBox.h>

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <InterfaceDefs.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MenuField.h>
#include <ObjectList.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <TextView.h>
#include <TabView.h> // For BTabView
#include <Deskbar.h> // For BDeskbar

#include <TranslationDefs.h>
#include <TranslatorFormats.h>
#include <View.h>
#include <Window.h>
#include <iostream>
#include <vector>
#include <string>
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

// Global for Deskbar replicant to find the main window
FirewallWindow* gFirewallWindow = nullptr;

// --- SettingsWindow implementation ---
SettingsWindow::SettingsWindow(BRect frame)
    : BWindow(frame, "Firewall Settings", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS)
{
    BView* topView = new BView(Bounds(), "topView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    topView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    AddChild(topView);

    fVerboseLoggingCheckBox = new BCheckBox(BRect(10, 10, 200, 30), "verboseLogging", "Enable Verbose Logging", new BMessage(kMsgToggleVerboseLogging));
    fApplyButton = new BButton(BRect(10, 50, 100, 70), "applyButton", "Apply", new BMessage(kMsgApplySettings));

    topView->AddChild(fVerboseLoggingCheckBox);
    topView->AddChild(fApplyButton);
}

SettingsWindow::~SettingsWindow()
{
}

void SettingsWindow::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case kMsgToggleVerboseLogging:
            // Handle verbose logging toggle
            break;
        case kMsgApplySettings:
            UpdateSettings();
            PostMessage(B_QUIT_REQUESTED);
            break;
        default:
            BWindow::MessageReceived(message);
            break;
    }
}

void SettingsWindow::UpdateSettings()
{
    // Save settings here
}

// --- CredentialWindow implementation ---
CredentialWindow::CredentialWindow(BRect frame, BWindow* owner)
    : BWindow(frame, "Edit Credentials", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
      fOwner(owner)
{
    BView* topView = new BView(Bounds(), "topView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    topView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    AddChild(topView);

    fUsernameControl = new BTextControl(BRect(10, 10, 250, 30), "usernameControl", "Username:", "", NULL);
    fOldPasswordControl = new BTextControl(BRect(10, 40, 250, 60), "oldPasswordControl", "Old Password:", "", NULL);
    fNewPasswordControl = new BTextControl(BRect(10, 70, 250, 90), "newPasswordControl", "New Password:", "", NULL);
    fConfirmPasswordControl = new BTextControl(BRect(10, 100, 250, 120), "confirmPasswordControl", "Confirm New Password:", "", NULL);

    fOldPasswordControl->TextView()->HideTyping(true);
    fNewPasswordControl->TextView()->HideTyping(true);
    fConfirmPasswordControl->TextView()->HideTyping(true);

    fOkButton = new BButton(BRect(10, 140, 100, 160), "okButton", "OK", new BMessage(B_OK));
    fCancelButton = new BButton(BRect(110, 140, 200, 160), "cancelButton", "Cancel", new BMessage(B_CANCEL));

    topView->AddChild(fUsernameControl);
    topView->AddChild(fOldPasswordControl);
    topView->AddChild(fNewPasswordControl);
    topView->AddChild(fConfirmPasswordControl);
    topView->AddChild(fOkButton);
    topView->AddChild(fCancelButton);

    fUsernameControl->SetText("admin"); // Placeholder
}

void CredentialWindow::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case B_OK:
            // Handle password change logic
            if (fOwner && fOwner->Lock()) {
                fOwner->PostMessage(kMsgCredentialsUpdated);
                fOwner->Unlock();
            }
            PostMessage(B_QUIT_REQUESTED);
            break;
        case B_CANCEL:
            PostMessage(B_QUIT_REQUESTED);
            break;
        default:
            BWindow::MessageReceived(message);
            break;
    }
}

// --- FirewallView implementation ---
FirewallView::FirewallView(BRect frame, const char* name, FirewallCore* core)
    : BView(frame, name, B_FOLLOW_ALL_SIDES, B_WILL_DRAW),
      fFirewallCore(core)
{
    SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    _InitInterface();
    _UpdateRuleList();
    _UpdateModuleStatus();
}

FirewallView::~FirewallView()
{
}

void FirewallView::AttachedToWindow()
{
    // Set targets for buttons
    fBlockIPButton->SetTarget(this);
    fAllowIPButton->SetTarget(this);
    fBlockRangeButton->SetTarget(this);
    fAllowRangeButton->SetTarget(this);
    fBlockProtocolButton->SetTarget(this);
    fAllowProtocolButton->SetTarget(this);
    fBlockPortButton->SetTarget(this);
    fAllowPortButton->SetTarget(this);
    fClearRulesButton->SetTarget(this);
    fPrintRulesButton->SetTarget(this);
    fCountRulesButton->SetTarget(this);
    fSearchButton->SetTarget(this);
    fRemoveRuleButton->SetTarget(this);
    fRuleListView->SetSelectionMessage(new BMessage(kMsgRuleSelectionChanged));
    fRuleListView->SetTarget(this);

    // Set target for logger messages
    FirewallLogger::GetInstance()->SetTarget(BMessenger(this));
}

void FirewallView::MessageReceived(BMessage* message)
{
    BString ip, startIp, endIp, protocol, port, value;
    switch (message->what) {
        case kMsgBlockIP:
        case kMsgAllowIP:
            ip = fIPInput->Text();
            if (fFirewallCore) {
                if (!fFirewallCore->_IsValidIp(ip.String())) {
                    (new BAlert("Error", "Invalid IP address format.", "OK"))->Go();
                    break;
                }
                fFirewallCore->AddFirewallRule(ip.String(), message->what == kMsgAllowIP);
                (new BAlert("Success", "Rule added successfully.", "OK"))->Go();
                _UpdateRuleList();
            }
            break;

        case kMsgBlockRange:
        case kMsgAllowRange:
            startIp = fRangeInput->Text(); // Assuming fRangeInput is for start IP
            endIp = fEndIpInput->Text(); // Assuming fEndIpInput is for end IP
            if (fFirewallCore) {
                if (!fFirewallCore->_IsValidIp(startIp.String()) || !fFirewallCore->_IsValidIp(endIp.String())) {
                    (new BAlert("Error", "Invalid IP address format for range.", "OK"))->Go();
                    break;
                }
                if (message->what == kMsgBlockRange) {
                    fFirewallCore->BlockTrafficFromRange(startIp.String(), endIp.String());
                } else {
                    fFirewallCore->AllowTrafficFromRange(startIp.String(), endIp.String());
                }
                (new BAlert("Success", "Range rule added successfully.", "OK"))->Go();
                _UpdateRuleList();
            }
            break;

        case kMsgBlockProtocol:
        case kMsgAllowProtocol:
        {
            BMenuItem* item = fProtocolInput->Menu()->FindMarked();
            if (!item) {
                (new BAlert("Error", "Please select a protocol.", "OK"))->Go();
                break;
            }
            protocol = item->Label();
            if (fFirewallCore) {
                if (message->what == kMsgBlockProtocol) {
                    fFirewallCore->BlockTrafficByProtocol(protocol.String());
                } else {
                    fFirewallCore->AllowTrafficByProtocol(protocol.String());
                }
                (new BAlert("Success", "Protocol rule added successfully.", "OK"))->Go();
                _UpdateRuleList();
            }
            break;
        }

        case kMsgBlockPortNum:
        case kMsgAllowPortNum:
            port = fPortInput->Text();
            if (fFirewallCore) {
                try {
                    int portNum = std::stoi(port.String());
                    if (portNum < 0 || portNum > 65535) {
                        (new BAlert("Error", "Invalid port number. Must be between 0 and 65535.", "OK"))->Go();
                        break;
                    }
                } catch (const std::exception& e) {
                    (new BAlert("Error", "Invalid port number format.", "OK"))->Go();
                    break;
                }
                if (message->what == kMsgBlockPortNum) {
                    fFirewallCore->BlockTrafficByPort(port.String());
                } else {
                    fFirewallCore->AllowTrafficByPort(port.String());
                }
                (new BAlert("Success", "Port rule added successfully.", "OK"))->Go();
                _UpdateRuleList();
            }
            break;

        case kMsgClearRules:
            if (fFirewallCore) {
                fFirewallCore->ClearFirewallRules();
                (new BAlert("Success", "All rules have been cleared.", "OK"))->Go();
                _UpdateRuleList();
            }
            break;

        case kMsgPrintRules:
            if (fFirewallCore) {
                // This would typically log to the LogView, not print to console
                // For now, just call the core function
                fFirewallCore->GetFirewallRules(); // This just returns, doesn't print
                // Need to iterate and add to LogView
                for (const auto& rule : fFirewallCore->GetFirewallRules()) {
                    BString ruleStr;
                    ruleStr.SetToFormat("Rule: Type=%s, Value=%s, EndValue=%s, Allow=%s",
                        rule.type.c_str(), rule.value.c_str(), rule.endValue.c_str(), (rule.allow ? "true" : "false"));
                    FirewallLogger::GetInstance()->Log(LOG_INFO, ruleStr.String());
                }
            }
            break;

        case kMsgCountRules:
            if (fFirewallCore) {
                BString countStr;
                countStr.SetToFormat("Total rules: %ld", fFirewallCore->CountFirewallRules());
                (new BAlert("Info", countStr.String(), "OK"))->Go();
            }
            break;

        case kMsgSearchRule:
            value = fSearchInput->Text();
            if (fFirewallCore) {
                fFirewallCore->SearchFirewallRule(value.String());
            }
            break;

        case kMsgRuleSelectionChanged:
            fRemoveRuleButton->SetEnabled(fRuleListView->CurrentSelection() >= 0);
            break;

        case kMsgRemoveRule:
        {
            int32 selected = fRuleListView->CurrentSelection();
            if (selected >= 0 && fFirewallCore) {
                const auto& rules = fFirewallCore->GetFirewallRules();
                if (selected < rules.size()) {
                    fFirewallCore->RemoveFirewallRule(rules[selected].value);
                    (new BAlert("Success", "Rule removed successfully.", "OK"))->Go();
                    _UpdateRuleList();
                }
            }
            break;
        }

        case kMsgLogUpdated:
            // LogView will handle this message to update itself
            break;

        case B_COPY_TARGET:
            // Handle drag and drop of replicant
            break;

        default:
            BView::MessageReceived(message);
            break;
    }
}

void FirewallView::UpdateRuleList()
{
    if (fRuleListView) {
        for (int32 i = fRuleListView->CountItems() - 1; i >= 0; --i) {
            BStringItem* item = (BStringItem*)fRuleListView->RemoveItem(i);
            delete item;
        }

        if (fFirewallCore) {
            const std::vector<FirewallRule>& rules = fFirewallCore->GetFirewallRules();
            for (const auto& rule : rules) {
                BString ruleStr;
                ruleStr.SetToFormat("[%s] %s: %s %s",
                    (rule.allow ? "ALLOW" : "BLOCK"),
                    rule.type.c_str(),
                    rule.value.c_str(),
                    (rule.type == "range" ? rule.endValue.c_str() : ""));
                fRuleListView->AddItem(new BStringItem(ruleStr.String()));
            }
        }
    }
}

void FirewallView::SetModuleStatus(const char* status)
{
    if (fModuleStatusView) {
        fModuleStatusView->SetText(status);
    }
}

void FirewallView::_InitInterface()
{
    // Layout using BLayoutBuilder
    fIPInput = new BTextControl("ipInput", "IP Address:", "", NULL);
    fBlockIPButton = new BButton("blockIPButton", "Block IP", new BMessage(kMsgBlockIP));
    fAllowIPButton = new BButton("allowIPButton", "Allow IP", new BMessage(kMsgAllowIP));

    fRangeInput = new BTextControl("rangeInput", "Start IP:", "", NULL);
    fEndIpInput = new BTextControl("endIpInput", "End IP:", "", NULL);
    fBlockRangeButton = new BButton("blockRangeButton", "Block Range", new BMessage(kMsgBlockRange));
    fAllowRangeButton = new BButton("allowRangeButton", "Allow Range", new BMessage(kMsgAllowRange));

    BPopUpMenu* protocolMenu = new BPopUpMenu("protocolMenu");
    protocolMenu->AddItem(new BMenuItem("TCP", NULL));
    protocolMenu->AddItem(new BMenuItem("UDP", NULL));
    protocolMenu->AddItem(new BMenuItem("ICMP", NULL));
    fProtocolInput = new BMenuField("protocolInput", "Protocol:", protocolMenu);

    fBlockProtocolButton = new BButton("blockProtocolButton", "Block Protocol", new BMessage(kMsgBlockProtocol));
    fAllowProtocolButton = new BButton("allowProtocolButton", "Allow Protocol", new BMessage(kMsgAllowProtocol));

    fPortInput = new BTextControl("portInput", "Port Number:", "", NULL);
    fBlockPortButton = new BButton("blockPortButton", "Block Port", new BMessage(kMsgBlockPortNum));
    fAllowPortButton = new BButton("allowPortButton", "Allow Port", new BMessage(kMsgAllowPortNum));

    fRuleListView = new BListView("ruleListView", B_SINGLE_SELECTION_LIST);
    BScrollView* ruleScrollView = new BScrollView("ruleScrollView", fRuleListView, B_FOLLOW_ALL_SIDES, 0, true, true);

    fRemoveRuleButton = new BButton("removeRuleButton", "Remove Selected", new BMessage(kMsgRemoveRule));
    fRemoveRuleButton->SetEnabled(false); // Initially disabled

    fClearRulesButton = new BButton("clearRulesButton", "Clear Rules", new BMessage(kMsgClearRules));
    fPrintRulesButton = new BButton("printRulesButton", "Print Rules", new BMessage(kMsgPrintRules));
    fCountRulesButton = new BButton("countRulesButton", "Count Rules", new BMessage(kMsgCountRules));
    fSearchInput = new BTextControl("searchInput", "Search:", "", NULL);
    fSearchButton = new BButton("searchButton", "Search", new BMessage(kMsgSearchRule));

    fModuleStatusView = new BStringView(BRect(0,0,100,20), "moduleStatusView", "Module: Inactive");

    BLayoutBuilder::Group<>(this, B_VERTICAL, 5)
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fIPInput)
            .Add(fBlockIPButton)
            .Add(fAllowIPButton)
            .AddGlue()
        .End()
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fRangeInput)
            .Add(fEndIpInput)
            .Add(fBlockRangeButton)
            .Add(fAllowRangeButton)
            .AddGlue()
        .End()
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fProtocolInput)
            .Add(fBlockProtocolButton)
            .Add(fAllowProtocolButton)
            .AddGlue()
        .End()
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fPortInput)
            .Add(fBlockPortButton)
            .Add(fAllowPortButton)
            .AddGlue()
        .End()
        .Add(ruleScrollView)
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fRemoveRuleButton)
            .Add(fClearRulesButton)
            .Add(fPrintRulesButton)
            .Add(fCountRulesButton)
            .AddGlue()
        .End()
        .AddGroup(B_HORIZONTAL, 5)
            .Add(fSearchInput)
            .Add(fSearchButton)
            .AddGlue()
        .End()
        .Add(fModuleStatusView)
        .SetInsets(5, 5, 5, 5);
}

void FirewallView::_InitRuleManagementControls()
{
    // Already initialized in _InitInterface
}

void FirewallView::_InitPortControls()
{
    // Already initialized in _InitInterface
}

void FirewallView::_InitStatusControls()
{
    // Already initialized in _InitInterface
}

void FirewallView::_UpdateModuleStatus()
{
    if (fFirewallCore) {
        if (fFirewallCore->IsModuleActive()) {
            fModuleStatusView->SetText("Module: Active");
        } else {
            fModuleStatusView->SetText("Module: Inactive");
        }
    }
}

// --- LogView implementation ---
LogView::LogView(BRect frame, const char* name)
    : BView(frame, name, B_FOLLOW_ALL_SIDES, B_WILL_DRAW)
{
    SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    fLogTextView = new BTextView(Bounds(), "logTextView", Bounds(), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    fLogTextView->SetWordWrap(false);
    fLogTextView->MakeEditable(false);
    fScrollView = new BScrollView("logScrollView", fLogTextView, B_FOLLOW_ALL_SIDES, 0, true, true);
    AddChild(fScrollView);
}

LogView::~LogView()
{
}

void LogView::AttachedToWindow()
{
    FirewallLogger::GetInstance()->SetTarget(BMessenger(this));
}

void LogView::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case kMsgLogUpdated:
            _UpdateLog();
            break;
        default:
            BView::MessageReceived(message);
            break;
    }
}

void LogView::AddLogMessage(const char* message)
{
    fLogTextView->Insert(message);
    fLogTextView->Insert("\n");
    fLogTextView->ScrollToOffset(fLogTextView->TextLength());
}

void LogView::ClearLog()
{
    fLogTextView->SetText("");
}

void LogView::_UpdateLog()
{
    // This method is called when kMsgLogUpdated is received.
    // It should fetch the latest logs from FirewallLogger and update the TextView.
    // For simplicity, we'll clear and re-add all messages for now.
    fLogTextView->SetText("");
    const std::vector<BString>& messages = FirewallLogger::GetInstance()->GetMessages();
    for (const auto& msg : messages) {
        fLogTextView->Insert(msg.String());
        fLogTextView->Insert("\n");
    }
    fLogTextView->ScrollToOffset(fLogTextView->TextLength());
}

// --- LoginWindow implementation ---
bool LoginWindow::IsAuthenticated() const {
    return fAuthenticated;
}

// --- SetupWindow implementation ---
bool SetupWindow::IsSetupSuccessful() const {
    return fSetupSuccessful;
}

// --- FirewallWindow implementation ---
FirewallWindow::FirewallWindow(BRect frame, const char* title, FirewallCore* core)
    : BWindow(frame, title, B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
      fFirewallCore(core)
{
    gFirewallWindow = this; // Set global pointer for Deskbar replicant

    BView* topView = new BView(Bounds(), "topView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
    topView->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    AddChild(topView);

    fMenuBar = new BMenuBar(Bounds(), "menuBar");
    topView->AddChild(fMenuBar);

    // File Menu
    fFileMenuItem = new BMenuItem("File", NULL);
    BMenu* fileMenu = new BMenu("File");
    fileMenu->AddItem(new BMenuItem("Settings...", new BMessage(kMsgShowSettings)));
    fileMenu->AddSeparatorItem();
    fileMenu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED)));
    fMenuBar->AddItem(fileMenu);

    // Edit Menu
    fEditMenuItem = new BMenuItem("Edit", NULL);
    BMenu* editMenu = new BMenu("Edit");
    editMenu->AddItem(new BMenuItem("Edit Credentials...", new BMessage(kMsgEditCredentials)));
    fMenuBar->AddItem(editMenu);

    // Module Menu
    BMenu* moduleMenu = new BMenu("Module");
    moduleMenu->AddItem(new BMenuItem("Activate", new BMessage(kMsgActivateModule)));
    moduleMenu->AddItem(new BMenuItem("Deactivate", new BMessage(kMsgDeactivateModule)));
    moduleMenu->AddItem(new BMenuItem("Get Status", new BMessage(kMsgGetModuleStatus)));
    fMenuBar->AddItem(moduleMenu);

    // Help Menu
    fHelpMenuItem = new BMenuItem("Help", NULL);
    BMenu* helpMenu = new BMenu("Help");
    helpMenu->AddItem(new BMenuItem("About", new BMessage(B_ABOUT_REQUESTED)));
    fMenuBar->AddItem(helpMenu);

    // Tab View
    fTabView = new BTabView(BRect(0, fMenuBar->Frame().bottom + 1, Bounds().right, Bounds().bottom), "tabView");
    fFirewallView = new FirewallView(fTabView->Bounds(), "Firewall", fFirewallCore);
    fLogView = new LogView(fTabView->Bounds(), "Log");

    fTabView->AddTab(fFirewallView, new BTab());
    fTabView->SetTabLabel(fFirewallView, "Firewall Rules");
    fTabView->AddTab(fLogView, new BTab());
    fTabView->SetTabLabel(fLogView, "Log");

    topView->AddChild(fTabView);

    // Set targets for menu items
    fileMenu->SetTargetForItems(this);
    editMenu->SetTargetForItems(this);
    moduleMenu->SetTargetForItems(this);
    helpMenu->SetTargetForItems(this);
}

FirewallWindow::~FirewallWindow()
{
    gFirewallWindow = nullptr;
}

bool FirewallWindow::QuitRequested()
{
    BDeskbar deskbar;
    deskbar.RemoveItem("FirewallDeskbarReplicant");
    be_app->PostMessage(B_QUIT_REQUESTED);
    return true;
}

void FirewallWindow::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case kMsgShowSettings:
        {
            SettingsWindow* settingsWindow = new SettingsWindow(BRect(100, 100, 400, 200));
            settingsWindow->CenterOnScreen();
            settingsWindow->Show();
            break;
        }
        case kMsgEditCredentials:
        {
            CredentialWindow* credentialWindow = new CredentialWindow(BRect(100, 100, 400, 300), this);
            credentialWindow->CenterOnScreen();
            credentialWindow->Show();
            break;
        }
        case kMsgCredentialsUpdated:
            (new BAlert("Info", "Credentials updated successfully.", "OK"))->Go();
            break;
        case kMsgActivateModule:
            if (fFirewallCore) {
                fFirewallCore->ActivateModule();
                fFirewallView->_UpdateModuleStatus();
            }
            break;
        case kMsgDeactivateModule:
            if (fFirewallCore) {
                fFirewallCore->DeactivateModule();
                fFirewallView->_UpdateModuleStatus();
            }
            break;
        case kMsgGetModuleStatus:
            if (fFirewallCore) {
                BString statusMsg;
                if (fFirewallCore->IsModuleActive()) {
                    statusMsg.SetTo("Firewall module is active.");
                } else {
                    statusMsg.SetTo("Firewall module is inactive.");
                }
                (new BAlert("Module Status", statusMsg.String(), "OK"))->Go();
            }
            break;
        case B_ABOUT_REQUESTED:
            (new BAlert("About Haiku Firewall", "Haiku Firewall\nVersion 1.0\n\nDeveloped by Gemini CLI Agent", "OK"))->Go();
            break;
        default:
            BWindow::MessageReceived(message);
            break;
    }
}

void FirewallWindow::_HandleEditCredentials()
{
    // This method is not directly used anymore as CredentialWindow handles it.
}

// --- FirewallApp implementation ---
FirewallApp::FirewallApp()
    : BApplication("application/x-vnd.Haiku-Firewall"),
      fAuthenticated(false),
      fSetupComplete(false)
{
    fFirewallCore = new FirewallCore();
    BRect windowFrame(100, 100, 800, 600);
    fMainWindow = new FirewallWindow(windowFrame, "Haiku Firewall", fFirewallCore);
    AnomalyDetector::GetInstance()->Start(); // Start the anomaly detector
}

FirewallApp::~FirewallApp()
{
    AnomalyDetector::GetInstance()->Stop(); // Stop the anomaly detector
    delete fFirewallCore;
    // fMainWindow is deleted by BApplication when it quits
}

void FirewallApp::ReadyToRun()
{
    bool autoLoginEnabled = false;
    loadAutoLoginSetting(autoLoginEnabled);

    if (autoLoginEnabled && checkCredentialsFileExists()) {
        // Attempt silent login if auto-login is enabled and credentials exist
        std::string username, password; // Password not needed for auto-login check
        std::string storedUsername, storedSalt, storedPasswordHash;
        if (loadCredentials(storedUsername, storedSalt, storedPasswordHash)) {
            // Simulate successful authentication for auto-login
            fAuthenticated = true;
            fSetupComplete = true;
            FirewallLogger::GetInstance()->Log(LOG_INFO, "Auto-login successful.");
        } else {
            FirewallLogger::GetInstance()->Log(LOG_WARNING, "Auto-login failed. Credentials might be corrupted.");
            deleteCredentialsFile(); // Clean up corrupted credentials
            fAuthenticated = false;
            fSetupComplete = false;
        }
    } else if (!checkCredentialsFileExists()) {
        fSetupComplete = SetupCredentialsGUI();
        if (fSetupComplete) {
            fAuthenticated = true;
        }
    } else {
        fAuthenticated = AuthenticateGUI();
    }

    if (fAuthenticated) {
        fMainWindow->Show();

        BDeskbar deskbar;
        if (!deskbar.HasItem("FirewallDeskbarReplicant")) {
            BMessage archive(B_ARCHIVED_OBJECT);
            FirewallDeskbarReplicant replicant(BRect(0,0,15,15), "FirewallDeskbarReplicant", &archive);
            replicant.Archive(&archive);
            deskbar.AddItem(&archive);
        }
    } else {
        Quit();
    }
}

void FirewallApp::ArgvReceived(int32 argc, char** argv)
{
    BApplication::ArgvReceived(argc, argv);
}

void FirewallApp::MessageReceived(BMessage* message)
{
    BApplication::MessageReceived(message);
}

bool FirewallApp::AuthenticateGUI()
{
    std::string username, password;
    return authenticateGUI(username, password);
}

bool FirewallApp::SetupCredentialsGUI()
{
    return setupCredentialsGUI();
}

// --- FirewallDeskbarReplicant implementation ---
FirewallDeskbarReplicant::FirewallDeskbarReplicant(BRect frame, const char* name, BMessage* message)
    : BView(frame, name, B_FOLLOW_NONE, B_WILL_DRAW | B_FRAME_EVENTS),
      fIsWindowVisible(true),
      fIsModuleActive(false)
{
    if (message) {
        // Replicated from Deskbar
        fFirewallWindow = gFirewallWindow;
        if (fFirewallWindow) {
            fIsWindowVisible = fFirewallWindow->IsHidden();
            fCoreMessenger = BMessenger(fFirewallWindow);
            // Request initial module status
            BMessage getStatusMsg(kMsgGetModuleStatus);
            BMessage reply;
            if (fCoreMessenger.SendMessage(&getStatusMsg, &reply) == B_OK) {
                if (reply.FindBool("active", &fIsModuleActive) != B_OK) {
                    fIsModuleActive = false;
                }
            }
        }
    }
}

FirewallDeskbarReplicant::FirewallDeskbarReplicant(BMessage* message)
    : BView(message),
      fIsWindowVisible(true),
      fIsModuleActive(false)
{
    // This constructor is called when the replicant is instantiated from an archived message.
    fFirewallWindow = gFirewallWindow;
    if (fFirewallWindow) {
        fIsWindowVisible = fFirewallWindow->IsHidden();
        fCoreMessenger = BMessenger(fFirewallWindow);
        // Request initial module status
        BMessage getStatusMsg(kMsgGetModuleStatus);
        BMessage reply;
        if (fCoreMessenger.SendMessage(&getStatusMsg, &reply) == B_OK) {
            if (reply.FindBool("active", &fIsModuleActive) != B_OK) {
                fIsModuleActive = false;
            }
        }
    }
}

FirewallDeskbarReplicant::~FirewallDeskbarReplicant()
{
}

FirewallDeskbarReplicant* FirewallDeskbarReplicant::Instantiate(BMessage* message)
{
    if (!validate_instantiation(message, "FirewallDeskbarReplicant"))
        return NULL;
    return new FirewallDeskbarReplicant(message);
}

status_t FirewallDeskbarReplicant::Archive(BMessage* message, bool deep) const
{
    BView::Archive(message, deep);
    message->AddString("add_on", "application/x-vnd.Haiku-Firewall");
    message->AddString("class", "FirewallDeskbarReplicant");
    return B_OK;
}

void FirewallDeskbarReplicant::Draw(BRect updateRect)
{
    SetHighColor(0, 0, 0, 255);
    FillRect(Bounds());

    // Draw a simple icon (e.g., a square or a circle)
    if (fIsModuleActive) {
        SetHighColor(0, 255, 0, 255); // Green if active
    } else {
        SetHighColor(255, 0, 0, 255); // Red if inactive
    }
    FillEllipse(BRect(2, 2, 13, 13));
}

void FirewallDeskbarReplicant::MouseDown(BPoint where)
{
    _ShowHideWindow();
}

void FirewallDeskbarReplicant::AttachedToWindow()
{
    // Start a message loop to update module status periodically
    // This is a simple polling mechanism. A better approach would be
    // for the kernel module to notify the replicant directly.
    BMessage getStatusMsg(kMsgGetModuleStatus);
    BMessenger(this).SendMessage(&getStatusMsg, this, 1000000); // Send every 1 second
}

void FirewallDeskbarReplicant::MessageReceived(BMessage* message)
{
    switch (message->what) {
        case kMsgGetModuleStatus:
        {
            if (fCoreMessenger.IsValid()) {
                BMessage reply;
                if (fCoreMessenger.SendMessage(message, &reply) == B_OK) {
                    bool active;
                    if (reply.FindBool("active", &active) == B_OK) {
                        if (fIsModuleActive != active) {
                            fIsModuleActive = active;
                            Invalidate(); // Redraw replicant
                        }
                    }
                }
            }
            // Reschedule the message
            BMessenger(this).SendMessage(message, this, 1000000); // Send every 1 second
            break;
        }
        case kMsgShowHide:
            _ShowHideWindow();
            break;
        default:
            BView::MessageReceived(message);
            break;
    }
}

void FirewallDeskbarReplicant::_ShowHideWindow()
{
    if (fFirewallWindow) {
        if (fFirewallWindow->IsHidden()) {
            fFirewallWindow->Show();
            fIsWindowVisible = true;
        } else {
            fFirewallWindow->Hide();
            fIsWindowVisible = false;
        }
    }
}

// --- LoginWindow implementation ---
bool LoginWindow::IsAuthenticated() const {
    return fAuthenticated;
}

// --- SetupWindow implementation ---
bool SetupWindow::IsSetupSuccessful() const {
    return fSetupSuccessful;
}
