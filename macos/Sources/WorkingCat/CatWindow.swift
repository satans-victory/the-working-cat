import AppKit
import CatCore

/// Borderless, transparent panel that never steals focus from the user's app.
/// Clicks on fully transparent pixels fall through to whatever is below.
final class CatPanel: NSPanel {
    init(view: NSView) {
        super.init(contentRect: NSRect(x: 0, y: 0, width: 100, height: 100),
                   styleMask: [.borderless, .nonactivatingPanel], backing: .buffered, defer: false)
        isOpaque = false
        backgroundColor = .clear
        hasShadow = false
        isReleasedWhenClosed = false
        hidesOnDeactivate = false
        becomesKeyOnlyIfNeeded = true
        collectionBehavior = [.canJoinAllSpaces, .stationary, .fullScreenAuxiliary, .ignoresCycle]
        contentView = view
    }

    override var canBecomeKey: Bool { false }
    override var canBecomeMain: Bool { false }
}

/// Draws the core's picture scaled up with crisp pixels; drag to move, right-click for the menu.
final class CatView: NSView {
    private let cat: OpaquePointer
    private var pixels = [UInt8](repeating: 0, count: Int(CAT_WIDTH * CAT_HEIGHT * 4))
    private let colorSpace = CGColorSpace(name: CGColorSpace.sRGB)!
    var menuProvider: (() -> NSMenu)?

    init(cat: OpaquePointer) {
        self.cat = cat
        super.init(frame: .zero)
    }

    @available(*, unavailable)
    required init?(coder: NSCoder) { fatalError("not used") }

    override var isOpaque: Bool { false }

    override func draw(_ dirtyRect: NSRect) {
        guard let context = NSGraphicsContext.current?.cgContext else { return }
        cat_render(cat, &pixels)
        guard let provider = CGDataProvider(data: Data(pixels) as CFData),
              let image = CGImage(
                  width: Int(CAT_WIDTH), height: Int(CAT_HEIGHT),
                  bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: Int(CAT_WIDTH) * 4,
                  space: colorSpace,
                  bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.last.rawValue),
                  provider: provider, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
        else { return }
        context.clear(bounds)
        context.interpolationQuality = .none
        context.draw(image, in: bounds)
    }

    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    override func mouseDown(with event: NSEvent) {
        window?.performDrag(with: event)
    }

    override func menu(for event: NSEvent) -> NSMenu? {
        menuProvider?()
    }
}
