import CoreGraphics

/// Where each macOS virtual key sits on an ANSI keyboard, so the cat presses
/// roughly the same spot on its own keyboard.
/// `column` is measured in key widths from the left edge (0...14).
enum KeyLayout {
    struct Position {
        var row: Int32
        var column: Double
        var x: Float { Float(column / 14) }
    }

    static func position(for keyCode: Int) -> Position {
        table[keyCode] ?? Position(row: 1, column: 14)
    }

    /// Device-dependent modifier flags (NX_DEVICE*KEYMASK), to tell left and right keys apart.
    static let modifierMask: [Int: UInt64] = [
        0x3B: 0x0000_0001, // left control
        0x38: 0x0000_0002, // left shift
        0x3C: 0x0000_0004, // right shift
        0x37: 0x0000_0008, // left command
        0x36: 0x0000_0010, // right command
        0x3A: 0x0000_0020, // left option
        0x3D: 0x0000_0040, // right option
        0x3E: 0x0000_2000, // right control
        0x3F: 0x0080_0000, // fn
    ]

    private static let table: [Int: Position] = {
        var t: [Int: Position] = [:]
        func row(_ r: Int32, _ codes: [Int], from start: Double) {
            for (i, code) in codes.enumerated() { t[code] = Position(row: r, column: start + Double(i)) }
        }
        func key(_ code: Int, _ r: Int32, _ column: Double) { t[code] = Position(row: r, column: column) }

        // Top row: Esc, F-keys, digits and Q..P all go to the cat's top row.
        key(0x35, 0, 0)
        row(0, [0x7A, 0x78, 0x63, 0x76, 0x60, 0x61, 0x62, 0x64, 0x65, 0x6D, 0x67, 0x6F], from: 1)
        key(0x32, 0, 0)
        row(0, [0x12, 0x13, 0x14, 0x15, 0x17, 0x16, 0x1A, 0x1C, 0x19, 0x1D, 0x1B, 0x18], from: 1)
        key(0x33, 0, 13.5) // delete
        key(0x30, 0, 0.5)  // tab
        row(0, [0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x10, 0x20, 0x22, 0x1F, 0x23, 0x21, 0x1E], from: 1.5)
        key(0x2A, 0, 13.5) // backslash

        // Home row.
        key(0x0A, 1, 0)    // § on ISO keyboards
        key(0x39, 1, 0.7)  // caps lock
        row(1, [0x00, 0x01, 0x02, 0x03, 0x05, 0x04, 0x26, 0x28, 0x25, 0x29, 0x27], from: 1.8)
        key(0x24, 1, 13.4) // return

        // Bottom letter row.
        key(0x38, 2, 0.9)  // left shift
        row(2, [0x06, 0x07, 0x08, 0x09, 0x0B, 0x2D, 0x2E, 0x2B, 0x2F, 0x2C], from: 2.3)
        key(0x3C, 2, 13.2) // right shift
        key(0x7E, 2, 13.7) // up arrow

        // Space row (the cat's space bar covers columns 4..12).
        key(0x3F, 3, 0)    // fn
        key(0x3B, 3, 1)    // control
        key(0x3A, 3, 2)    // option
        key(0x37, 3, 3.2)  // command
        key(0x31, 3, 7)    // space
        key(0x36, 3, 12)   // right command
        key(0x3D, 3, 13)   // right option
        key(0x3E, 3, 13.5) // right control
        key(0x7B, 3, 13)   // left arrow
        key(0x7D, 3, 13.7) // down arrow
        key(0x7C, 3, 14)   // right arrow

        // Navigation cluster.
        for code in [0x75, 0x73, 0x77, 0x74, 0x79, 0x72] { key(code, 0, 14) }
        return t
    }()
}
