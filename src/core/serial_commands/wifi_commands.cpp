#include "wifi_commands.h"
#include "core/wifi/webInterface.h"
#include "core/wifi/wifi_common.h" //to return MAC addr
#include <globals.h>

// Add these two includes for the attack modules
#include "../../modules/wifi/evil_portal.h"
#include "../../modules/wifi/wifi_atks.h"

uint32_t wifiCallback(cmd *c) {
    Command cmd(c);
    Argument statusArg = cmd.getArgument("status");
    String status = statusArg.getValue();
    status.trim();

    Argument ssidArg = cmd.getArgument("ssid");
    String ssid = ssidArg.getValue();
    ssid.trim();

    Argument pwdArg = cmd.getArgument("pwd");
    String pwd = pwdArg.getValue();
    pwd.trim();

    if (status == "off") {
        wifiDisconnect();
        return true;
    } else if (status == "on") {
        if (wifiConnected) {
            serialDevice->println("Wifi already connected");
            return true;
        }
        if (wifiConnecttoKnownNet()) return true;
        wifiDisconnect();
        return _setupAP();

    } else if (status == "add" && ssid != "" && pwd != "") {
        bruceConfig.addWifiCredential(ssid, pwd);
        return true;
    } else {
        serialDevice->println(
            "Invalid status: " + status +
            "\n"
            "Possible commands: \n"
            "-> wifi off (Disconnects Wifi)\n"
            "-> wifi on  (Connects to a known Wifi network. if there's no known network, starts in AP Mode)\n"
            "-> wifi add SSID Password (adds a network to the list)"
        );
        return false;
    }
}

uint32_t webuiCallback(cmd *c) {
    Command cmd(c);

    Argument arg = cmd.getArgument("noAp");
    bool noAp = arg.isSet();

    serialDevice->print("Starting Web UI ");
    serialDevice->println(!noAp ? "AP" : "STA");
    serialDevice->println("Press ESC to quit");
    startWebUi(!noAp); // MEMO: will quit when check(EscPress)

    return true;
}

// Callback for the new "evilportal" command
uint32_t evilPortalCallback(cmd* c) {
    Command cmd(c);
    String ssid = cmd.getArgument("ssid").getValue();
    String html_file = cmd.getArgument("html_file").getValue();
    String ap_ip = cmd.getArgument("ap_ip").getValue();

    // Default IP if not provided
    if (ap_ip == "") {
        ap_ip = "172.0.0.1";
    }

    if (html_file != "") {
        // Use the constructor for custom HTML if html_file is provided
        EvilPortal evilPortal(ssid, html_file, ap_ip);
    } else {
        // Use the constructor for default HTML if html_file is not provided
        // This constructor also takes care of the IP address non-interactively
        // We assume verifyPwd is false for default HTML via serial command
        EvilPortal evilPortal(ssid, ap_ip, false);
    }

    serialDevice->println("Evil Portal initiated with SSID: " + ssid);
    // Note: The EvilPortal logic runs in its constructor.
    // This will block until the portal is stopped with the ESC button.
    return true;
}

// Callback for the new "deauth" command
uint32_t deauthCallback(cmd* c) {
    Command cmd(c);
    String durationStr = cmd.getArgument("duration").getValue();
    uint32_t duration = durationStr.toInt();

    if (duration == 0) {
        serialDevice->println("Starting indefinite Deauth Flood Attack...");
        serialDevice->println("Press device ESC button to stop.");
        deauthFloodAttack(); // The original indefinite attack
    } else {
        deauthFloodAttackDuration(duration);
    }
    return true;
}


void createWifiCommands(SimpleCLI *cli) {
    Command webuiCmd = cli->addCommand("webui", webuiCallback);
    webuiCmd.addFlagArg("noAp");

    Command wifiCmd = cli->addCommand("wifi", wifiCallback);
    wifiCmd.addPosArg("status");
    wifiCmd.addPosArg("ssid", "");
    wifiCmd.addPosArg("pwd", "");

    // Add the evilportal command
    Command evilPortalCommand = cli->addCommand("evilportal", evilPortalCallback);
    evilPortalCommand.addArgument("ssid", "Free-WiFi"); // Default SSID
    evilPortalCommand.addArgument("html_file", ""); // Optional HTML file
    evilPortalCommand.addArgument("ap_ip", ""); // Optional AP IP
    evilPortalCommand.setDescription("Starts an Evil Portal with a given SSID.");

    // Add the deauth command
    Command deauthCommand = cli->addCommand("deauth", deauthCallback);
    deauthCommand.addArgument("duration", "0"); // Default to 0 for indefinite
    deauthCommand.setDescription("Starts a deauth flood. Duration in seconds (0 for indefinite).");
}