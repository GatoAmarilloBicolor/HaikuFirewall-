#ifndef FIREWALL_GUI_H
#define FIREWALL_GUI_H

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
#include <ObjectList.h>
#include <Path.h>
#include <MenuField.h>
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

#include "FirewallCore.h"
#include "FirewallLogger.h"
#include "FirewallMessages.h"

// Constants for authentication
#define AUTH_FILE_WINDOWS ".credentials.txt"
#define AUTH_FILE_LINUX ".credentials.txt"
#define AUTH_FILE_HAIKU ".credentials.txt" // Using .credentials.txt for Haiku as well

// Constants for rule management
#define RULE_FILE_WINDOWS "rules/rules.txt"
#define RULE_FILE_LINUX "rules/rules.txt"
#define RULE_FILE_HAIKU "rules/rules.txt"

class SettingsWindow : public BWindow {
public:
    SettingsWindow(BRect frame);
    virtual ~SettingsWindow();
    virtual void MessageReceived(BMessage* message);
    void UpdateSettings();

private:
    BCheckBox* fVerboseLoggingCheckBox;
    BButton* fApplyButton;
};

// Forward declarations
class FirewallView;
class LogView;
class LoginWindow;
class SetupWindow;
class FirewallWindow;
class SettingsWindow; // Add this forward declaration
class CredentialWindow; // Add this forward declaration
class FirewallDeskbarReplicant; // Add this forward declaration


// Class for the main application
class FirewallApp : public BApplication {
public:
    FirewallApp();
    virtual void ReadyToRun();
    virtual void ArgvReceived(int32 argc, char** argv);
    virtual void MessageReceived(BMessage* message);
    bool AuthenticateGUI();
    bool SetupCredentialsGUI();

private:
    LoginWindow* fLoginWindow;
    SetupWindow* fSetupWindow;
    FirewallWindow* fMainWindow;
    bool fAuthenticated;
    bool fSetupComplete;
    FirewallCore* fFirewallCore; // Add this member
};

// Class for the main window
class FirewallWindow : public BWindow {
public:
    FirewallWindow(BRect frame, const char* title, FirewallCore* core); // Modified constructor
    virtual ~FirewallWindow();
    virtual bool QuitRequested();
    virtual void MessageReceived(BMessage* message);

private:
    void _HandleEditCredentials(); // Add this private method

    FirewallView* fFirewallView;
    LogView* fLogView;
    BMenuBar* fMenuBar;
    BMenuItem* fFileMenuItem;
    BMenuItem* fEditMenuItem;
    BMenuItem* fHelpMenuItem;
    BMenuItem* fAboutMenuItem;
    BMenuItem* fQuitMenuItem;
    BMenuItem* fAddRuleMenuItem;
    BMenuItem* fRemoveRuleMenuItem;
    BMenuItem* fClearRulesMenuItem;
    BMenuItem* fPrintRulesMenuItem;
    BMenuItem* fCountRulesMenuItem;
    BMenuItem* fSearchRuleMenuItem;
    BMenuItem* fLoginMenuItem;
    BMenuItem* fSetupCredentialsMenuItem;
    BTabView* fTabView; // Add this member
    FirewallCore* fFirewallCore; // Add this member
    BMessenger fReplicantMessenger; // Add this member
    SettingsWindow* fSettingsWindow; // Add this member
};

// Class for the firewall view
class FirewallView : public BView {
public:
    FirewallView(BRect frame, const char* name, FirewallCore* core); // Modified constructor
    virtual ~FirewallView();
    virtual void AttachedToWindow();
    virtual void MessageReceived(BMessage* message);
    void UpdateRuleList();
    void SetModuleStatus(const char* status); // Method to update module status

private:
    void _InitInterface();
    void _InitRuleManagementControls();
    void _InitPortControls();
    void _InitStatusControls();
    void _UpdateModuleStatus(); // New method to update the status view
    void _UpdateRuleList(); // Add this private method

    BTextControl* fIPInput;
    BButton* fBlockIPButton;
    BButton* fAllowIPButton;
    BTextControl* fRangeInput;
    BButton* fBlockRangeButton;
    BButton* fAllowRangeButton;
    BMenuField* fProtocolInput;
    BButton* fBlockProtocolButton;
    BButton* fAllowProtocolButton;
    BTextControl* fPortInput;
    BButton* fBlockPortButton;
    BButton* fAllowPortButton;
    BStringView* fModuleStatusView; // Added for module status
    BButton* fRemoveRuleButton; // Added for removing rules

    BListView* fRuleListView;
    BButton* fClearRulesButton;
    BButton* fPrintRulesButton;
    BButton* fCountRulesButton;
    BTextControl* fSearchInput;
    BButton* fSearchButton;

    // std::vector<FirewallRule> fRules; // This should be removed, rules are in FirewallCore
    // sem_id fLoginSem; // This should be removed
    // sem_id fSetupSem; // This should be removed
    // bool fAuthenticated; // This should be removed
    // bool fSetupComplete; // This should be removed
    FirewallCore* fFirewallCore; // Add this member
    BTextControl* fIpAddressInput; // Add this member
    BButton* fAddButton; // Add this member
    BButton* fRemoveButton; // Add this member
    BButton* fClearButton; // Add this member
    BTextControl* fStartIpInput; // Add this member
    BTextControl* fEndIpInput; // Add this member
};

// Class for the log view
class LogView : public BView {
public:
    LogView(BRect frame, const char* name); // Modified constructor
    virtual ~LogView();
    virtual void AttachedToWindow(); // Add this method
    virtual void MessageReceived(BMessage* message); // Add this method
    void AddLogMessage(const char* message);
    void ClearLog();

private:
    void _UpdateLog(); // Add this private method

    BTextView* fLogTextView;
    BScrollView* fScrollView; // Add this member
};

// Class for the login window
class LoginWindow : public BWindow {
public:
    LoginWindow(BRect frame); // Modified constructor
    virtual ~LoginWindow();
    virtual bool QuitRequested();
    virtual void MessageReceived(BMessage* message);
    void SetAuthenticated(bool authenticated) { fAuthenticated = authenticated; }
    bool IsAuthenticated() const { return fAuthenticated; }

public: // Made public for now to unblock compilation
    sem_id fLoginSem;
private:
    void _InitInterface();
    void _Login();
    void _ForgotPassword();

    BTextControl* fUsernameInput;
    BTextControl* fPasswordInput;
    BCheckBox* fAutoLoginCheckBox;
    BButton* fLoginButton;
    BButton* fForgotPasswordButton;
    bool fAuthenticated;
    BTextControl* fPasswordControl; // Add this member
};

// Class for the setup credentials window
class SetupWindow : public BWindow {
public:
    SetupWindow(BRect frame); // Modified constructor
    virtual ~SetupWindow();
    virtual bool QuitRequested();
    virtual void MessageReceived(BMessage* message);
    void SetSetupComplete(bool complete) { fSetupSuccessful = complete; } // Modified method
    bool IsSetupSuccessful() const { return fSetupSuccessful; } // Modified method

public: // Made public for now to unblock compilation
    sem_id fSetupSem;
private:
    void _InitInterface();
    void _SetupCredentials();

    BTextControl* fUsernameInput;
    BTextControl* fPasswordInput;
    BTextControl* fConfirmPasswordInput;
    BButton* fSetupButton;
    bool fSetupSuccessful; // Modified member
    BButton* fOkButton; // Add this member
    BButton* fCancelButton; // Add this member
    BTextControl* fUsernameControl; // Add this member
    BTextControl* fPasswordControl; // Add this member
    BTextControl* fConfirmPasswordControl; // Add this member
};

// Class for editing credentials
class CredentialWindow : public BWindow {
public:
    CredentialWindow(BRect frame, BWindow* owner);
    virtual void MessageReceived(BMessage* message);

private:
    BTextControl* fUsernameControl;
    BTextControl* fOldPasswordControl;
    BTextControl* fNewPasswordControl;
    BTextControl* fConfirmPasswordControl;
    BButton* fCancelButton;
    BButton* fOkButton;
    BWindow* fOwner;
};

// Class for Deskbar Replicant
class FirewallDeskbarReplicant : public BView {
public:
    FirewallDeskbarReplicant(BRect frame, const char* name, BMessage* message);
    FirewallDeskbarReplicant(BMessage* message);
    virtual ~FirewallDeskbarReplicant();
    static FirewallDeskbarReplicant* Instantiate(BMessage* message);
    virtual status_t Archive(BMessage* message, bool deep = true) const;
    virtual void Draw(BRect updateRect);
    virtual void MouseDown(BPoint where);
    virtual void AttachedToWindow();
    virtual void MessageReceived(BMessage* message);

private:
    void _ShowHideWindow();

    FirewallWindow* fFirewallWindow;
    bool fIsWindowVisible;
    bool fIsModuleActive;
    BMessenger fCoreMessenger;
};

// Helper functions
std::string hashPassword(const std::string& password, const std::string& salt);
bool verifyPassword(const std::string& password, const std::string& salt, const std::string& storedHash);
std::string generateSalt();
bool saveCredentials(const std::string& username, const std::string& password);
bool loadCredentials(std::string& username, std::string& salt, std::string& hashedPassword);
bool deleteCredentialsFile();
bool saveAutoLoginSetting(bool enabled);
bool loadAutoLoginSetting(bool& enabled);
void addFirewallRule(const std::string& type, const std::string& value, const std::string& action, const std::string& details = "");
void removeFirewallRule(int index);
void clearFirewallRules();
int countFirewallRules();
void printFirewallRules();
std::vector<FirewallRule> getFirewallRules();
void searchFirewallRule(const std::string& query);

// Function to get the absolute path to the credentials file
std::string getCredentialsFilePath();
// Function to get the absolute path to the rules file
std::string getRulesFilePath();

// Custom messages for FirewallWindow
#define kMsgEditCredentials 'edcr'
#define kMsgCredentialsUpdated 'crup'
#define kMsgShowSettings 'shst'
#define kMsgActivateModule 'acmd'
#define kMsgDeactivateModule 'dcmd'
#define kMsgGetModuleStatus 'gmod'
#define kMsgShowHide 'shwh'
#define kMsgUpdateRules 'uprl'

#endif // FIREWALL_GUI_H
