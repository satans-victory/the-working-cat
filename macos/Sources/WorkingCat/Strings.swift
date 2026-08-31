import Foundation

/// UI strings: Russian when the system prefers Russian, English otherwise.
enum Strings {
    private static let russian = Locale.preferredLanguages.first?.hasPrefix("ru") ?? false
    private static func pick(_ en: String, _ ru: String) -> String { russian ? ru : en }

    static let size = pick("Size", "Размер")
    static let alwaysOnTop = pick("Always on Top", "Поверх всех окон")
    static let moveToCorner = pick("Move to Corner", "Вернуть в угол")
    static let randomCat = pick("Random Cat", "Случайный котик")
    static let leftHanded = pick("Left-Handed", "Левша")
    static let bubbles = pick("Key Names", "Названия клавиш")
    /// In the order of CAT_BUBBLES_*.
    static let bubbleModes = [pick("Off", "Выкл"), pick("Clouds", "Облачка"), pick("Flying Letters", "Взлетающие буквы")]
    static let keyIcons = pick("Icons Instead of Words", "Значки вместо слов")
    /// Letter sizes 1, 2, 3.
    static let letterSizes = [pick("Small Letters", "Мелкие буквы"), pick("Medium Letters", "Средние буквы"),
                              pick("Large Letters", "Крупные буквы"), pick("Huge Letters", "Огромные буквы")]
    static let style = pick("Style", "Стиль")
    /// In the order of CAT_STYLE_*.
    static let styles = [pick("Pixel", "Пиксельный"), pick("Cartoon", "Мультяшный"),
                         pick("Pencil Sketch", "Карандаш"), pick("Neon", "Неон")]
    static let desk = pick("Show Desk", "Показывать стол")
    static let tuning = pick("Fine Tuning", "Тонкие настройки")
    static let mouseHold = pick("Let Go of the Mouse After", "Отпускать мышь через")
    static let sleepAfter = pick("Fall Asleep After", "Засыпать через")
    static let never = pick("Never", "Никогда")
    static func seconds(_ value: Double) -> String {
        let number = value == value.rounded() ? String(Int(value)) : String(value).replacingOccurrences(of: ".", with: russian ? "," : ".")
        if value >= 60 { return "\(Int(value / 60)) " + pick("min", "мин") }
        return number + " " + pick("s", "с")
    }
    static let figure = pick("Figure", "Фигура")
    /// In the order of CAT_BODY_*.
    static let figures = [pick("Classic", "Классический"), pick("Chubby", "Пухляш"), pick("Kitten", "Котёнок"),
                          pick("Slender", "Изящный"), pick("Fluffy", "Пушистый"), pick("Upright", "Как человек"),
                          pick("Sitting", "Сидящий"), pick("Big-Eyed", "Глазастик")]
    static let outline = pick("Outline", "Контур")
    /// In the order of CAT_OUTLINE_*.
    static let outlines = [pick("Normal", "Обычный"), pick("Thin", "Тонкий"), pick("Thick", "Толстый"),
                           pick("Tinted", "В цвет"), pick("Sticker", "Наклейка"), pick("None", "Без контура")]
    static let coat = pick("Coat", "Окрас")
    /// In the order of CAT_COAT_*.
    static let coats = [
        pick("Ginger", "Рыжий"), pick("Grey Tabby", "Серый полосатый"), pick("Black", "Чёрный"),
        pick("Tuxedo", "Смокинг"), pick("White", "Белый"), pick("Siamese", "Сиамский"),
        pick("Vantablack", "Ванта-чёрный"), pick("Calico", "Трёхцветный"),
    ]
    static let colors = pick("Colours", "Цвета")
    /// Parts in the order of CAT_PART_*, with their choices in the core's order.
    static let colorParts: [(title: String, options: [String])] = [
        (pick("Eyes", "Глаза"), [pick("Coat's", "По окрасу"), pick("Dark", "Тёмные"), pick("Yellow", "Жёлтые"),
                                 pick("Green", "Зелёные"), pick("Blue", "Голубые"), pick("Amber", "Янтарные"),
                                 pick("Odd", "Разные")]),
        (pick("Whiskers", "Усы"), [pick("Coat's", "По окрасу"), pick("Dark", "Тёмные"), pick("White", "Белые"),
                                   pick("Silver", "Серебристые"), pick("Gold", "Золотые"), pick("None", "Без усов")]),
        (pick("Desk", "Стол"), [pick("Wood", "Дерево"), pick("Dark Wood", "Тёмное дерево"), pick("White", "Белый"),
                                pick("Grey", "Серый"), pick("Pink", "Розовый"), pick("Mint", "Мятный")]),
        (pick("Keyboard", "Клавиатура"), [pick("Slate", "Графитовая"), pick("White", "Белая"), pick("Black", "Чёрная"),
                                          pick("Pink", "Розовая"), pick("Mint", "Мятная"), pick("Retro", "Ретро")]),
        (pick("Mouse", "Мышка"), [pick("Slate", "Графитовая"), pick("White", "Белая"), pick("Black", "Чёрная"),
                                  pick("Pink", "Розовая"), pick("Mint", "Мятная"), pick("Red", "Красная")]),
        (pick("Mouse Pad", "Коврик"), [pick("Blue", "Синий"), pick("Red", "Красный"), pick("Green", "Зелёный"),
                                       pick("Purple", "Фиолетовый"), pick("Black", "Чёрный"), pick("Pink", "Розовый")]),
        (pick("Letters", "Буквы"), [pick("Automatic", "Авто"), pick("Black", "Чёрные"), pick("White", "Белые"),
                                    pick("Yellow", "Жёлтые"), pick("Pink", "Розовые"), pick("Blue", "Голубые"),
                                    pick("Green", "Зелёные"), pick("Coat's", "Под окрас")]),
    ]
    static let keyboard = pick("Keyboard", "Клавиатура")
    static let keyboardSimple = pick("Simple", "Упрощённая")
    static let keyboardFull = pick("Full", "Полная")
    static let allowKeyboard = pick("Allow Keyboard Access…", "Разрешить доступ к клавиатуре…")
    static let quit = pick("Quit The Working Cat", "Выйти")
}
