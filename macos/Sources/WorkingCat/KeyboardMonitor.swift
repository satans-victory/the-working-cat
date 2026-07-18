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

    /// Starts listening; if permission is missing, asks for it once and keeps
    /// retrying quietly until the user grants it in System Settings.
    func start() {
        if createTap() { return }
        log.notice("no Input Monitoring permission yet, asking and waiting for it")
        if !CGPreflightListenEventAccess() { CGRequestListenEventAccess() }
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
        ) else { return false }
        let source = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tap, 0)
        CFRunLoopAddSource(CFRunLoopGetMain(), source, .commonModes)
        CGEvent.tapEnable(tap: tap, enable: true)
        self.tap = tap
        return true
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
        if let label = position.label {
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
