#include "FirewallAuth.h"
#include "FirewallGUI.h"
#include "FirewallLogger.h"

#include <storage/Path.h>
#include <storage/FindDirectory.h>
#include <storage/File.h>
#include <storage/Directory.h>
#include <support/String.h>
#include <interface/Alert.h>
#include <interface/TextControl.h>
#include <interface/Window.h>
#include <app/Application.h>
#include <os/kernel/OS.h>

#include <cstring>
#include <sstream>
#include <iomanip>
#include <random>

#include <openssl/evp.h>
#include <openssl/sha.h>

std::string generateSalt() {
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(0, 255);

    std::string salt;
    salt.resize(16);
    for (int i = 0; i < 16; ++i) {
        salt[i] = static_cast<char>(distribution(generator));
    }
    return salt;
}

std::string getHiddenPath(const std::string& filename) {
    BPath path;
    find_directory(B_USER_SETTINGS_DIRECTORY, &path);
    path.Append(".firewall");

    status_t status = create_directory(path.Path(), 0700);
    if (status != B_OK && status != B_FILE_EXISTS) {
        BString msg;
        msg.SetToFormat("Failed to create directory: %s", strerror(status));
        FirewallLogger::GetInstance()->Log(LOG_CRITICAL, msg.String());
    }

    path.Append(filename.c_str());
    return BString(path.Path()).String();
}

std::string hashPassword(const std::string& password, const std::string& salt) {
    std::string saltedPassword = password + salt;
    EVP_MD_CTX* mdctx = EVP_MD_CTX_new();
    const EVP_MD* md = EVP_sha256();
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;

    EVP_DigestInit_ex(mdctx, md, NULL);
    EVP_DigestUpdate(mdctx, saltedPassword.c_str(), saltedPassword.length());
    EVP_DigestFinal_ex(mdctx, hash, &hash_len);
    EVP_MD_CTX_free(mdctx);

    std::stringstream ss;
    for (unsigned int i = 0; i < hash_len; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }
    return ss.str();
}

bool saveCredentials(const std::string& username, const std::string& password) {
    std::string salt = generateSalt();
    std::string hashedPassword = hashPassword(password, salt);
    BFile file(getHiddenPath(".credentials").c_str(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) {
        FirewallLogger::GetInstance()->Log(LOG_ERROR, "Failed to open credentials file for writing.");
        return false;
    }

    BString content;
    content << username.c_str() << "\n" << salt.c_str() << "\n" << hashedPassword.c_str();
    if (file.Write(content.String(), content.Length()) != content.Length()) {
        FirewallLogger::GetInstance()->Log(LOG_ERROR, "Failed to write to credentials file.");
        return false;
    }

    file.SetPermissions(0600);
    BString logMsg;
    logMsg.SetToFormat("Credentials for user '%s' saved successfully.", username.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, logMsg.String());
    return true;
}

bool loadCredentials(std::string& username, std::string& salt, std::string& passwordHash) {
    BFile file(getHiddenPath(".credentials").c_str(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) return false;

    off_t size;
    file.GetSize(&size);
    if (size <= 0 || size > 2048) {
        FirewallLogger::GetInstance()->Log(LOG_WARNING, "Credentials file is empty or too large.");
        return false;
    }

    BString content;
    char* buffer = content.LockBuffer(size);
    file.Read(buffer, size);
    content.UnlockBuffer(size);

    std::stringstream ss(content.String());
    if (!std::getline(ss, username) || !std::getline(ss, salt) || !std::getline(ss, passwordHash)) {
        FirewallLogger::GetInstance()->Log(LOG_WARNING, "Failed to parse credentials file.");
        return false;
    }

    return true;
}

bool setupCredentialsGUI() {
    FirewallLogger::GetInstance()->Log(LOG_INFO, "No credentials found. Launching setup window.");
    SetupWindow* setupWindow = new SetupWindow(BRect(0, 0, 350, 200));
    setupWindow->CenterOnScreen();
    setupWindow->Show();

    acquire_sem(setupWindow->fSetupSem);

    bool success = setupWindow->IsSetupSuccessful();
    if (setupWindow->Lock()) {
        setupWindow->Quit();
    }
    return success;
}

bool authenticateGUI(std::string& username, std::string& password) {
    std::string storedUsername, storedSalt, storedPasswordHash;
    bool credentialsExist = loadCredentials(storedUsername, storedSalt, storedPasswordHash);

    if (!credentialsExist) {
        return setupCredentialsGUI();
    }

    username = storedUsername; 
    BString logMsg;
    logMsg.SetToFormat("Credentials found for user '%s'. Launching login window.", username.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, logMsg.String());

    LoginWindow* loginWindow = new LoginWindow(BRect(0, 0, 300, 150));
    loginWindow->CenterOnScreen();
    loginWindow->Show();

    acquire_sem(loginWindow->fLoginSem);

    bool authenticated = loginWindow->IsAuthenticated();
    if (loginWindow->Lock()) {
        loginWindow->Quit();
    }

    if (!checkCredentialsFileExists()) {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Credentials were deleted. Re-running setup.");
        return setupCredentialsGUI();
    }

    if (authenticated) {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Authentication successful.");
    } else {
        FirewallLogger::GetInstance()->Log(LOG_WARNING, "Authentication failed.");
    }

    return authenticated;
}

bool saveAutoLoginSetting(bool enabled) {
    BFile file(getHiddenPath(".autologin").c_str(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) {
        FirewallLogger::GetInstance()->Log(LOG_ERROR, "Failed to save autologin setting.");
        return false;
    }
    char value = enabled ? '1' : '0';
    file.Write(&value, 1);
    file.SetPermissions(0600);
    return true;
}

bool loadAutoLoginSetting(bool& enabled) {
    BFile file(getHiddenPath(".autologin").c_str(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) {
        enabled = false;
        return false;
    }
    char value;
    if (file.Read(&value, 1) != 1) {
        enabled = false;
        return false;
    }
    enabled = (value == '1');
    return true;
}

bool deleteCredentialsFile() {
    BPath path;
    find_directory(B_USER_SETTINGS_DIRECTORY, &path);
    path.Append(".firewall");
    path.Append(".credentials");

    status_t status = remove(path.Path());
    if (status == B_OK) {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Credentials file deleted successfully.");
        BPath autologinPath;
        find_directory(B_USER_SETTINGS_DIRECTORY, &autologinPath);
        autologinPath.Append(".firewall");
        autologinPath.Append(".autologin");
        remove(autologinPath.Path());
        return true;
    } else if (status == B_ENTRY_NOT_FOUND) {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Credentials file not found, nothing to delete.");
        return true;
    } else {
        BString msg;
        msg.SetToFormat("Error deleting credentials file: %s", strerror(status));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return false;
    }
}

bool checkCredentialsFileExists() {
    BPath path;
    find_directory(B_USER_SETTINGS_DIRECTORY, &path);
    path.Append(".firewall");
    path.Append(".credentials");

    BFile file(path.Path(), B_READ_ONLY);
    return file.InitCheck() == B_OK;
}