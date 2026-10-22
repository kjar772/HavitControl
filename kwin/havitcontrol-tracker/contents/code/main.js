function reportWindow(window) {
    if (!window) {
        return;
    }

    var resourceClass = String(window.resourceClass || "");
    var caption = String(window.caption || "");

    callDBus(
        "org.havitcontrol.WindowTracker",
        "/WindowTracker",
        "org.havitcontrol.WindowTracker",
        "SetActiveWindow",
        resourceClass,
        caption,
        function() {}
    );
}

workspace.windowActivated.connect(reportWindow);
reportWindow(workspace.activeWindow);
