// swift-tools-version:5.9
import PackageDescription

let package = Package(
    name: "WorkingCat",
    platforms: [.macOS(.v12)],
    products: [
        .executable(name: "WorkingCat", targets: ["WorkingCat"]),
        .executable(name: "CatPreview", targets: ["CatPreview"]),
    ],
    targets: [
        // Shared C core, also compiled by CMake for Windows.
        .target(
            name: "CatCore",
            path: "core",
            sources: ["src"],
            publicHeadersPath: "include"
        ),
        // The macOS app (packaged into WorkingCat.app by macos/build-app.sh).
        .executableTarget(
            name: "WorkingCat",
            dependencies: ["CatCore"],
            path: "macos/Sources/WorkingCat"
        ),
        // Renders preview frames and app icons from the core (developer tool).
        .executableTarget(
            name: "CatPreview",
            dependencies: ["CatCore"],
            path: "tools/preview"
        ),
    ]
)
