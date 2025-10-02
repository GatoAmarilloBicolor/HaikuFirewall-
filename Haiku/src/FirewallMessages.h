#ifndef FIREWALL_MESSAGES_H
#define FIREWALL_MESSAGES_H

// --- Rule Management Messages ---
#define kMsgBlockIP 'blip'
#define kMsgAllowIP 'alip'
#define kMsgBlockRange 'blrg'
#define kMsgAllowRange 'alrg'
#define kMsgBlockProtocol 'blpr'
#define kMsgAllowProtocol 'alpr'
#define kMsgBlockPortNum 'blpn'
#define kMsgAllowPortNum 'alpn'
#define kMsgClearRules 'clrl'
#define kMsgPrintRules 'prtr'
#define kMsgCountRules 'cntr'
#define kMsgSearchRule 'srch'
#define kMsgRemoveRule 'rmrl'
#define kMsgRuleSelectionChanged 'rlsc'

// --- Authentication Messages ---
#define kMsgLoginOk 'lgok'
#define kMsgLoginFail 'lgfl'
#define kMsgSetupOk 'stok'
#define kMsgSetupFail 'stfl'
#define kMsgForgotPassword 'fgpw'

// --- Window & App Control Messages ---
#define kMsgShowSettings 'shst'
#define kMsgApplySettings 'apst'
#define kMsgEditCredentials 'edcr'
#define kMsgCredentialsUpdated 'crup'
#define kMsgShowHide 'shwh'

// --- Kernel Module Messages ---
#define kMsgActivateModule 'acmd'
#define kMsgDeactivateModule 'dcmd'
#define kMsgGetModuleStatus 'gmod'
#define kMsgUpdateModuleStatus 'upms'

// --- Logging Messages ---
#define kMsgLogUpdated 'logu'
#define kMsgToggleVerboseLogging 'tvlg'

#endif // FIREWALL_MESSAGES_H
