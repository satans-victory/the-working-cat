import AppKit
import CatCore
import os

private let log = Logger(subsystem: "io.github.satans-victory.the-working-cat", category: "keyboard")

/// Listens to the keyboard system-wide with a listen-only event tap.
/// macOS asks the user for "Input Monitoring" permission the first time.
final class KeyboardMonitor {
    private let cat: OpaquePointer
    private var tap: CFMachPort?
    private var retryTimer: Timer?

    init(cat: OpaquePointer) {
        self.cat = cat
    }

    var hasAccess: Bool { tap != nil }

    /// Starts listening; if permission is missing, asks for it, opens the right
    /// page of System Settings the first time, and keeps retrying quietly until
    /// the user grants it. Meanwhile the cat shows a padlock on its keyboard.
    func start() {
        if createTap() { return }
        report("waiting for Input Monitoring permission")
        log.notice("no Input Monitoring permission yet, asking and waiting for it")
        if !CGPreflightListenEventAccess() { CGRequestListenEventAccess() }
        let defaults = UserDefaults.standard
        if !defaults.bool(forKey: "openedInputMonitoringSettings") {
            defaults.set(true, forKey: "openedInputMonitoringSettings")
            openSettings()
        }
        retryTimer = Timer.scheduledTimer(withTimeInterval: 2, repeats: true) { [weak self] timer in
            guard let self else { return timer.invalidate() }
            if self.createTap() { timer.invalidate() }
        }
    }

    func openSettings() {
        CGRequestListenEventAccess()
        if let url = URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_ListenEvent") {
            NSWorkspace.shared.open(url)
        }
    }

    /// "Allow Keyboard Access…" from the menu. An entry left in Input Monitoring by
    /// an older, differently signed build looks enabled but no longer matches, and
    /// macOS then neither grants access nor asks again. So the cat first forgets
    /// its own entry (only this app's, via tccutil), then asks macOS afresh.
    func requestAccess() {
        guard tap == nil else { return }
        if let bundleID = Bundle.main.bundleIdentifier {
            let reset = Process()
            reset.executableURL = URL(fileURLWithPath: "/usr/bin/tccutil")
            reset.arguments = ["reset", "ListenEvent", bundleID]
            try? reset.run()
            reset.waitUntilExit()
            log.notice("reset Input Monitoring entry: exit \(reset.terminationStatus, privacy: .public)")
        }
        UserDefaults.standard.removeObject(forKey: "relaunchedForKeyboard")
        openSettings()
    }

    /// macOS sometimes gives an already running app the permission but not the
    /// event tap; a fresh start fixes that. Done at most once per grant.
    private func relaunchOnce() {
        let defaults = UserDefaults.standard
        guard !defaults.bool(forKey: "relaunchedForKeyboard") else { return }
        defaults.set(true, forKey: "relaunchedForKeyboard")
        let config = NSWorkspace.OpenConfiguration()
        config.createsNewApplicationInstance = true
        NSWorkspace.shared.openApplication(at: Bundle.main.bundleURL, configuration: config) { _, _ in
            DispatchQueue.main.async { NSApp.terminate(nil) }
        }
    }

    private func createTap() -> Bool {
        if tap != nil { return true }
        guard CGPreflightListenEventAccess() else { return false }
        defer { log.notice("keyboard tap \(self.tap == nil ? "could not be created" : "is active", privacy: .public)") }
        let types: [CGEventType] = [.keyDown, .keyUp, .flagsChanged]
        let mask = types.reduce(CGEventMask(0)) { $0 | (CGEventMask(1) << $1.rawValue) }
        guard let tap = CGEvent.tapCreate(
            tap: .cgSessionEventTap,
            place: .headInsertEventTap,
            options: .listenOnly,
            eventsOfInterest: mask,
            callback: keyboardTapCallback,
            userInfo: Unmanaged.passUnretained(self).toOpaque()
        ) else {
            report("permission granted, but the keyboard tap could not be created")
            relaunchOnce()
            return false
        }
        let source = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tap, 0)
        CFRunLoopAddSource(CFRunLoopGetMain(), source, .commonModes)
        CGEvent.tapEnable(tap: tap, enable: true)
        self.tap = tap
        UserDefaults.standard.removeObject(forKey: "relaunchedForKeyboard")
        report("active")
        return true
    }

    /// Shows the state on the cat (padlock) and keeps it in the app's defaults,
    /// where `defaults read io.github.satans-victory.the-working-cat` shows it.
    private func report(_ status: String) {
        cat_set_keyboard_blocked(cat, tap == nil ? 1 : 0)
        UserDefaults.standard.set(status, forKey: "keyboardStatus")
    }

    fileprivate func handle(type: CGEventType, event: CGEvent) {
        switch type {
        case .tapDisabledByTimeout, .tapDisabledByUserInput:
            if let tap { CGEvent.tapEnable(tap: tap, enable: true) }
        case .keyDown, .keyUp:
            send(Int(event.getIntegerValueField(.keyboardEventKeycode)), down: type == .keyDown)
        case .flagsChanged:
            let code = Int(event.getIntegerValueField(.keyboardEventKeycode))
            if code == 0x39 { // caps lock only reports toggles: treat each as a tap
                send(code, down: true)
                send(code, down: false)
            } else if let mask = KeyLayout.modifierMask[code] {
                send(code, down: event.flags.rawValue & mask != 0)
            }
        default:
            break
        }
    }

    private func send(_ keyCode: Int, down: Bool) {
        let position = KeyLayout.position(for: keyCode)
        // Bubbles show what the key types in the current layout (Russian letters too).
        if let label = position.label ?? (down ? LayoutCharacters.character(for: keyCode) : nil) {
            label.withCString { cat_key_named(cat, Int32(keyCode), down ? 1 : 0, position.x, position.row, $0) }
        } else {
            cat_key(cat, Int32(keyCode), down ? 1 : 0, position.x, position.row)
        }
    }
}

private func keyboardTapCallback(
    proxy: CGEventTapProxy, type: CGEventType, event: CGEvent, userInfo: UnsafeMutableRawPointer?
) -> Unmanaged<CGEvent>? {
    if let userInfo {
        Unmanaged<KeyboardMonitor>.fromOpaque(userInfo).takeUnretainedValue().handle(type: type, event: event)
    }
    return Unmanaged.passUnretained(event)
}
