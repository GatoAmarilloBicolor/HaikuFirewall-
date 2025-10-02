#ifndef FIREWALL_AUTH_H
#define FIREWALL_AUTH_H

#include <string>
#include <support/String.h>
#include <storage/Path.h>
#include <storage/FindDirectory.h>
#include <storage/File.h>
#include <storage/Directory.h>
#include <iostream>
#include <sstream>
#include <iomanip>

#include <openssl/evp.h>
#include <openssl/sha.h>

// Authentication functions
std::string hashPassword(const std::string& password, const std::string& salt);
bool loadCredentials(std::string& username, std::string& salt, std::string& passwordHash);
bool saveCredentials(const std::string& username, const std::string& password);
bool authenticateGUI(std::string& username, std::string& password);
bool setupCredentialsGUI();
bool saveAutoLoginSetting(bool enabled);
bool loadAutoLoginSetting(bool& enabled);
bool deleteCredentialsFile();
bool checkCredentialsFileExists(); // New helper function

#endif // FIREWALL_AUTH_H