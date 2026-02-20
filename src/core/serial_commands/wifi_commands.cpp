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
    // Check if the WebUI is active before we do anything
    bool wasWebUiRunning = isWebUIActive;

    // Stop the main WebUI if it's running to prevent port conflicts
    if (wasWebUiRunning) {
        serialDevice->println("Stopping main WebUI to launch Evil Portal...");
        stopWebUi();
        vTaskDelay(pdMS_TO_TICKS(100)); // Give it a moment to release resources
    }

    Command cmd(c);
    String ssid = cmd.getArgument("ssid").getValue();
    String html_file = cmd.getArgument("html_file").getValue();
    String ap_ip = cmd.getArgument("ap_ip").getValue();

    // Default IP if not provided
    if (ap_ip == "") {
        ap_ip = "172.0.0.1";
    }

    // The EvilPortal object's scope starts here. Its constructor blocks until it's done.
    if (html_file != "") {
        EvilPortal evilPortal(ssid, html_file, ap_ip);
    } else {
        EvilPortal evilPortal(ssid, ap_ip, false);
    }
    // The EvilPortal object is now out of scope, and its destructor has run.

    serialDevice->println("Evil Portal stopped.");

    // Restart the WebUI if it was running before
    if (wasWebUiRunning) {
        serialDevice->println("Restarting main WebUI...");
        // Assuming the WebUI was running in AP mode.
        // The `startWebUi` function takes a boolean for AP mode.
        // We'll default to true, which is the most common use case.
        startWebUi(true);
    }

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