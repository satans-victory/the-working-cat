import Foundation

/// UI strings: Russian when the system prefers Russian, English otherwise.
enum Strings {
    private static let russian = Locale.preferredLanguages.first?.hasPrefix("ru") ?? false
    private static func pick(_ en: String, _ ru: String) -> String { russian ? ru : en }

    static let size = pick("Size", "Размер")
    static let alwaysOnTop = pick("Always on Top", "Поверх всех окон")
    static let moveToCorner = pick("Move to Corner", "Вернуть в угол")
    static let leftHanded = pick("Left-Handed", "Левша")
    static let bubbles = pick("Key Bubbles", "Облачка с клавишами")
    static let style = pick("Style", "Стиль")
    static let stylePixel = pick("Pixel", "Пиксельный")
    static let styleCartoon = pick("Cartoon", "Мультяшный")
    static let coat = pick("Coat", "Окрас")
    /// In the order of CAT_COAT_*.
    static let coats = [
        pick("Ginger", "Рыжий"), pick("Grey Tabby", "Серый полосатый"), pick("Black", "Чёрный"),
        pick("Tuxedo", "Смокинг"), pick("White", "Белый"), pick("Siamese", "Сиамский"),
        pick("Vantablack", "Ванта-чёрный"), pick("Calico", "Трёхцветный"),
    ]
    static let keyboard = pick("Keyboard", "Клавиатура")
    static let keyboardSimple = pick("Simple", "Упрощённая")
    static let keyboardFull = pick("Full", "Полная")
    static let allowKeyboard = pick("Allow Keyboard Access…", "Разрешить доступ к клавиатуре…")
    static let quit = pick("Quit The Working Cat", "Выйти")
}
